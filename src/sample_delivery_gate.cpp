#include "sample_delivery_gate.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace ventu::delivery {
namespace {

constexpr std::size_t kDecodeBlockFrames = 4096u;
constexpr std::uint64_t kMiB = 1024ull * 1024ull;

bool containsValue(const std::vector<std::uint32_t>& values, std::uint32_t value)
{
    return std::find(values.begin(), values.end(), value) != values.end();
}

bool containsValue(const std::vector<std::uint16_t>& values, std::uint16_t value)
{
    return std::find(values.begin(), values.end(), value) != values.end();
}

std::string jsonEscape(std::string_view value)
{
    std::ostringstream out;
    for (const unsigned char ch : value) {
        switch (ch) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (ch < 0x20u) {
                constexpr char digits[] = "0123456789abcdef";
                out << "\\u00" << digits[(ch >> 4u) & 0x0fu]
                    << digits[ch & 0x0fu];
            } else {
                out << static_cast<char>(ch);
            }
        }
    }
    return out.str();
}

std::uint16_t read16(const std::uint8_t* bytes) noexcept
{
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(bytes[0]) |
        (static_cast<std::uint16_t>(bytes[1]) << 8u));
}

std::uint32_t read32(const std::uint8_t* bytes) noexcept
{
    return static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8u) |
        (static_cast<std::uint32_t>(bytes[2]) << 16u) |
        (static_cast<std::uint32_t>(bytes[3]) << 24u);
}

void addFinding(std::vector<Finding>& findings, std::string code,
                std::string path, std::string message,
                std::string recommendation, bool blocks = true)
{
    findings.push_back({std::move(code), std::move(path), std::move(message),
                        std::move(recommendation), blocks});
}

bool hasBlockingFinding(const std::vector<Finding>& findings)
{
    return std::any_of(findings.begin(), findings.end(),
        [](const Finding& finding) { return finding.blocksRelease; });
}

bool pathStaysInside(const std::filesystem::path& root,
                     const std::filesystem::path& candidate,
                     std::filesystem::path& resolved,
                     std::string& error)
{
    std::error_code ec;
    const auto canonicalRoot = std::filesystem::canonical(root, ec);
    if (ec) {
        error = "Pack root cannot be resolved: " + ec.message();
        return false;
    }
    resolved = std::filesystem::canonical(candidate, ec);
    if (ec) {
        error = "Asset cannot be resolved: " + ec.message();
        return false;
    }

    const auto relative = resolved.lexically_relative(canonicalRoot);
    if (relative.empty() || relative.is_absolute()) {
        error = "Asset path does not resolve inside the pack root.";
        return false;
    }
    for (const auto& component : relative) {
        if (component == "..") {
            error = "Asset symlink resolves outside the pack root.";
            return false;
        }
    }
    return true;
}

bool rightsAllowRelease(const pack::RightsRecord& rights,
                        const DeliveryPolicy& policy,
                        std::string& code, std::string& message,
                        std::string& recommendation)
{
    if (!policy.requireResolvedRights &&
        rights.status != pack::RightsStatus::Restricted) {
        if (!policy.requireRedistributionPermission || rights.redistributionAllowed) {
            return true;
        }
        code = "delivery.rights.redistribution_not_granted";
        message = "The rights record does not permit redistribution.";
        recommendation = "Resolve the licence or ownership record and explicitly permit redistribution.";
        return false;
    }

    if (rights.status == pack::RightsStatus::Unknown) {
        code = "delivery.rights.unknown";
        message = "Asset rights are unknown; the pack cannot be released.";
        recommendation = "Record original ownership or a verifiable licence and redistribution permission.";
        return false;
    }
    if (rights.status == pack::RightsStatus::Restricted) {
        code = "delivery.rights.restricted";
        message = "Asset is marked restricted and cannot be redistributed.";
        recommendation = "Replace the asset or resolve its rights before release.";
        return false;
    }
    if (rights.status == pack::RightsStatus::Licensed && rights.licenseId.empty()) {
        code = "delivery.rights.license_missing";
        message = "Licensed asset has no licence identifier.";
        recommendation = "Record the licence identifier and its applicable terms.";
        return false;
    }
    if (rights.status == pack::RightsStatus::PublicDomain && rights.sourceRef.empty()) {
        code = "delivery.rights.provenance_missing";
        message = "Public-domain declaration has no provenance reference.";
        recommendation = "Record the source or rights determination supporting the declaration.";
        return false;
    }
    if (policy.requireRedistributionPermission && !rights.redistributionAllowed) {
        code = "delivery.rights.redistribution_not_granted";
        message = "The rights record does not permit redistribution.";
        recommendation = "Resolve the licence or ownership record and explicitly permit redistribution.";
        return false;
    }
    return true;
}

