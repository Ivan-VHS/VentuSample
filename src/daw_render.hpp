#pragma once

#include "daw_engine.hpp"
#include "generator.hpp"
#include "mastering.hpp"

#include <filesystem>
#include <string>

namespace ventu::daw {

struct OfflineRenderOptions final {
    std::size_t blockFrames{1024u};
    MasteringOptions mastering{true};
};

struct OfflineRenderResult final {
    bool valid{false};
    AudioBuffer audio;
    MasteringReport mastering;
    std::string error;
};

// Renders the shared track/mixer graph without opening an audio device.
// Mastering is applied after the bounce, using Ventu's existing linked true-peak processor.
[[nodiscard]] OfflineRenderResult renderOffline(
    const Project& project, const OfflineRenderOptions& options = {});

// Bounce and write a Float32 WAV by default; callers may explicitly request PCM24 or PCM16.
[[nodiscard]] bool renderOfflineToWave(
    const Project& project, const std::filesystem::path& path,
    const OfflineRenderOptions& options, std::string& error,
    const WavExportOptions& wavOptions = maximumFidelityWavExportOptions(),
    WavExportMetadata* wavMetadata = nullptr,
    MasteringReport* masteringReport = nullptr);

} // namespace ventu::daw
