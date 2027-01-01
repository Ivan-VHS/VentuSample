# Native Control Center

VentuSample's Control Center is a Qt 6 Widgets dialog embedded in
VentuSample Studio. It reads `control-center/catalog.json` directly and
provides searchable navigation across the application's native modules,
contracts and tooling.

## Open

Run VentuSample Studio and choose **View & Navigation → Open Native Control
Center**. The portable Qt build embeds the catalogue as a resource; local file
opening is disabled when the source checkout is not available.

## Data and safety

- `catalog.json` is the source of truth for module names, status, role and
  repository-relative source paths.
- `validate.py` checks catalogue structure and path safety.
- The native dialog performs navigation only. It does not run shell commands,
  install plug-ins, mutate audio files or change DSP state.
- GitHub links are constrained to the configured repository origin.

## Verification

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --target VentuSample ventusample_repository_path_policy_tests ventusample_control_center_tests --parallel 2
ctest --test-dir build --output-on-failure -R "ventusample-repository-path-policy|ventusample-native-control-center"
python control-center/validate.py
```

The browser dashboard and its HTML/CSS/JavaScript shell have been retired.
There is no HTTP server or WebView fallback.