bool decodePcmForAnalysis(const std::filesystem::path& path,
                          const audio::WavInfo& info,
                          const DeliveryPolicy& policy,
                          AudioBuffer& audio,
                          std::string& error)
{
    if (info.channels == 0u || info.channels > 2u) {
        error = "Signal analysis currently accepts mono or stereo sample assets.";
        return false;
    }
    if (info.totalFrames == 0u || info.totalFrames > policy.maximumFrames) {
        error = "Audio frame count is empty or exceeds the configured analysis budget.";
        return false;
    }
    if (info.blockAlign == 0u || info.bitsPerSample % 8u != 0u) {
        error = "WAV block alignment or bit depth is invalid.";
        return false;
    }

    const std::uint64_t sampleCount =
        info.totalFrames * static_cast<std::uint64_t>(info.channels);
    if (sampleCount > std::numeric_limits<std::size_t>::max() / sizeof(float) ||
        sampleCount * sizeof(float) > policy.maximumDecodedBytes) {
        error = "Decoded audio exceeds the configured memory budget.";
        return false;
    }

    const unsigned bytesPerSample = info.bitsPerSample / 8u;
    if (bytesPerSample == 0u || info.blockAlign != info.channels * bytesPerSample) {
        error = "WAV block alignment does not match its channel and sample format.";
        return false;
    }
    if (info.encoding == audio::WavEncoding::IeeeFloat && info.bitsPerSample != 32u) {
        error = "Only Float32 WAV is enabled for this delivery audit.";
        return false;
    }
    if (info.encoding == audio::WavEncoding::PcmInteger &&
        info.bitsPerSample != 8u && info.bitsPerSample != 16u &&
        info.bitsPerSample != 24u && info.bitsPerSample != 32u) {
        error = "Unsupported integer PCM depth for signal analysis.";
        return false;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "The WAV file cannot be reopened for decoded signal analysis.";
        return false;
    }

    AudioBuffer decoded;
    decoded.sampleRate = static_cast<int>(info.sampleRate);
    decoded.channels = static_cast<int>(info.channels);
    decoded.samples.reserve(static_cast<std::size_t>(sampleCount));

    for (const auto& segment : info.segments) {
        if (segment.frames == 0u) continue;
        input.clear();
        input.seekg(static_cast<std::streamoff>(segment.offset), std::ios::beg);
        if (!input) {
            error = "A WAV data segment cannot be read.";
            return false;
        }

        std::uint64_t framesRemaining = segment.frames;
        std::vector<std::uint8_t> bytes;
        while (framesRemaining > 0u) {
            const auto blockFrames = static_cast<std::size_t>(
                std::min<std::uint64_t>(framesRemaining, kDecodeBlockFrames));
            const auto blockBytes = blockFrames * static_cast<std::size_t>(info.blockAlign);
            bytes.resize(blockBytes);
            input.read(reinterpret_cast<char*>(bytes.data()),
                       static_cast<std::streamsize>(bytes.size()));
            if (!input) {
                error = "A WAV data segment ended before its declared frame count.";
                return false;
            }

            for (std::size_t frame = 0u; frame < blockFrames; ++frame) {
                const auto frameOffset = frame * static_cast<std::size_t>(info.blockAlign);
                for (std::size_t channel = 0u; channel < info.channels; ++channel) {
                    const auto offset = frameOffset + channel * bytesPerSample;
                    float value = 0.0F;
                    if (info.encoding == audio::WavEncoding::IeeeFloat) {
                        value = std::bit_cast<float>(read32(bytes.data() + offset));
                        if (!std::isfinite(value)) {
                            error = "WAV Float32 data contains NaN or infinity.";
                            return false;
                        }
                    } else {
                        switch (info.bitsPerSample) {
                        case 8u:
                            value = static_cast<float>(
                                static_cast<int>(bytes[offset]) - 128) / 128.0F;
                            break;
                        case 16u: {
                            const auto raw = read16(bytes.data() + offset);
                            const std::int32_t signedValue = raw >= 0x8000u
                                ? static_cast<std::int32_t>(raw) - 65536
                                : static_cast<std::int32_t>(raw);
                            value = static_cast<float>(signedValue) / 32768.0F;
                            break;
                        }
                        case 24u: {
                            const std::uint32_t raw =
                                static_cast<std::uint32_t>(bytes[offset]) |
                                (static_cast<std::uint32_t>(bytes[offset + 1u]) << 8u) |
                                (static_cast<std::uint32_t>(bytes[offset + 2u]) << 16u);
                            const std::int32_t signedValue = (raw & 0x800000u) != 0u
                                ? static_cast<std::int32_t>(raw) - 0x1000000
                                : static_cast<std::int32_t>(raw);
                            value = static_cast<float>(signedValue) / 8388608.0F;
                            break;
                        }
                        case 32u: {
                            const auto raw = read32(bytes.data() + offset);
                            const auto signedValue = std::bit_cast<std::int32_t>(raw);
                            value = static_cast<float>(
                                static_cast<double>(signedValue) / 2147483648.0);
                            break;
                        }
                        default:
                            error = "Unsupported integer PCM depth.";
                            return false;
                        }
                    }
                    decoded.samples.push_back(value);
                }
            }
            framesRemaining -= blockFrames;
        }
    }

    if (decoded.samples.size() != static_cast<std::size_t>(sampleCount)) {
        error = "Decoded sample count does not match the probed WAV frame count.";
        return false;
    }
    audio = std::move(decoded);
    return true;
}

