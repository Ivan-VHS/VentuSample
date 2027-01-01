#ifdef NDEBUG
#undef NDEBUG
#endif

#include "sample_delivery_gate.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

void put16(std::ofstream& out, std::uint16_t value)
{
    out.put(static_cast<char>(value & 0xffu));
    out.put(static_cast<char>((value >> 8u) & 0xffu));
}

void put24(std::ofstream& out, std::int32_t value)
{
    const auto raw = static_cast<std::uint32_t>(value) & 0x00ffffffu;
    out.put(static_cast<char>(raw & 0xffu));
    out.put(static_cast<char>((raw >> 8u) & 0xffu));
    out.put(static_cast<char>((raw >> 16u) & 0xffu));
}

void put32(std::ofstream& out, std::uint32_t value)
{
    out.put(static_cast<char>(value & 0xffu));
    out.put(static_cast<char>((value >> 8u) & 0xffu));
    out.put(static_cast<char>((value >> 16u) & 0xffu));
    out.put(static_cast<char>((value >> 24u) & 0xffu));
}

void writePcm24Wav(const std::filesystem::path& path, std::uint32_t sampleRate,
                   std::uint16_t channels, std::uint32_t frames, bool silence = false)
{
    const std::uint16_t bits = 24u;
    const std::uint16_t blockAlign = static_cast<std::uint16_t>(channels * 3u);
    const std::uint32_t dataBytes = frames * blockAlign;
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    assert(out);

    out.write("RIFF", 4);
    put32(out, 36u + dataBytes);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    put32(out, 16u);
    put16(out, 1u);
    put16(out, channels);
    put32(out, sampleRate);
    put32(out, sampleRate * blockAlign);
    put16(out, blockAlign);
    put16(out, bits);
    out.write("data", 4);
    put32(out, dataBytes);

    constexpr double kPi = 3.14159265358979323846;
    for (std::uint32_t frame = 0u; frame < frames; ++frame) {
        const double phase = 2.0 * kPi * 997.0 *
            static_cast<double>(frame) / static_cast<double>(sampleRate);
        const std::int32_t value = silence ? 0 :
            static_cast<std::int32_t>(std::llround(std::sin(phase) * 1800000.0));
        for (std::uint16_t channel = 0u; channel < channels; ++channel) {
            put24(out, value);
        }
    }
    out.close();
    assert(out);
}

ventu::pack::PackIdentity identity()
{
    ventu::pack::PackIdentity value;
    value.packId = "delivery-gate-fixture";
    value.title = "Delivery Gate Fixture";
    value.creator = "VentuSample Tests";
    value.version = "1.0.0";
    value.seed = 20261230u;
    value.sampleRate = 48000u;
    value.bpm = 93u;
    value.bars = 4u;
    return value;
}

ventu::pack::AssetRecord audioAsset()
{
    using namespace ventu::pack;
    AssetRecord asset;
    asset.assetId = "loop.main";
    asset.relativePath = "audio/main.wav";
    asset.kind = AssetKind::Loop;
    asset.frames = 24000u;
    asset.sampleRate = 48000u;
    asset.channels = 2u;
    asset.bitDepth = 24u;
    asset.seed = 20261230u;
    asset.rights.status = RightsStatus::Original;
    asset.rights.redistributionAllowed = true;
    asset.rights.derivativeAllowed = true;
    return asset;
}

std::filesystem::path fixtureRoot()
{
    auto root = std::filesystem::temp_directory_path() /
        "ventusample-delivery-assurance-2026";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root / "audio");
    return root;
}

ventu::pack::Manifest makeManifest(const std::filesystem::path& root,
                                   ventu::pack::AssetRecord asset)
{
    ventu::pack::Manifest manifest;
    ventu::pack::ValidationReport validation;
    std::string error;
    const bool built = ventu::pack::buildManifest(
        root, identity(), {asset}, manifest, validation, error);
    assert(built && validation.valid());
    return manifest;
}

bool containsFinding(const std::vector<ventu::delivery::Finding>& findings,
                     const std::string& code)
{
    for (const auto& finding : findings) {
        if (finding.code == code) return true;
    }
    return false;
}

void testRealFilePassesAndReceiptIsStable()
{
    using namespace ventu;
    const auto root = fixtureRoot();
    writePcm24Wav(root / "audio/main.wav", 48000u, 2u, 24000u);
    const auto manifest = makeManifest(root, audioAsset());
    const auto policy = delivery::productionSamplePack2026();

    const auto first = delivery::inspectPack(root, manifest, policy);
    const auto second = delivery::inspectPack(root, manifest, policy);
    assert(first.passed);
    assert(first.assets.size() == 1u);
    assert(first.assets.front().passed);
    assert(first.assets.front().wav.has_value());
    assert(first.assets.front().wav->bitsPerSample == 24u);
    assert(first.assets.front().quality.has_value());
    assert(first.assets.front().quality->passed);
    const auto receipt = delivery::receiptJson(first);
    assert(receipt == delivery::receiptJson(second));
    assert(receipt.find("\"pack_id\": \"delivery-gate-fixture\"") != std::string::npos);
    assert(receipt.find("\"maximum_true_peak_dbtp\": 0") != std::string::npos);
    assert(receipt.find("\"redistribution_allowed\": true") != std::string::npos);

    std::string error;
    assert(delivery::writeReceipt(root, first, error));
    assert(std::filesystem::is_regular_file(
        root / "ventusample.delivery-receipt.v1.json"));
    std::filesystem::remove_all(root);
}

