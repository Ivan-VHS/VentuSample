# VentuSample Native Workstation UI

The former standalone visual shell was only a browser preview. It did not
connect to the production audio engine and has been retired.

## Supported application surface

VentuSample Studio is a native Qt 6 Widgets application. Its main window owns
the project workspace, generator controls, sample workflow, mixer surfaces and
navigation. The relevant implementation sources include:

- `src/mainwindow.cpp` / `src/mainwindow.hpp`: primary Studio surface.
- `src/daw_studio_widget.cpp`: native multitrack workstation.
- `src/cineforge_window.cpp`: cohesive sample-pack generation.
- `src/audio_suite.cpp`: effect catalog and native audio tools.
- `src/plugin_manager.cpp`: plug-in discovery and lifecycle.
- `src/ui_ux.cpp`, `src/mora_theme.cpp` and
  `src/ventu_concept_theme.cpp`: native appearance and interaction.

## Native UI rules

- Build every production screen into the Qt application and its internal
  module tree; do not add HTML, CSS, JavaScript, WebView or browser runtimes.
- Keep DSP, generation and session behavior in the C/C++ domain layer.
- Keep all audio processing off the UI thread; use bounded queues and explicit
  cancellation for long-running work.
- Preserve accessible names, keyboard focus, resizable layouts and clear
  busy/error states.
- A visual concept is not production UI until the native data model, service,
  error paths and tests are connected.

## Build and verify

```sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
```

The optional Qt desktop profile is enabled with
`-DVENTU_BUILD_DESKTOP=ON` when Qt 6 Widgets and the required platform
dependencies are available.
