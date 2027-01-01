# VentuSample Native Module Catalog

The former browser-based Crate Kit and Smart Plugin Manager previews have been
retired. Their controls were local mock state and did not connect to the audio
host, plug-in ABI or DSP graph.

The supported production surface is the native Qt 6 Widgets workstation.

## Native application modules

| Module | Native implementation | Role |
|---|---|---|
| Studio main window | `src/mainwindow.cpp` | Primary workspace and navigation |
| CineForge | `src/cineforge_window.cpp` | Cohesive sound-pack generation |
| Audio Suite | `src/audio_suite.cpp` | Native DSP tools and effect catalog |
| Ventu DAW | `src/daw_studio_widget.cpp` | Track, bus and device-connected workflow |
| Project Quality | `src/project_quality.cpp` | Project/session analysis |
| Plugin Manager | `src/plugin_manager.cpp` | Native plug-in discovery, validation and lifecycle |

## REAPER tools

- Track Health: `integrations/cockos-reaper/Kora_Track_Health.lua`
- Marker Report: `integrations/cockos-reaper/Kora_Marker_Region_Report.lua`

These remain host scripts and are not reimplemented as browser pages.

## Build

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --target VentuSample --parallel 2
```

The application and its modules are compiled into the native workstation.
There is no local HTTP server, WebView, HTML, CSS or JavaScript launcher.