void testManifestCannotLieAboutThePhysicalWav()
{
    using namespace ventu;
    const auto root = fixtureRoot();
    writePcm24Wav(root / "audio/main.wav", 48000u, 2u, 24000u);
    auto manifest = makeManifest(root, audioAsset());
    manifest.assets.front().frames += 1u;

    const auto report = delivery::inspectPack(root, manifest);
    assert(!report.passed);
    assert(containsFinding(report.assets.front().findings,
                           "delivery.wav.manifest_mismatch"));
    std::filesystem::remove_all(root);
}

void testDigestMismatchBlocksRelease()
{
    using namespace ventu;
    const auto root = fixtureRoot();
    writePcm24Wav(root / "audio/main.wav", 48000u, 2u, 24000u);
    auto manifest = makeManifest(root, audioAsset());
    manifest.assets.front().sha256 = std::string(64u, '0');

    const auto report = delivery::inspectPack(root, manifest);
    assert(!report.passed);
    assert(containsFinding(report.assets.front().findings,
                           "delivery.asset.hash_mismatch"));
    std::filesystem::remove_all(root);
}

void testUnresolvedRightsBlockCommercialRelease()
{
    using namespace ventu;
    const auto root = fixtureRoot();
    writePcm24Wav(root / "audio/main.wav", 48000u, 2u, 24000u);
    auto asset = audioAsset();
    asset.rights.status = pack::RightsStatus::Unknown;
    asset.rights.redistributionAllowed = false;
    const auto manifest = makeManifest(root, asset);

    const auto report = delivery::inspectPack(root, manifest);
    assert(!report.passed);
    assert(containsFinding(report.assets.front().findings,
                           "delivery.rights.unknown"));
    std::filesystem::remove_all(root);
}

void testSilenceIsNotReleaseReady()
{
    using namespace ventu;
    const auto root = fixtureRoot();
    writePcm24Wav(root / "audio/main.wav", 48000u, 2u, 24000u, true);
    const auto manifest = makeManifest(root, audioAsset());

    const auto report = delivery::inspectPack(root, manifest);
    assert(!report.passed);
    assert(report.assets.front().quality.has_value());
    assert(!report.assets.front().quality->passed);
    assert(containsFinding(report.assets.front().findings,
                           "delivery.signal_quality.failed"));
    std::filesystem::remove_all(root);
}

void testUnsafeCustomPolicyFailsClosedBeforeAssetInspection()
{
    using namespace ventu;
    const auto root = fixtureRoot();
    writePcm24Wav(root / "audio/main.wav", 48000u, 2u, 24000u);
    const auto manifest = makeManifest(root, audioAsset());

    auto policy = delivery::productionSamplePack2026();
    policy.maximumDecodedBytes = 512ull * 1024ull * 1024ull;
    const auto report = delivery::inspectPack(root, manifest, policy);

    assert(!report.passed);
    assert(report.assets.empty());
    assert(containsFinding(report.findings, "delivery.policy.invalid"));
    std::filesystem::remove_all(root);
}

void testPcm16DoesNotMasqueradeAsThePcm24DeliveryProfile()
{
    using namespace ventu;
    const auto root = fixtureRoot();
    const auto path = root / "audio/main.wav";
    const std::uint32_t sampleRate = 48000u;
    constexpr std::uint16_t channels = 2u;
    constexpr std::uint32_t frames = 24000u;
    const std::uint16_t blockAlign = channels * 2u;
    const std::uint32_t dataBytes = frames * blockAlign;
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    assert(out);
    out.write("RIFF", 4);
    put32(out, 36u + dataBytes);
    out.write("WAVEfmt ", 8);
    put32(out, 16u);
    put16(out, 1u);
    put16(out, channels);
    put32(out, sampleRate);
    put32(out, sampleRate * blockAlign);
    put16(out, blockAlign);
    put16(out, 16u);
    out.write("data", 4);
    put32(out, dataBytes);
    for (std::uint32_t frame = 0u; frame < frames; ++frame) {
        put16(out, static_cast<std::uint16_t>(static_cast<std::int16_t>(
            std::sin(2.0 * 3.14159265358979323846 * 997.0 *
                static_cast<double>(frame) / sampleRate) * 12000.0)));
        put16(out, static_cast<std::uint16_t>(static_cast<std::int16_t>(
            std::sin(2.0 * 3.14159265358979323846 * 997.0 *
                static_cast<double>(frame) / sampleRate) * 12000.0)));
    }
    out.close();
    assert(out);

    auto asset = audioAsset();
    asset.bitDepth = 16u;
    auto manifest = makeManifest(root, asset);
    const auto report = delivery::inspectPack(root, manifest);
    assert(!report.passed);
    assert(containsFinding(report.assets.front().findings,
                           "delivery.wav.encoding_unsupported"));
    std::filesystem::remove_all(root);
}

} // namespace

int main()
{
    testRealFilePassesAndReceiptIsStable();
    testManifestCannotLieAboutThePhysicalWav();
    testDigestMismatchBlocksRelease();
    testUnresolvedRightsBlockCommercialRelease();
    testSilenceIsNotReleaseReady();
    testUnsafeCustomPolicyFailsClosedBeforeAssetInspection();
    testPcm16DoesNotMasqueradeAsThePcm24DeliveryProfile();
    std::cout << "VentuSample Industry Delivery Assurance 2026: PASS\n";
    return 0;
}
