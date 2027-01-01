#include "daw_project_store.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <exception>
#include <fstream>
#include <limits>
#include <memory>
#include <string_view>
#include <span>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace ventu::daw {
namespace {

constexpr std::array<char, 8> kMagic{'V', 'E', 'N', 'T', 'U', 'D', 'A', 'Q'};
constexpr std::uint32_t kVersion = 1u;
constexpr std::uint64_t kMaxFileBytes = 512ull * 1024ull * 1024ull;
constexpr std::uint32_t kMaxAssets = 4096u;
constexpr std::uint32_t kMaxSendsPerTrack = 1024u;
constexpr std::uint32_t kMaxStringBytes = 1024u;
constexpr std::size_t kMaxAssetIdBytes = 128u;
constexpr std::size_t kHeaderBytes = 28u;

std::uint64_t checksum(std::span<const std::uint8_t> bytes) noexcept {
    // FNV-1a detects accidental corruption; it is not a cryptographic signature.
    std::uint64_t value = 14695981039346656037ull;
    for (const auto byte : bytes) {
        value ^= byte;
        value *= 1099511628211ull;
    }
    return value;
}

class Writer final {
public:
    void u8(std::uint8_t value) {
        if (ensure(1u)) bytes_.push_back(value);
    }

    void u32(std::uint32_t value) {
        if (!ensure(4u)) return;
        for (unsigned shift = 0u; shift < 32u; shift += 8u)
            bytes_.push_back(static_cast<std::uint8_t>((value >> shift) & 0xffu));
    }

    void u64(std::uint64_t value) {
        if (!ensure(8u)) return;
        for (unsigned shift = 0u; shift < 64u; shift += 8u)
            bytes_.push_back(static_cast<std::uint8_t>((value >> shift) & 0xffu));
    }

    void f32(float value) { u32(std::bit_cast<std::uint32_t>(value)); }
    void f64(double value) { u64(std::bit_cast<std::uint64_t>(value)); }

    void string(std::string_view value) {
        if (value.size() > std::numeric_limits<std::uint32_t>::max()
            || value.size() > kMaxFileBytes - kHeaderBytes - 4u
            || !ensure(value.size() + 4u)) {
            overflowed_ = true;
            return;
        }
        u32(static_cast<std::uint32_t>(value.size()));
        if (!overflowed_)
            bytes_.insert(bytes_.end(), value.begin(), value.end());
    }

    [[nodiscard]] const std::vector<std::uint8_t>& bytes() const noexcept { return bytes_; }
    [[nodiscard]] bool valid() const noexcept { return !overflowed_; }

private:
    bool ensure(std::size_t count) noexcept {
        constexpr auto maximum = static_cast<std::size_t>(kMaxFileBytes - kHeaderBytes);
        if (overflowed_ || count > maximum - bytes_.size()) {
            overflowed_ = true;
            return false;
        }
        return true;
    }

    std::vector<std::uint8_t> bytes_;
    bool overflowed_{false};
};

class Reader final {
public:
    explicit Reader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    bool u8(std::uint8_t& value) {
        if (!take(1u)) return false;
        value = bytes_[offset_ - 1u];
        return true;
    }

    bool u32(std::uint32_t& value) {
        if (!take(4u)) return false;
        value = 0u;
        for (unsigned index = 0u; index < 4u; ++index)
            value |= static_cast<std::uint32_t>(bytes_[offset_ - 4u + index]) << (index * 8u);
        return true;
    }

    bool u64(std::uint64_t& value) {
        if (!take(8u)) return false;
        value = 0u;
        for (unsigned index = 0u; index < 8u; ++index)
            value |= static_cast<std::uint64_t>(bytes_[offset_ - 8u + index]) << (index * 8u);
        return true;
    }

    bool f32(float& value) {
        std::uint32_t bits = 0u;
        if (!u32(bits)) return false;
        value = std::bit_cast<float>(bits);
        return true;
    }

    bool f64(double& value) {
        std::uint64_t bits = 0u;
        if (!u64(bits)) return false;
        value = std::bit_cast<double>(bits);
        return true;
    }

    bool string(std::string& value, std::size_t maximum = kMaxStringBytes) {
        std::uint32_t length = 0u;
        if (!u32(length) || length > maximum || !take(length)) return false;
        const auto begin = bytes_.begin() + static_cast<std::ptrdiff_t>(offset_ - length);
        value.assign(begin, begin + static_cast<std::ptrdiff_t>(length));
        return true;
    }