void appendValidationIssues(const pack::ValidationReport& validation,
                            DeliveryGateReport& report)
{
    for (const auto& issue : validation.errors) {
        addFinding(report.findings, issue.code, issue.path, issue.message,
                   issue.remediation, true);
    }
    for (const auto& issue : validation.warnings) {
        addFinding(report.findings, issue.code, issue.path, issue.message,
                   issue.remediation, false);
    }
}

void appendRightsFinding(const pack::AssetRecord& asset,
                         const DeliveryPolicy& policy,
                         AssetReport& report)
{
    std::string code, message, recommendation;
    if (!rightsAllowRelease(asset.rights, policy, code, message, recommendation)) {
        addFinding(report.findings, std::move(code), asset.relativePath,
                   std::move(message), std::move(recommendation), true);
    }
}

void appendQualityFindings(const SampleQualityReport& quality,
                           AssetReport& report)
{
    for (const auto& issue : quality.issues) {
        const bool blocks = issue.severity == SampleQualitySeverity::Error;
        addFinding(report.findings, issue.code, report.path, issue.message,
                   issue.recommendation, blocks);
    }
    if (!quality.valid || !quality.converged || !quality.passed) {
        addFinding(report.findings, "delivery.signal_quality.failed", report.path,
            "The decoded signal did not pass the configured VentuSample quality gate.",
            "Inspect the detailed signal findings, correct the source or processing chain, then render and audit again.",
            true);
    }
}

bool hasAudioKind(pack::AssetKind kind) noexcept
{
    return kind == pack::AssetKind::Loop ||
           kind == pack::AssetKind::Stem ||
           kind == pack::AssetKind::OneShot;
}

} // namespace

