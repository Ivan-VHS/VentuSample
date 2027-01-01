#include "creative_session_store.hpp"

#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <string>
#include <thread>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace ventu::session {
namespace {

std::filesystem::path temporaryPathFor(const std::filesystem::path& destination) {
    static std::atomic_uint64_t sequence{0u};
    const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto threadId = std::hash<std::thread::id>{}(std::this_thread::get_id());
    auto temporary = destination;
    temporary += ".tmp-" + std::to_string(now) + "-" +
                 std::to_string(threadId) + "-" +
                 std::to_string(sequence.fetch_add(1u, std::memory_order_relaxed));
    return temporary;
}

void removeTemporary(const std::filesystem::path& path) {
    std::error_code ignored;
    std::filesystem::remove(path, ignored);
}

} // namespace

bool saveToFile(const std::filesystem::path& path,
                const CreativeSession& session, std::string& error) {
    error.clear();
    if (path.empty() || path.filename().empty()) {
        error = "creative session destination path must name a file.";
        return false;
    }
    const std::string json = canonicalJson(session, error);
    if (!error.empty()) return false;
    if (json.size() > MaxSessionFileBytes) {
        error = "creative session JSON exceeds the 1 MiB file limit.";
        return false;
    }

    std::error_code filesystemError;
    const auto parent = path.has_parent_path() ? path.parent_path()
                                               : std::filesystem::current_path(filesystemError);
    if (filesystemError || !std::filesystem::is_directory(parent, filesystemError) ||
        filesystemError) {
        error = "creative session destination directory does not exist or is unavailable.";
        return false;
    }

    const auto temporary = temporaryPathFor(path);
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) {
            error = "could not create the temporary creative session file.";
            return false;
        }
        output.write(json.data(), static_cast<std::streamsize>(json.size()));
        output.flush();
        if (!output) {
            error = "could not write the complete creative session file.";
            output.close();
            removeTemporary(temporary);
            return false;
        }
        output.close();
        if (!output) {
            error = "could not close the temporary creative session file.";
            removeTemporary(temporary);
            return false;
        }
    }

#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = "could not atomically replace the creative session file (Windows error " +
                std::to_string(GetLastError()) + ").";
        removeTemporary(temporary);
        return false;
    }
#else
    std::filesystem::rename(temporary, path, filesystemError);
    if (filesystemError) {
        error = "could not atomically replace the creative session file: " +
                filesystemError.message();
        removeTemporary(temporary);
        return false;
    }
#endif
    return true;
}

bool loadFromFile(const std::filesystem::path& path,
                  CreativeSession& session, std::string& error) {
    error.clear();
    if (path.empty()) {
        error = "creative session source path must not be empty.";
        return false;
    }
    std::error_code filesystemError;
    const auto sourceStatus = std::filesystem::symlink_status(path, filesystemError);
    if (filesystemError || std::filesystem::is_symlink(sourceStatus) ||
        !std::filesystem::is_regular_file(sourceStatus)) {
        error = "creative session source must be an existing regular file, not a symbolic link or special path.";
        return false;
    }
    const auto size = std::filesystem::file_size(path, filesystemError);
    if (filesystemError) {
        error = "could not inspect the creative session file: " + filesystemError.message();
        return false;
    }
    if (size == 0u || size > MaxSessionFileBytes) {
        error = "creative session file must contain between 1 byte and 1 MiB.";
        return false;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "could not open the creative session file for reading.";
        return false;
    }
    std::string json(static_cast<std::size_t>(size), '\0');
    input.read(json.data(), static_cast<std::streamsize>(json.size()));
    if (input.gcount() != static_cast<std::streamsize>(json.size())) {
        error = "creative session file changed or ended while it was being read.";
        return false;
    }
    if (input.peek() != std::char_traits<char>::eof()) {
        error = "creative session file grew beyond its inspected size.";
        return false;
    }
    return fromCanonicalJson(json, session, error);
}

} // namespace ventu::session
