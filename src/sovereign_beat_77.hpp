#pragma once

#include "generator.hpp"

#include <string>

namespace ventu {

// Canonical local mirror of Reaper's sovereign_beat_77_v1.rpr catalogue.
// A catalogue entry is an auditable implementation route, not a claim that
// source-dependent audio is authentic when it was procedurally substituted.
struct SovereignBeatFeature {
    unsigned id;
    const char* key;
    const char* group;
    const char* realization;
    const char* evidence;
};

[[nodiscard]] bool sovereignBeat77CatalogValid() noexcept;

[[nodiscard]] std::string buildSovereignBeat77Manifest(
    const Parameters& parameters,
    bool musicEnabled,
    bool includeStems,
    bool includeMidi,
    bool includeOneShots,
    bool includeSoundDesign);

} // namespace ventu