DeliveryPolicy productionSamplePack2026()
{
    DeliveryPolicy policy;
    policy.profileId = "ventusample.production-sample-pack.2026";
    policy.allowedSampleRates = {44100u, 48000u, 88200u, 96000u, 176400u, 192000u};
    policy.allowedChannels = {1u, 2u};
    policy.allowedPcmBitDepths = {24u};
    policy.allowFloat32 = false;
    policy.requirePackSampleRateMatch = true;
    policy.requireResolvedRights = true;
    policy.requireRedistributionPermission = true;
    policy.maximumFileBytes = 512ull * kMiB;
    policy.maximumFrames = 20000000ull;
    policy.maximumDecodedBytes = 256ull * kMiB;
    policy.maximumTruePeakDbtp = 0.0;
    policy.quality.passingScore = 75u;
    policy.quality.truePeakCeilingDbtp = -1.0;
    policy.quality.maximumDcOffset = 0.005;
    policy.quality.clippingThreshold = 0.999;
    policy.quality.targetIntegratedLufs.reset();
    return policy;
}

DeliveryGateReport inspectPack(const std::filesystem::path& packRoot,
                               const pack::Manifest& manifest,
                               const DeliveryPolicy& policy)
{
    DeliveryGateReport result;
    result.profileId = policy.profileId;
    result.policy = policy;
    result.packId = manifest.identity.packId;
    result.packVersion = manifest.identity.version;
    result.packSampleRate = manifest.identity.sampleRate;
    result.packSeed = manifest.identity.seed;

    const auto manifestValidation = pack::validate(manifest);
    appendValidationIssues(manifestValidation, result);

    if (policy.profileId.empty()) {
        addFinding(result.findings, "delivery.policy.id_missing", "policy.profile_id",
                   "Delivery policy has no stable profile identifier.",
                   "Assign a versioned policy identifier.", true);
    }
    std::string qualitySettingsError;
    const bool invalidSampleRates =
        policy.allowedSampleRates.empty() ||
        policy.allowedSampleRates.size() > 8u ||
        std::any_of(policy.allowedSampleRates.begin(),
                    policy.allowedSampleRates.end(),
            [](std::uint32_t rate) { return rate < 8000u || rate > 192000u; });
    const bool invalidChannels =
        policy.allowedChannels.empty() || policy.allowedChannels.size() > 2u ||
        std::any_of(policy.allowedChannels.begin(), policy.allowedChannels.end(),
            [](std::uint16_t channels) { return channels != 1u && channels != 2u; });
    const bool invalidBitDepths =
        policy.allowedPcmBitDepths.size() > 4u ||
        std::any_of(policy.allowedPcmBitDepths.begin(),
                    policy.allowedPcmBitDepths.end(),
            [](std::uint16_t bits) {
                return bits != 8u && bits != 16u && bits != 24u && bits != 32u;
            });
    const bool invalidPolicy =
        invalidSampleRates || invalidChannels || invalidBitDepths ||
        (policy.allowedPcmBitDepths.empty() && !policy.allowFloat32) ||
        policy.maximumFileBytes == 0u || policy.maximumFileBytes > 512ull * kMiB ||
        policy.maximumFrames == 0u || policy.maximumFrames > 20000000ull ||
        policy.maximumDecodedBytes < sizeof(float) ||
        policy.maximumDecodedBytes > 256ull * kMiB ||
        !std::isfinite(policy.maximumTruePeakDbtp) ||
        policy.maximumTruePeakDbtp < -24.0 || policy.maximumTruePeakDbtp > 0.0 ||
        !validateSampleQualitySettings(policy.quality, policy.qualityOptions,
                                       qualitySettingsError);
    if (invalidPolicy) {
        addFinding(result.findings, "delivery.policy.invalid", "policy",
                   qualitySettingsError.empty()
                       ? "Delivery policy has empty format allowances or invalid safety limits."
                       : "Sample quality settings are invalid: " + qualitySettingsError,
                   "Define explicit, bounded format and quality thresholds before auditing.", true);
        return result;
    }

    std::error_code rootError;
    const auto canonicalRoot = std::filesystem::canonical(packRoot, rootError);
    if (rootError || !std::filesystem::is_directory(canonicalRoot, rootError)) {
        addFinding(result.findings, "delivery.pack.root_invalid", packRoot.string(),
                   "Pack root does not resolve to an accessible directory.",
                   "Select the completed pack directory and retry the audit.", true);
        result.passed = false;
        return result;
    }

    for (const auto& asset : manifest.assets) {
        AssetReport assetReport;
        assetReport.assetId = asset.assetId;
        assetReport.path = asset.relativePath;
        assetReport.rightsStatus = std::string(pack::rightsStatusName(asset.rights.status));
        assetReport.licenseId = asset.rights.licenseId;
        assetReport.provenanceRef = asset.rights.sourceRef;
        assetReport.redistributionAllowed = asset.rights.redistributionAllowed;
        assetReport.audioAsset = hasAudioKind(asset.kind);

        appendRightsFinding(asset, policy, assetReport);

        if (!pack::validRelativePath(asset.relativePath)) {
            addFinding(assetReport.findings, "delivery.asset.path_invalid",
                asset.relativePath, "Asset path is not a safe relative pack path.",
                "Use a normalized path that remains inside the pack directory.", true);
            assetReport.passed = false;
            result.assets.push_back(std::move(assetReport));
            continue;
        }

        std::filesystem::path resolved;
        std::string pathError;
        if (!pathStaysInside(canonicalRoot, canonicalRoot / asset.relativePath,
                             resolved, pathError)) {
            addFinding(assetReport.findings, "delivery.asset.path_unresolved",
                asset.relativePath, pathError,
                "Restore the asset inside the pack root and remove escaping symlinks.", true);
            assetReport.passed = false;
            result.assets.push_back(std::move(assetReport));
            continue;
        }

        pack::FileDigest digest;
        std::string digestError;
        if (!pack::sha256File(resolved, digest, digestError)) {
            addFinding(assetReport.findings, "delivery.asset.hash_failed",
                asset.relativePath, digestError,
                "Restore the file and ensure it can be read completely.", true);
        } else {
            assetReport.actualBytes = digest.byteSize;
            assetReport.actualSha256 = digest.sha256;
            if (digest.byteSize != asset.byteSize) {
                addFinding(assetReport.findings, "delivery.asset.size_mismatch",
                    asset.relativePath,
                    "Physical file size does not match the manifest declaration.",
                    "Rebuild the manifest from the final exported files.", true);
            }
            if (digest.sha256 != asset.sha256) {
                addFinding(assetReport.findings, "delivery.asset.hash_mismatch",
                    asset.relativePath,
                    "Physical file SHA-256 does not match the manifest declaration.",
                    "Rebuild the manifest after the final export; do not modify assets afterwards.", true);
            }
            if (digest.byteSize > policy.maximumFileBytes) {
                addFinding(assetReport.findings, "delivery.asset.file_too_large",
                    asset.relativePath,
                    "Physical file exceeds the delivery profile file-size budget.",
                    "Use the declared profile budget or split the asset where appropriate.", true);
            }
        }

        if (assetReport.audioAsset) {
            audio::WavProbeOptions probeOptions;
            probeOptions.maxFileBytes = policy.maximumFileBytes;
            const auto probe = audio::probeWav(resolved, probeOptions);
            if (!probe) {
                addFinding(assetReport.findings, "delivery.wav.invalid",
                    asset.relativePath,
                    std::string("WAV container validation failed: ") +
                        audio::wavProbeCodeName(probe.code) + " — " + probe.message,
                    "Export a complete, standards-conforming RIFF/WAVE file and audit it again.", true);
            } else {
                assetReport.wav = probe.info;
                const auto& info = probe.info;

                if (!containsValue(policy.allowedSampleRates, info.sampleRate)) {
                    addFinding(assetReport.findings, "delivery.wav.sample_rate_unsupported",
                        asset.relativePath,
                        "WAV sample rate is not allowed by the selected delivery profile.",
                        "Render at one of the profile's explicitly allowed sample rates.", true);
                }
                if (!containsValue(policy.allowedChannels, info.channels)) {
                    addFinding(assetReport.findings, "delivery.wav.channel_count_unsupported",
                        asset.relativePath,
                        "WAV channel count is not allowed by the selected delivery profile.",
                        "Render mono or stereo according to the selected profile.", true);
                }
                const bool formatAllowed =
                    (info.encoding == audio::WavEncoding::PcmInteger &&
                     containsValue(policy.allowedPcmBitDepths, info.bitsPerSample)) ||
                    (info.encoding == audio::WavEncoding::IeeeFloat &&
                     policy.allowFloat32 && info.bitsPerSample == 32u);
                if (!formatAllowed) {
                    addFinding(assetReport.findings, "delivery.wav.encoding_unsupported",
                        asset.relativePath,
                        "WAV encoding or bit depth is not allowed by the selected delivery profile.",
                        "The production sample-pack profile requires lossless PCM24 WAV; choose a different explicit profile for interchange formats.", true);
                }
                if (info.sampleRate != asset.sampleRate ||
                    info.channels != asset.channels ||
                    info.totalFrames != asset.frames ||
                    info.bitsPerSample != asset.bitDepth) {
                    addFinding(assetReport.findings, "delivery.wav.manifest_mismatch",
                        asset.relativePath,
                        "WAV header metadata does not match the manifest's rate, channels, frames or bit depth.",
                        "Rebuild asset descriptors from the final file headers.", true);
                }
                if (policy.requirePackSampleRateMatch &&
                    info.sampleRate != manifest.identity.sampleRate) {
                    addFinding(assetReport.findings, "delivery.wav.pack_rate_mismatch",
                        asset.relativePath,
                        "Asset sample rate differs from the pack's declared delivery sample rate.",
                        "Render all audio assets to the pack's declared rate or use a separately named pack profile.", true);
                }
                if (info.totalFrames == 0u || info.totalFrames > policy.maximumFrames) {
                    addFinding(assetReport.findings, "delivery.wav.frame_budget_exceeded",
                        asset.relativePath,
                        "WAV frame count is empty or exceeds the configured safety budget.",
                        "Reduce duration or explicitly review the delivery profile's frame budget.", true);
                }

                AudioBuffer decoded;
                std::string decodeError;
                if (!decodePcmForAnalysis(resolved, info, policy, decoded, decodeError)) {
                    addFinding(assetReport.findings, "delivery.wav.decode_failed",
                        asset.relativePath, std::move(decodeError),
                        "Use a supported PCM/Float32 WAV encoding and stay within the analysis memory budget.", true);
                } else {
                    assetReport.quality = analyzeSampleQuality(
                        decoded, policy.quality, policy.qualityOptions);
                    appendQualityFindings(*assetReport.quality, assetReport);
                    if (assetReport.quality->valid &&
                        std::isfinite(assetReport.quality->truePeakDbtp) &&
                        assetReport.quality->truePeakDbtp > policy.maximumTruePeakDbtp) {
                        addFinding(assetReport.findings,
                            "delivery.signal.true_peak_exceeds_hard_limit",
                            asset.relativePath,
                            "Estimated true peak exceeds the selected delivery profile's hard ceiling.",
                            "Reduce the upstream level or render through a true-peak-safe chain, then re-audit the exported file.",
                            true);
                    }
                }
            }
        }

        // Close the audit's time-of-check/time-of-use window: the bytes
        // inspected by the decoder must still match the digest recorded above.
        pack::FileDigest confirmation;
        std::string confirmationError;
        if (!pack::sha256File(resolved, confirmation, confirmationError)) {
            addFinding(assetReport.findings, "delivery.asset.recheck_failed",
                asset.relativePath, confirmationError,
                "Keep the asset stable and readable for the complete audit.", true);
        } else if (!assetReport.actualSha256.empty() &&
                   (confirmation.sha256 != assetReport.actualSha256 ||
                    confirmation.byteSize != assetReport.actualBytes)) {
            addFinding(assetReport.findings, "delivery.asset.changed_during_audit",
                asset.relativePath,
                "Asset bytes changed while the delivery audit was running.",
                "Freeze the export directory, regenerate its manifest and rerun the complete audit.", true);
        }

        assetReport.passed = !hasBlockingFinding(assetReport.findings);
        result.assets.push_back(std::move(assetReport));
    }

    const bool allAssetsPassed = std::all_of(result.assets.begin(), result.assets.end(),
        [](const AssetReport& asset) { return asset.passed; });
    result.passed = !hasBlockingFinding(result.findings) && allAssetsPassed &&
                    !result.assets.empty();
    if (result.assets.empty()) {
        addFinding(result.findings, "delivery.pack.empty", "assets",
                   "An empty pack cannot be released.",
                   "Include at least one verified asset.", true);
    }
    return result;
}

