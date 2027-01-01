#include "daw_project_store.hpp"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <utility>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::filesystem::path temporaryPath(const char* suffix) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    return std::filesystem::temp_directory_path()
        / (std::string("ventusample-project-store-") + std::to_string(stamp) + suffix);
}

ventu::daw::Project sampleProject() {
    using namespace ventu::daw;
    Project project;
    project.name = "CrateGraph Session";
    project.sampleRate = 48000u;
    project.tempo = 93.0;
    project.numerator = 4u;
    project.denominator = 4u;
    project.masterGainDb = -3.0f;

    auto asset = std::make_shared<AudioAsset>();
    asset->id = "sample-source-01";
    asset->sampleRate = 48000u;
    asset->channels = 2u;
    asset->samples = {0.1f, -0.1f, 0.2f, -0.2f, 0.3f, -0.3f, 0.4f, -0.4f};

    Track audio;
    audio.id = 1u;
    audio.name = "Drum Loop";
    audio.gainDb = -2.0f;
    audio.pan = -0.15f;
    audio.outputBusId = 2u;
    audio.sends.push_back({2u, -6.0f, true});
    audio.automation.push_back({AutomationTarget::GainDb, {{0u, -2.0f}, {128u, -1.0f}}});

    Clip clip;
    clip.id = "clip-main";
    clip.positionFrames = 64u;
    clip.lengthFrames = 4u;
    clip.takes.push_back({"take-a", "Main Take", asset, 0u, 4u});
    clip.takes.push_back({"take-b", "Alternate Take", asset, 0u, 4u});
    clip.activeTake = 1u;
    clip.compRegions.push_back({1u, 3u, 0u});
    audio.clips.push_back(clip);

    Track bus;
    bus.id = 2u;
    bus.name = "Drum Bus";
    bus.kind = TrackKind::Bus;
    project.tracks.push_back(std::move(audio));
    project.tracks.push_back(std::move(bus));
    return project;
}

class TestProcessor final : public ventu::daw::AudioProcessor {
public:
    bool prepare(unsigned, std::size_t, std::string&) override { return true; }
    bool process(float*, float*, std::size_t) noexcept override { return true; }
    void reset() noexcept override {}
    std::size_t latencyFrames() const noexcept override { return 0u; }
    std::size_t tailFrames() const noexcept override { return 0u; }
};
}

