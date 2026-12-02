# Contributing to VentuSample

VentuSample is a local, offline sample-generation workstation. Preserve deterministic rendering, bounded output sizes, honest audio metadata and the separation between the DSP core and the optional Qt desktop shell.

## Source of truth

- Product scope and commands: README.md.
- Native targets, options and CTest: CMakeLists.txt.
- Public audio/data formats: schemas and format documentation.
- Module ownership and signal path: docs/ARCHITECTURE.md.
- Architecture decisions: docs/adr/; numeric references: math/README.md.

See [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md). CMake owns the actual build; docs must not create parallel command definitions.

## Architecture decisions and mathematical traceability

Add ADRs for DSP ownership, offline-pipeline ordering, Qt/core boundaries, plugin lifecycle or pack compatibility. Use `@math-ref MATH-VENTU-<DOMAIN>-<NNN>` only for non-trivial DSP/numeric algorithms, with sample rate, channels, precision, clipping/bounds, implementation and deterministic fixtures.

## Before opening a pull request

1. Add a deterministic core test for DSP, validation or export behaviour.
2. Keep expensive rendering off the Qt event thread and join worker threads safely.
3. Validate all user-controlled settings before rendering or writing files.
4. Do not embed local source-sample paths in portable presets unless the user explicitly exports that path.
5. Do not claim copyright, ownership or licence clearance for generated or imported audio.

## Local verification

```sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The DSP core and its tests should remain buildable when Qt 6 is unavailable. When changing the Qt shell, test the desktop target on a Qt-enabled host.

## Pull request expectations

Describe changes to sound, parameter ranges, file formats and reproducibility. Include a sample manifest or screenshot when it improves review, but do not commit large rendered audio packs. Avoid issue-closing keywords in PR descriptions; maintainers close issues after review.

## Shared report format

To wrap an existing JSON result in the common report metadata contract, run python tools/report_envelope.py --tool ventusample --version VERSION < result.json. Keep the tool-specific payload unchanged. Tests live in tests/test_report_envelope.py.

## Naming review

For a naming change, follow [the Infernal naming standard](docs/INFERNAL_NAMING_STANDARD.md). Include the current name, A/B/C alternatives, selected canonical name (or a reason to retain the existing name), semantic rationale, compatibility impact and exact verification evidence in the PR. Keep naming-only changes focused and do not silently break public, persisted or cross-repository contracts.
