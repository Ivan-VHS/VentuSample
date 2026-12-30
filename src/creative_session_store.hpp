#pragma once

#include "creative_session.hpp"

#include <filesystem>
#include <string>

namespace ventu::session {

inline constexpr std::size_t MaxSessionFileBytes = 1024u * 1024u;

/* Bounded local persistence. Writes replace the destination atomically. */
bool saveToFile(const std::filesystem::path& path,
                const CreativeSession& session, std::string& error);
bool loadFromFile(const std::filesystem::path& path,
                  CreativeSession& session, std::string& error);

} // namespace ventu::session
