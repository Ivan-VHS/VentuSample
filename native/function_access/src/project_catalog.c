#include "ivh/function_access.h"

const fa_item fa_project_items[] = {
    {"sample-generator", "Procedural sample generator", "Creation", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "Qt Generator tab / generator.cpp", "Current generator host is C++20; a C port has not yet been completed."},
    {"midi-export", "MIDI export", "Creation", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "File menu → Export MIDI", "The current UI action is hosted by Qt desktop."},
    {"presets-ab", "Preset store and A/B slots", "Workflow", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "Presets menu", "Persistence is implemented in the C++ desktop host."},
    {"workspace-plugins-20", "20 first-party plugins", "Extensions", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "Plugins → Plugin Manager", "Manifest discovery is metadata-only until a reviewed C handler is attached."},
    {"quantum-audio-133", "Quantum Audio Engine · 133 descriptors", "DSP", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "Plugins → Quantum Audio Engine", "133 identities reuse 21 kernels; they are not 133 unique algorithms."},
    {"audio-suite-66", "Ventu Audio Suite · 66 effects", "DSP", FA_STATUS_PARTIAL, FA_ROUTE_C_API, "src/native_dsp and audio-suite APIs", "C DSP leaves exist; the full rack/host is not yet a C GUI."},
    {"stochastic-router", "Stochastic Routing", "DSP", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "Plugins → Stochastic Router", "Offline bounded DSP; current integration uses C++ host."},
    {"cineforge", "CINEFORGE Stem Engine", "Creation", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "Plugins → CineForge", "No neural inference or real-time engine is implied."},
    {"wav-io", "Bounded WAV I/O", "Media", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "src/native_dsp/wav_processor.c", "Offline PCM processing; source file is preserved."},
    {"plugin-registry", "Plugin registry and lifecycle", "Extensions", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "src/plugin_manager.cpp", "Current manager uses the C++ desktop host."},
    {"function-access-c", "Native C function registry", "Developer tools", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "native/function_access", "Searchable C11 catalogue; no backend action is fabricated."}
};
const size_t fa_project_item_count = sizeof(fa_project_items) / sizeof(fa_project_items[0]);
