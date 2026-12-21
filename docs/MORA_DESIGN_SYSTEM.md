# Mora integration · VentuSample

VentuSample's Qt desktop stylesheet consumes the shared Mora palette through `src/mora_theme.hpp`. Page/surface colors, the purple primary action, teal keyboard focus, selection and semantic danger colors are centralized in a small native adapter.

The existing Qt UI, preset workflow, DSP controls, generation behavior, plugin-manager boundaries, BPM indicator and motion preferences remain in place. The stylesheet uses the shared Mora corner and spacing language while preserving the studio's dense parameter layout.

The portable token mirror is `mora/theme.json`; the native UI remains a Qt application rather than an embedded browser.

## Implementation map

| Surface | Mora behavior |
|---|---|
| Page / panels | shared indigo and light surfaces |
| Primary controls | violet action and matching foreground |
| Focus | teal keyboard-focus accent |
| Selection | shared semantic selection fill |
| Danger states | contrast-safe semantic danger pair |
| Dense studio controls | Qt-native widgets and existing layout |

The Qt target includes `mora_theme.hpp` directly. Rendering, WAV I/O, DSP, presets and plugin lifecycle continue to run through their existing native code paths.


## Retro-Future Luxury UI v1

VentuSample adopts [RETRO_FUTURE_LUXURY_UI_STANDARD_V1.md](RETRO_FUTURE_LUXURY_UI_STANDARD_V1.md) as a studio-chrome extension. The Qt theme is centralized in `src/mora_theme.hpp`: Dark keeps violet primary/magenta audio signal/mint focus; Light uses a restrained blue primary with independent danger and signal roles; Amber provides a premium charcoal/champagne-metal profile with coral critical states. These themes are actual token families, not a recoloring of rendered waveforms or audio content.

The title/menu/status chrome now uses Qt's native menu/status surfaces, a clear command hierarchy and tactile focus/selected states. The workstation remains content-first: parameter forms and render/log outputs do not inherit glass blur or ambient motion. The palette and material contract is covered by `tests/test_ui_materials.cpp`.