int main() {
    using namespace ventu::daw;
    const auto path = temporaryPath(".ventu");
    const auto corruptedPath = temporaryPath("-corrupt.ventu");
    std::string error;

    const auto source = sampleProject();
    require(validateProject(source).valid(), "sample project must satisfy the DAW contract");
    require(saveProjectToFile(source, path, error), "valid project should save atomically");

    Project restored;
    restored.name = "unchanged-on-failure";
    require(loadProjectFromFile(path, restored, error), "saved project should reopen");
    require(restored.name == source.name && restored.sampleRate == source.sampleRate,
            "project identity and sample rate must survive round-trip");
    require(std::fabs(restored.tempo - source.tempo) < 0.000001
            && restored.masterGainDb == -3.0f,
            "tempo and master gain must survive round-trip");
    require(restored.tracks.size() == 2u && restored.tracks[0].sends.size() == 1u,
            "track and routing graph must survive round-trip");
    require(restored.tracks[0].clips.size() == 1u
            && restored.tracks[0].clips[0].activeTake == 1u,
            "clip and active-take state must survive round-trip");
    require(restored.tracks[0].clips[0].compRegions.size() == 1u
            && restored.tracks[0].clips[0].compRegions[0].takeIndex == 0u,
            "comp regions must survive round-trip");
    require(restored.tracks[0].automation.size() == 1u
            && restored.tracks[0].automation[0].points.size() == 2u,
            "automation must survive round-trip");
    const auto& firstTake = restored.tracks[0].clips[0].takes[0];
    const auto& secondTake = restored.tracks[0].clips[0].takes[1];
    require(firstTake.source == secondTake.source,
            "shared audio assets must stay shared after reopening");
    require(firstTake.source->samples == source.tracks[0].clips[0].takes[0].source->samples,
            "embedded PCM samples must be byte-for-byte stable");

    {
        std::filesystem::copy_file(path, corruptedPath,
            std::filesystem::copy_options::overwrite_existing);
        std::fstream file(corruptedPath, std::ios::binary | std::ios::in | std::ios::out);
        require(static_cast<bool>(file), "corruption fixture should open");
        file.seekg(-1, std::ios::end);
        char byte = 0;
        file.read(&byte, 1);
        file.clear();
        file.seekp(-1, std::ios::end);
        byte ^= 0x01;
        file.write(&byte, 1);
    }
    Project preserved;
    preserved.name = "keep-me";
    require(!loadProjectFromFile(corruptedPath, preserved, error),
            "checksum mismatch must reject a damaged project");
    require(preserved.name == "keep-me",
            "failed loads must not partially mutate the active project");

    const auto truncatedPath = temporaryPath("-truncated.ventu");
    std::filesystem::copy_file(path, truncatedPath,
        std::filesystem::copy_options::overwrite_existing);
    const auto originalSize = std::filesystem::file_size(truncatedPath);
    require(originalSize > 1u, "saved project fixture must contain a payload");
    std::filesystem::resize_file(truncatedPath, originalSize - 1u);
    Project truncatedTarget;
    truncatedTarget.name = "survive-truncation";
    require(!loadProjectFromFile(truncatedPath, truncatedTarget, error),
            "truncated project payload must be rejected");
    require(truncatedTarget.name == "survive-truncation",
            "truncated load must not mutate the active project");

    const auto versionPath = temporaryPath("-version.ventu");
    std::filesystem::copy_file(path, versionPath,
        std::filesystem::copy_options::overwrite_existing);
    {
        std::fstream file(versionPath, std::ios::binary | std::ios::in | std::ios::out);
        require(static_cast<bool>(file), "version fixture should open");
        file.seekp(8, std::ios::beg); // Eight-byte magic, then the little-endian version.
        const char unsupportedVersion[4]{2, 0, 0, 0};
        file.write(unsupportedVersion, sizeof(unsupportedVersion));
        require(static_cast<bool>(file), "unsupported version fixture should be written");
    }
    Project versionTarget;
    versionTarget.name = "survive-version";
    require(!loadProjectFromFile(versionPath, versionTarget, error),
            "unsupported project versions must be rejected");
    require(versionTarget.name == "survive-version",
            "unsupported version must not mutate the active project");

    const auto badMagicPath = temporaryPath("-magic.ventu");
    std::filesystem::copy_file(path, badMagicPath,
        std::filesystem::copy_options::overwrite_existing);
    {
        std::fstream file(badMagicPath, std::ios::binary | std::ios::in | std::ios::out);
        require(static_cast<bool>(file), "magic fixture should open");
        file.put('X');
        require(static_cast<bool>(file), "invalid magic should be written");
    }
    Project magicTarget;
    magicTarget.name = "survive-magic";
    require(!loadProjectFromFile(badMagicPath, magicTarget, error),
            "foreign file signatures must be rejected");
    require(magicTarget.name == "survive-magic",
            "invalid file signature must not mutate the active project");

    const auto trailingPath = temporaryPath("-trailing.ventu");
    std::filesystem::copy_file(path, trailingPath,
        std::filesystem::copy_options::overwrite_existing);
    {
        std::ofstream file(trailingPath, std::ios::binary | std::ios::app);
        require(static_cast<bool>(file), "trailing-data fixture should open");
        file.put('x');
        require(static_cast<bool>(file), "trailing-data fixture should be written");
    }
    Project trailingTarget;
    trailingTarget.name = "survive-trailing";
    require(!loadProjectFromFile(trailingPath, trailingTarget, error),
            "unexpected trailing bytes must be rejected");
    require(trailingTarget.name == "survive-trailing",
            "trailing data must not mutate the active project");

    auto pluginProject = source;
    pluginProject.tracks[0].inserts.push_back(std::make_shared<TestProcessor>());
    require(!saveProjectToFile(pluginProject, path, error)
            && error.find("does not yet persist plug-in state") != std::string::npos,
            "unsupported processor state must be reported instead of silently discarded");
    Project afterRejectedSave;
    require(loadProjectFromFile(path, afterRejectedSave, error)
            && afterRejectedSave.name == source.name,
            "a rejected save must leave the previous valid project file intact");

    std::error_code ignored;
    std::filesystem::remove(path, ignored);
    std::filesystem::remove(corruptedPath, ignored);
    std::filesystem::remove(truncatedPath, ignored);
    std::filesystem::remove(versionPath, ignored);
    std::filesystem::remove(trailingPath, ignored);
    std::filesystem::remove(badMagicPath, ignored);
    std::cout << "Ventu DAW project store tests passed.\n";
    return 0;
}