    [[nodiscard]] bool finished() const noexcept { return offset_ == bytes_.size(); }
    [[nodiscard]] std::size_t remaining() const noexcept { return bytes_.size() - offset_; }

private:
    bool take(std::size_t count) {
        if (count > bytes_.size() - offset_) return false;
        offset_ += count;
        return true;
    }

    std::span<const std::uint8_t> bytes_;
    std::size_t offset_{0u};
};

bool hasProcessors(const Project& project) {
    if (!project.masterInserts.empty()) return true;
    return std::any_of(project.tracks.begin(), project.tracks.end(),
        [](const Track& track) { return !track.inserts.empty(); });
}

bool writePayload(const Project& project, Writer& writer, std::string& error) {
    std::vector<std::shared_ptr<const AudioAsset>> assets;
    std::unordered_map<const AudioAsset*, std::uint32_t> assetIndices;
    for (const auto& track : project.tracks) {
        for (const auto& clip : track.clips) {
            for (const auto& take : clip.takes) {
                if (!take.source) {
                    error = "project contains a take without a source asset.";
                    return false;
                }
                if (assetIndices.contains(take.source.get())) continue;
                if (assets.size() >= kMaxAssets) {
                    error = "project exceeds the 4096 embedded-asset limit.";
                    return false;
                }
                const auto index = static_cast<std::uint32_t>(assets.size());
                assetIndices.emplace(take.source.get(), index);
                assets.push_back(take.source);
            }
        }
    }

    writer.string(project.name);
    writer.u32(project.sampleRate);
    writer.f64(project.tempo);
    writer.u32(project.numerator);
    writer.u32(project.denominator);
    writer.f32(project.masterGainDb);

    writer.u32(static_cast<std::uint32_t>(assets.size()));
    for (const auto& asset : assets) {
        if (asset->id.empty() || asset->id.size() > kMaxAssetIdBytes) {
            error = "embedded audio asset identifier must contain 1..128 bytes.";
            return false;
        }
        if (asset->samples.size() > static_cast<std::size_t>(kMaxAudioFrames) * 2u) {
            error = "embedded audio asset exceeds the supported sample bound.";
            return false;
        }
        writer.string(asset->id);
        writer.u32(asset->sampleRate);
        writer.u32(asset->channels);
        writer.u64(static_cast<std::uint64_t>(asset->samples.size()));
        for (const float sample : asset->samples) writer.f32(sample);
    }

    writer.u32(static_cast<std::uint32_t>(project.tracks.size()));
    for (const auto& track : project.tracks) {
        if (track.sends.size() > kMaxSendsPerTrack) {
            error = "track exceeds the 1024-send persistence limit.";
            return false;
        }
        writer.u64(track.id);
        writer.string(track.name);
        writer.u8(static_cast<std::uint8_t>(track.kind));
        writer.f32(track.gainDb);
        writer.f32(track.pan);
        writer.u8(track.muted ? 1u : 0u);
        writer.u8(track.solo ? 1u : 0u);
        writer.u8(track.armed ? 1u : 0u);
        writer.u64(track.outputBusId);

        writer.u32(static_cast<std::uint32_t>(track.sends.size()));
        for (const auto& send : track.sends) {
            writer.u64(send.targetBusId);
            writer.f32(send.gainDb);
            writer.u8(send.preFader ? 1u : 0u);
        }

        writer.u32(static_cast<std::uint32_t>(track.clips.size()));
        for (const auto& clip : track.clips) {
            writer.string(clip.id);
            writer.u64(clip.positionFrames);
            writer.u64(static_cast<std::uint64_t>(clip.lengthFrames));
            writer.u64(static_cast<std::uint64_t>(clip.activeTake));
            writer.u32(static_cast<std::uint32_t>(clip.takes.size()));
            for (const auto& take : clip.takes) {
                writer.string(take.id);
                writer.string(take.name);
                writer.u32(assetIndices.at(take.source.get()));
                writer.u64(static_cast<std::uint64_t>(take.sourceOffsetFrames));
                writer.u64(static_cast<std::uint64_t>(take.lengthFrames));
            }
            writer.u32(static_cast<std::uint32_t>(clip.compRegions.size()));
            for (const auto& region : clip.compRegions) {
                writer.u64(static_cast<std::uint64_t>(region.startFrame));
                writer.u64(static_cast<std::uint64_t>(region.endFrame));
                writer.u64(static_cast<std::uint64_t>(region.takeIndex));
            }
        }

        writer.u32(static_cast<std::uint32_t>(track.automation.size()));
        for (const auto& lane : track.automation) {
            writer.u8(static_cast<std::uint8_t>(lane.target));
            writer.u32(static_cast<std::uint32_t>(lane.points.size()));
            for (const auto& point : lane.points) {
                writer.u64(point.frame);
                writer.f32(point.value);
            }
        }
    }

    if (!writer.valid()) {
        error = "serialized project exceeds the 512 MiB file-size limit.";
        return false;
    }
    return true;
}

bool readPayload(std::span<const std::uint8_t> payload, Project& project, std::string& error) {
    Reader reader(payload);
    Project candidate;
    std::uint32_t value32 = 0u;
    std::uint64_t value64 = 0u;

    if (!reader.string(candidate.name, 256u)
        || !reader.u32(value32)) {
        error = "project header is truncated or malformed.";
        return false;
    }
    candidate.sampleRate = value32;
    if (!reader.f64(candidate.tempo) || !reader.u32(value32)) {
        error = "project timing header is truncated.";
        return false;
    }
    candidate.numerator = value32;
    if (!reader.u32(value32) || !reader.f32(candidate.masterGainDb)) {
        error = "project timing or master-gain header is truncated.";
        return false;
    }
    candidate.denominator = value32;

    std::uint32_t assetCount = 0u;
    if (!reader.u32(assetCount) || assetCount > kMaxAssets) {
        error = "project asset count is invalid.";
        return false;
    }
    std::vector<std::shared_ptr<AudioAsset>> assets;
    assets.reserve(assetCount);
    for (std::uint32_t index = 0u; index < assetCount; ++index) {
        auto asset = std::make_shared<AudioAsset>();
        if (!reader.string(asset->id, kMaxAssetIdBytes)
            || !reader.u32(value32)) {
            error = "embedded audio asset header is malformed.";
            return false;
        }
        asset->sampleRate = value32;
        if (!reader.u32(value32) || value32 > 2u || value32 == 0u) {
            error = "embedded audio channel count is invalid.";
            return false;
        }
        asset->channels = value32;
        if (!reader.u64(value64)
            || value64 == 0u
            || value64 > static_cast<std::uint64_t>(kMaxAudioFrames) * asset->channels
            || value64 > reader.remaining() / sizeof(float)) {
            error = "embedded audio sample count is outside the supported bounds.";
            return false;
        }
        asset->samples.resize(static_cast<std::size_t>(value64));
        for (auto& sample : asset->samples) {
            if (!reader.f32(sample) || !std::isfinite(sample)) {
                error = "embedded audio contains truncated or non-finite samples.";
                return false;
            }
        }
        assets.push_back(std::move(asset));
    }

    std::uint32_t trackCount = 0u;
    if (!reader.u32(trackCount) || trackCount > kMaxTracks) {
        error = "project track count is invalid.";
        return false;
    }
    candidate.tracks.reserve(trackCount);
    for (std::uint32_t trackIndex = 0u; trackIndex < trackCount; ++trackIndex) {
        Track track;
        std::uint8_t byte = 0u;
        if (!reader.u64(track.id)
            || !reader.string(track.name, 128u)
            || !reader.u8(byte)
            || byte > static_cast<std::uint8_t>(TrackKind::Midi)) {
            error = "track header is malformed.";
            return false;
        }
        track.kind = static_cast<TrackKind>(byte);
        if (!reader.f32(track.gainDb) || !reader.f32(track.pan)
            || !reader.u8(byte) || byte > 1u) {
            error = "track controls are malformed.";
            return false;
        }
        track.muted = byte != 0u;
        if (!reader.u8(byte) || byte > 1u) {
            error = "track solo state is malformed.";
            return false;
        }
        track.solo = byte != 0u;
        if (!reader.u8(byte) || byte > 1u || !reader.u64(track.outputBusId)) {
            error = "track arm or routing state is malformed.";
            return false;
        }
        track.armed = byte != 0u;

        std::uint32_t count = 0u;
        if (!reader.u32(count) || count > kMaxSendsPerTrack) {
            error = "track send count is invalid.";
            return false;
        }
        track.sends.reserve(count);
        for (std::uint32_t index = 0u; index < count; ++index) {
            MixerSend send;
            if (!reader.u64(send.targetBusId) || !reader.f32(send.gainDb)
                || !reader.u8(byte) || byte > 1u) {
                error = "track send entry is malformed.";
                return false;
            }
            send.preFader = byte != 0u;
            track.sends.push_back(send);
        }

        if (!reader.u32(count) || count > kMaxClipsPerTrack) {
            error = "track clip count is invalid.";
            return false;
        }
        track.clips.reserve(count);
        for (std::uint32_t clipIndex = 0u; clipIndex < count; ++clipIndex) {
            Clip clip;
            if (!reader.string(clip.id, 128u)
                || !reader.u64(clip.positionFrames)
                || !reader.u64(value64)
                || value64 > kMaxAudioFrames) {
                error = "clip identity or length is malformed.";
                return false;
            }
            clip.lengthFrames = static_cast<std::size_t>(value64);
            if (!reader.u64(value64) || value64 > kMaxTakesPerClip) {
                error = "clip active-take index is malformed.";
                return false;
            }
            clip.activeTake = static_cast<std::size_t>(value64);

            if (!reader.u32(count) || count == 0u || count > kMaxTakesPerClip) {
                error = "clip take count is invalid.";
                return false;
            }
            clip.takes.reserve(count);
            for (std::uint32_t takeIndex = 0u; takeIndex < count; ++takeIndex) {
                Take take;
                std::uint32_t assetIndex = 0u;
                if (!reader.string(take.id, 128u)
                    || !reader.string(take.name, 128u)
                    || !reader.u32(assetIndex)
                    || assetIndex >= assets.size()
                    || !reader.u64(value64)
                    || value64 > std::numeric_limits<std::size_t>::max()) {
                    error = "clip take metadata is malformed.";
                    return false;
                }
                take.source = assets[assetIndex];
                take.sourceOffsetFrames = static_cast<std::size_t>(value64);
                if (!reader.u64(value64) || value64 > std::numeric_limits<std::size_t>::max()) {
                    error = "clip take source range is malformed.";
                    return false;
                }
                take.lengthFrames = static_cast<std::size_t>(value64);
                clip.takes.push_back(std::move(take));
            }

            if (!reader.u32(count) || count > kMaxCompRegions) {
                error = "clip comp-region count is invalid.";
                return false;
            }
            clip.compRegions.reserve(count);
            for (std::uint32_t regionIndex = 0u; regionIndex < count; ++regionIndex) {
                CompRegion region;
                if (!reader.u64(value64) || value64 > std::numeric_limits<std::size_t>::max()) {
                    error = "comp-region start is malformed.";
                    return false;
                }
                region.startFrame = static_cast<std::size_t>(value64);
                if (!reader.u64(value64) || value64 > std::numeric_limits<std::size_t>::max()) {
                    error = "comp-region end is malformed.";
                    return false;
                }
                region.endFrame = static_cast<std::size_t>(value64);
                if (!reader.u64(value64) || value64 > std::numeric_limits<std::size_t>::max()) {
                    error = "comp-region take index is malformed.";
                    return false;
                }
                region.takeIndex = static_cast<std::size_t>(value64);
                clip.compRegions.push_back(region);
            }
            track.clips.push_back(std::move(clip));
        }

        if (!reader.u32(count) || count > 2u) {
            error = "track automation lane count is invalid.";
            return false;
        }
        track.automation.reserve(count);
        for (std::uint32_t laneIndex = 0u; laneIndex < count; ++laneIndex) {
            AutomationLane lane;
            if (!reader.u8(byte) || byte > static_cast<std::uint8_t>(AutomationTarget::Pan)
                || !reader.u32(value32) || value32 == 0u
                || value32 > kMaxAutomationPoints) {
                error = "automation lane header is malformed.";
                return false;
            }
            lane.target = static_cast<AutomationTarget>(byte);
            lane.points.reserve(value32);
            for (std::uint32_t pointIndex = 0u; pointIndex < value32; ++pointIndex) {
                AutomationPoint point;
                if (!reader.u64(point.frame) || !reader.f32(point.value)) {
                    error = "automation point is truncated.";
                    return false;
                }
                lane.points.push_back(point);
            }
            track.automation.push_back(std::move(lane));
        }
        candidate.tracks.push_back(std::move(track));
    }

    if (!reader.finished()) {
        error = "project contains unexpected trailing data.";
        return false;
    }

    const auto validation = validateProject(candidate);
    if (!validation.valid()) {
        error = "project validation failed: " + validation.errors.front();
        return false;
    }
    project = std::move(candidate);
    error.clear();
    return true;
}

bool writeAtomically(const std::filesystem::path& path,
                     std::span<const std::uint8_t> payload,
                     std::string& error) {
    if (path.empty()) {
        error = "project path cannot be empty.";
        return false;
    }

    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    auto temporary = path;
    temporary += ".tmp-" + std::to_string(stamp);

    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) {
        error = "could not create the temporary project file.";
        return false;
    }

