#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace ventu::daw {

enum class NativeModuleKind {
    Vst3Bundle,
    WindowsDll,
    UnixSharedObject,
    AppleDynamicLibrary,
    Unsupported
};

// This classifies file containers only. ABI validation and code loading remain
// with Steinberg's VST3 hosting SDK, and callers must supply trusted locations.
[[nodiscard]] inline NativeModuleKind classifyNativeModulePath(
    const std::filesystem::path& path) noexcept {
    auto extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    if (extension == ".vst3") return NativeModuleKind::Vst3Bundle;
    if (extension == ".dll") return NativeModuleKind::WindowsDll;
    if (extension == ".so") return NativeModuleKind::UnixSharedObject;
    if (extension == ".dylib") return NativeModuleKind::AppleDynamicLibrary;
    return NativeModuleKind::Unsupported;
}

[[nodiscard]] inline bool isSupportedNativeModulePath(
    const std::filesystem::path& path) noexcept {
    return classifyNativeModulePath(path) != NativeModuleKind::Unsupported;
}

} // namespace ventu::daw