std::string receiptJson(const DeliveryGateReport& report)
{
    std::ostringstream out;
    out << std::setprecision(17);
    out << "{\n"
        << "  \"schema\": \"" << jsonEscape(report.schema) << "\",\n"
        << "  \"profile_id\": \"" << jsonEscape(report.profileId) << "\",\n"
        << "  \"pack\": {\"pack_id\": \"" << jsonEscape(report.packId)
        << "\", \"version\": \"" << jsonEscape(report.packVersion)
        << "\", \"sample_rate\": " << report.packSampleRate
        << ", \"seed\": " << report.packSeed << "},\n"
        << "  \"policy\": {"
        << "\"sample_rates\": [";
    for (std::size_t index = 0u; index < report.policy.allowedSampleRates.size(); ++index) {
        if (index != 0u) out << ", ";
        out << report.policy.allowedSampleRates[index];
    }
    out << "], \"channels\": [";
    for (std::size_t index = 0u; index < report.policy.allowedChannels.size(); ++index) {
        if (index != 0u) out << ", ";
        out << report.policy.allowedChannels[index];
    }
    out << "], \"pcm_bit_depths\": [";
    for (std::size_t index = 0u; index < report.policy.allowedPcmBitDepths.size(); ++index) {
        if (index != 0u) out << ", ";
        out << report.policy.allowedPcmBitDepths[index];
    }
    out << "], \"allow_float32\": " << (report.policy.allowFloat32 ? "true" : "false")
        << ", \"require_pack_rate_match\": "
        << (report.policy.requirePackSampleRateMatch ? "true" : "false")
        << ", \"require_resolved_rights\": "
        << (report.policy.requireResolvedRights ? "true" : "false")
        << ", \"require_redistribution_permission\": "
        << (report.policy.requireRedistributionPermission ? "true" : "false")
        << ", \"maximum_file_bytes\": " << report.policy.maximumFileBytes
        << ", \"maximum_frames\": " << report.policy.maximumFrames
        << ", \"maximum_decoded_bytes\": " << report.policy.maximumDecodedBytes
        << ", \"maximum_true_peak_dbtp\": " << report.policy.maximumTruePeakDbtp
        << ", \"minimum_quality_score\": " << report.policy.quality.passingScore
        << ", \"quality_warning_true_peak_dbtp\": "
        << report.policy.quality.truePeakCeilingDbtp
        << ", \"maximum_dc_offset\": " << report.policy.quality.maximumDcOffset
        << ", \"clipping_threshold\": " << report.policy.quality.clippingThreshold
        << ", \"minimum_rms_dbfs\": " << report.policy.quality.minimumRmsDbfs
        << ", \"minimum_duration_seconds\": "
        << report.policy.quality.minimumDurationSeconds
        << ", \"maximum_duration_seconds\": "
        << report.policy.quality.maximumDurationSeconds
        << ", \"mono_correlation_floor\": "
        << report.policy.quality.monoCorrelationFloor
        << ", \"loudness_tolerance_db\": "
        << report.policy.quality.loudnessToleranceDb
        << ", \"target_integrated_lufs\": ";
    if (report.policy.quality.targetIntegratedLufs.has_value()) {
        out << *report.policy.quality.targetIntegratedLufs;
    } else {
        out << "null";
    }
    out << ", \"maximum_quality_rounds\": " << report.policy.qualityOptions.maxRounds
        << ", \"stable_quality_rounds\": " << report.policy.qualityOptions.stableRounds
        << "},\n"
        << "  \"passed\": " << (report.passed ? "true" : "false") << ",\n"
        << "  \"asset_count\": " << report.assets.size() << ",\n"
        << "  \"findings\": [";
    for (std::size_t index = 0u; index < report.findings.size(); ++index) {
        const auto& finding = report.findings[index];
        out << (index == 0u ? "\n" : ",\n")
            << "    {\"code\": \"" << jsonEscape(finding.code)
            << "\", \"path\": \"" << jsonEscape(finding.path)
            << "\", \"message\": \"" << jsonEscape(finding.message)
            << "\", \"recommendation\": \"" << jsonEscape(finding.recommendation)
            << "\", \"blocks_release\": " << (finding.blocksRelease ? "true" : "false")
            << "}";
    }
    if (!report.findings.empty()) out << "\n  ";
    out << "],\n  \"assets\": [";
    for (std::size_t index = 0u; index < report.assets.size(); ++index) {
        const auto& asset = report.assets[index];
        out << (index == 0u ? "\n" : ",\n")
            << "    {\n"
            << "      \"asset_id\": \"" << jsonEscape(asset.assetId) << "\",\n"
            << "      \"path\": \"" << jsonEscape(asset.path) << "\",\n"
            << "      \"rights\": {\"status\": \"" << jsonEscape(asset.rightsStatus)
            << "\", \"license_id\": \"" << jsonEscape(asset.licenseId)
            << "\", \"provenance_ref\": \"" << jsonEscape(asset.provenanceRef)
            << "\", \"redistribution_allowed\": "
            << (asset.redistributionAllowed ? "true" : "false") << "},\n"
            << "      \"audio_asset\": " << (asset.audioAsset ? "true" : "false") << ",\n"
            << "      \"passed\": " << (asset.passed ? "true" : "false") << ",\n"
            << "      \"actual_bytes\": " << asset.actualBytes << ",\n"
            << "      \"actual_sha256\": \"" << jsonEscape(asset.actualSha256) << "\"";
        if (asset.wav.has_value()) {
            out << ",\n      \"wav\": {"
                << "\"encoding\": \"" << (asset.wav->encoding == audio::WavEncoding::PcmInteger
                    ? "pcm_integer" : "ieee_float")
                << "\", \"sample_rate\": " << asset.wav->sampleRate
                << ", \"channels\": " << asset.wav->channels
                << ", \"bit_depth\": " << asset.wav->bitsPerSample
                << ", \"frames\": " << asset.wav->totalFrames
                << ", \"duration_seconds\": " << asset.wav->durationSeconds << "}";
        }
        if (asset.quality.has_value()) {
            out << ",\n      \"signal_quality\": {"
                << "\"valid\": " << (asset.quality->valid ? "true" : "false")
                << ", \"passed\": " << (asset.quality->passed ? "true" : "false")
                << ", \"converged\": " << (asset.quality->converged ? "true" : "false")
                << ", \"technical_score\": " << asset.quality->technicalScore
                << ", \"grade\": \"" << jsonEscape(toString(asset.quality->grade))
                << "\", \"sample_peak_dbfs\": " << asset.quality->samplePeakDbfs
                << ", \"true_peak_dbtp\": " << asset.quality->truePeakDbtp
                << ", \"rms_dbfs\": " << asset.quality->rmsDbfs
                << ", \"dc_offset\": " << asset.quality->dcOffset
                << ", \"clipping_ratio\": " << asset.quality->clippingRatio;
            if (asset.quality->integratedLufs.has_value()) {
                out << ", \"integrated_lufs\": " << *asset.quality->integratedLufs;
            } else {
                out << ", \"integrated_lufs\": null";
            }
            out << "}";
        }
        out << ",\n      \"findings\": [";
        for (std::size_t findingIndex = 0u;
             findingIndex < asset.findings.size(); ++findingIndex) {
            const auto& finding = asset.findings[findingIndex];
            out << (findingIndex == 0u ? "\n" : ",\n")
                << "        {\"code\": \"" << jsonEscape(finding.code)
                << "\", \"message\": \"" << jsonEscape(finding.message)
                << "\", \"blocks_release\": " << (finding.blocksRelease ? "true" : "false")
                << "}";
        }
        if (!asset.findings.empty()) out << "\n      ";
        out << "]\n    }";
    }
    if (!report.assets.empty()) out << "\n  ";
    out << "]\n}\n";
    return out.str();
}

bool writeReceipt(const std::filesystem::path& packRoot,
                  const DeliveryGateReport& report,
                  std::string& error)
{
    error.clear();
    const auto contents = receiptJson(report);
    if (contents.empty()) {
        error = "Delivery receipt serialization produced no content.";
        return false;
    }
    return pack::writeAtomically(
        packRoot / "ventusample.delivery-receipt.v1.json", contents, error);
}

} // namespace ventu::delivery