    output.write(kMagic.data(), static_cast<std::streamsize>(kMagic.size()));
    Writer header;
    header.u32(kVersion);
    header.u64(static_cast<std::uint64_t>(payload.size()));
    header.u64(checksum(payload));
    output.write(reinterpret_cast<const char*>(header.bytes().data()),
                 static_cast<std::streamsize>(header.bytes().size()));
    output.write(reinterpret_cast<const char*>(payload.data()),
                 static_cast<std::streamsize>(payload.size()));
    output.flush();
    if (!output) {
        output.close();
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        error = "writing the temporary project file failed.";
        return false;
    }
    output.close();
    if (!output) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        error = "closing the temporary project file failed.";
        return false;
    }

#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        error = "could not atomically replace the destination project file.";
        return false;
    }
#else
    std::error_code renameError;
    std::filesystem::rename(temporary, path, renameError);
    if (renameError) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        error = "could not atomically replace the destination project file: "
            + renameError.message();
        return false;
    }
#endif
    error.clear();
    return true;
}

} // namespace

bool saveProjectToFile(const Project& project,
                       const std::filesystem::path& path,
                       std::string& error) {
    error.clear();
    const auto validation = validateProject(project);
    if (!validation.valid()) {
        error = "project validation failed: " + validation.errors.front();
        return false;
    }
    if (hasProcessors(project)) {
        error = "project contains native audio processors. Project v1 does not yet persist plug-in state; "
                "remove or print those processors before saving to avoid losing settings.";
        return false;
    }

    try {
        Writer writer;
        if (!writePayload(project, writer, error)) return false;
        return writeAtomically(path, writer.bytes(), error);
    } catch (const std::exception& exception) {
        error = std::string("project serialization failed: ") + exception.what();
        return false;
    }
}

