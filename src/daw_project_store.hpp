#pragma once

#include "daw_engine.hpp"

#include <filesystem>
#include <string>

namespace ventu::daw {

/*
 * Versioned, bounded, offline project persistence.
 *
 * Audio assets are embedded so a reopened project does not depend on the
 * original import path. Native processor instances are intentionally rejected
 * until their owning host exposes a reviewed, versioned state contract.
 */
[[nodiscard]] bool saveProjectToFile(
    const Project& project,
    const std::filesystem::path& path,
    std::string& error);

[[nodiscard]] bool loadProjectFromFile(
    const std::filesystem::path& path,
    Project& project,
    std::string& error);

} // namespace ventu::daw
