# VentuSample — DAK Desktop registration

**Status:** specified, not activated.  
**Purpose:** optional registration of the VentuSample host-native desktop application.

## Manifest contract

`manifest.json` follows the versioned DAK host-desktop application manifest and records platform-specific Qt desktop entry points:

- Windows: `build/Release/VentuSample.exe`
- Linux: `build/VentuSample`

Both targets require the desktop build to have completed with Qt 6 Widgets available. The portable core build does not produce a desktop application.

The manifest is not an active launcher. The DAK browser reference preview cannot start native programs; the Qt 6 host-native shell does not execute manifest command strings. No process broker, packaging hook or device/audio permission is introduced here.

## Build

Use the project's CMake workflow. On Windows, configure with MSVC and Qt 6 Widgets; on Linux, use the documented CMake/Ninja/Qt 6 desktop build. Run CTest before using the generated executable.

## Security and audio boundary

A future native launcher must validate the manifest and executable path beneath a trusted installation root, choose only the entry point for the current platform, pass arguments without shell interpolation and request explicit operator approval.

VentuSample's generation and DSP remain offline. This declaration does not turn the application into a DAW, real-time audio host or audio-device service.

[VentuSample project README](../../README.md) · [DAK repository](https://github.com/Ivan-VHS/DAK)