bool loadProjectFromFile(const std::filesystem::path& path,
                         Project& project,
                         std::string& error) {
    error.clear();
    try {
        std::error_code sizeError;
        const auto fileSize = std::filesystem::file_size(path, sizeError);
        if (sizeError || fileSize < kHeaderBytes || fileSize > kMaxFileBytes) {
            error = "project file is missing, too small or exceeds the 512 MiB limit.";
            return false;
        }

        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(fileSize));
        std::ifstream input(path, std::ios::binary);
        if (!input || !input.read(reinterpret_cast<char*>(bytes.data()),
                                  static_cast<std::streamsize>(bytes.size()))) {
            error = "could not read the complete project file.";
            return false;
        }
        if (!std::equal(kMagic.begin(), kMagic.end(), bytes.begin())) {
            error = "file is not a Ventu DAW project.";
            return false;
        }

        Reader header(std::span<const std::uint8_t>(bytes).subspan(kMagic.size(), 20u));
        std::uint32_t version = 0u;
        std::uint64_t payloadSize = 0u;
        std::uint64_t expectedChecksum = 0u;
        if (!header.u32(version) || !header.u64(payloadSize) || !header.u64(expectedChecksum)
            || !header.finished() || version != kVersion
            || payloadSize != bytes.size() - kHeaderBytes) {
            error = "project version or header length is unsupported.";
            return false;
        }

        const auto payload = std::span<const std::uint8_t>(bytes).subspan(kHeaderBytes);
        if (checksum(payload) != expectedChecksum) {
            error = "project integrity check failed; the file may be damaged.";
            return false;
        }
        return readPayload(payload, project, error);
    } catch (const std::exception& exception) {
        error = std::string("project loading failed: ") + exception.what();
        return false;
    }
}

} // namespace ventu::daw
