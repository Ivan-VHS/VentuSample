# VentuSample — Hip-Hop Beat & Sample Pack Generator

**Create complete beats. Build cohesive sample packs. Keep every render reproducible.**

VentuSample is a native desktop production tool with two primary jobs:

1. **Beat Generator** — create full hip-hop loops from a musical profile, BPM, key, groove, sound character and seed. Explore deterministic variations, audition the results and print the selected beat.
2. **Sample Pack Builder** — generate organized one-shot collections and reusable source material with consistent sound, filenames, WAV exports and a versioned manifest.

Everything in the application exists to make one of those two outcomes faster, better or easier to verify. Arrangement, chopping, sound design, DSP, analysis, MIDI, mastering and playback are supporting capabilities — not competing product destinations.

## The main creative flow

```text
Choose a direction
  → select a hip-hop profile, tempo, key and groove
  → generate a beat or sample-pack variation
  → audition and compare takes
  → refine the pocket, source, texture and balance
  → export WAV + MIDI (when applicable) + pack manifest
```

The shared C++20/C11 engine renders locally and uses explicit seeds and parameters for repeatable output. The pack generator records the settings and output files in versioned metadata. Source audio is treated as user-provided material and is not silently overwritten or uploaded.

## Two primary workflows

### Beat Generator

Build a complete loop or work on its musical layers:

- Full Loop, Melody, Drums and Bass targets.
- Fourteen procedural hip-hop and adjacent style profiles.
- BPM, key, scale, bars, swing, snare placement, triplet rolls and micro-humanization.
- Seeded variations for side-by-side creative decisions.
- Offline texture, filtering, saturation, stereo and bus processing.
- WAV print and optional MIDI sidecar export.

### Sample Pack Builder

Create a collection rather than a single render:

- One-Shot Kit generation with multiple variations.
- Consistent WAV format, names and pack metadata.
- Source inspection, bounded import and sample-quality checks.
- Chop, pitch and resampling tools for user-selected audio.
- Pack manifests with parameters, seed and provenance details.
- No overwrite of an existing output folder.

The product roadmap prioritizes cohesion across the pack: useful coverage, consistent loudness and tone, clean file organization, sensible variation and a trustworthy manifest.

## Supporting tools

The existing CRATE workflow supplies the shared production language for source selection, chopping, pocket, drums, loops, texture and print. The sample workbench, offline DSP rack, quality analysis, MIDI export, playback and arrangement tools support the two primary workflows.

The multitrack DAW and optional plug-in hosting remain secondary tools. They do not define the home screen, the primary navigation or the release promise. See [Ventu DAW Studio v1](docs/VENTU_DAW_STUDIO_V1.md) for its explicit implementation boundaries.

Application/game/OS sound-pack creation through Creative Pack Foundry is an auxiliary workflow, not the main Sample Pack Builder.

## Product contract and implementation

- [Product direction: Beat + Pack first](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Product system](PRODUCT_SYSTEM.md)
- [Feature matrix and implementation boundaries](docs/FEATURES.md)
- [CRATE production workflow](docs/CRATE_PRODUCTION_SUITE_RU.md)
- [Pack schema v3](schemas/ventusample.pack.v3.schema.json)
- [Architecture map](PROJECT_ATLAS.md)

The product contract is recorded in [product-core/product-direction.v1.json](product-core/product-direction.v1.json) and checked by the `ventusample-product-direction` test. Product claims must stay aligned with code, schemas, fixtures and tests; a screen or document alone does not count as implementation evidence.

## Technology and requirements

- CMake 3.21 or newer.
- C++20 and C11 toolchains.
- Qt 6 Widgets for the native desktop application.
- Optional .NET 10 SDK for the additional full-song composition engine.

Neural model weights are not bundled. The primary beat and pack generation path is local and procedural; optional components must not be required for its core build.

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The native core remains buildable without optional .NET components. The Qt desktop target is enabled when a compatible Qt 6 installation is available.

## Scope

VentuSample is the audio engine owner in the Ivan-VHS project family. Other applications may consume exported audio and validated pack metadata, but they must not create a competing sample or beat-generation engine.

## Contributing and license

See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [LICENSE](LICENSE).
