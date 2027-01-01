#pragma once

#include "pack_manifest.hpp"
#include "sample_quality.hpp"
#include "wav_probe.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace ventu::delivery {

inline constexpr const char* ReceiptSchema = "ventusample.delivery-assurance.v1";

struct DeliveryPolicy {
    std::string profileId{"ventusample.production-sample-pack.2026"};
    std::vector<std::uint32_t> allowedSampleRates{
        44100u, 48000u, 88200u, 96000u, 176400u, 192000u
    };
    std::vector<std::uint16_t> allowedChannels{1u, 2u};
    std::vector<std::uint16_t> allowedPcmBitDepths{24u};
    bool allowFloat32{false};
    bool requirePackSampleRateMatch{true};
    bool requireResolvedRights{true};
    bool requireRedistributionPermission{true};
    std::uint64_t maximumFileBytes{512ull * 1024ull * 1024ull};
    std::uint64_t maximumFrames{20000000ull};
    std::uint64_t maximumDecodedBytes{256ull * 1024ull * 1024ull};
    double maximumTruePeakDbtp{0.0};
    SampleQualityProfile quality{};
    SampleQualityOptions qualityOptions{};
};

struct Finding {
    std::string code;
    std::string path;
    std::string message;
    std::string recommendation;
    bool blocksRelease{true};
};

struct AssetReport {
    std::string assetId;
    std::string path;
    std::string rightsStatus;
    std::string licenseId;
    std::string provenanceRef;
    bool redistributionAllowed{false};
    bool audioAsset{false};
    bool passed{false};
    std::uint64_t actualBytes{0u};
    std::string actualSha256;
    std::optional<audio::WavInfo> wav;
    std::optional<SampleQualityReport> quality;
    std::vector<Finding> findings;
};

struct DeliveryGateReport {
    std::string schema{ReceiptSchema};
    std::string profileId;
    DeliveryPolicy policy{};
    std::string packId;
    std::string packVersion;
    std::uint32_t packSampleRate{0u};
    std::uint64_t packSeed{0u};
    bool passed{false};
    std::vector<Finding> findings;
    std::vector<AssetReport> assets;
};

/*
 * Strict 2026 production sample-pack profile:
 * lossless PCM24 WAV, mono or stereo, and a common professional sample-rate
 * set. No universal LUFS target is imposed on individual one-shots or loops.
 */
DeliveryPolicy productionSamplePack2026();

/*
 * Inspect actual files, not only manifest declarations. WAV headers, decoded
 * audio, signal quality, file hashes, pack metadata and redistribution rights
 * are checked before a pack is marked release-ready.
 */
DeliveryGateReport inspectPack(
    const std::filesystem::path& packRoot,
    const pack::Manifest& manifest,
    const DeliveryPolicy& policy = productionSamplePack2026()
);

/* Stable, deterministic evidence document. Timestamp is intentionally omitted. */
std::string receiptJson(const DeliveryGateReport& report);

/* Writes the evidence receipt atomically beside the pack assets. */
bool writeReceipt(
    const std::filesystem::path& packRoot,
    const DeliveryGateReport& report,
    std::string& error
);

} // namespace ventu::delivery
