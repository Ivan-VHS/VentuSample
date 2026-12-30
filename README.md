# VentuSample: Native Hip-Hop Sample and Music Workstation

> **Shared style canon:** [Ivan-VHS / Infernal Systems](IVAN_VHS_STYLE_MANIFESTO.md) · [AI context](SYSTEM_CONTEXT.prompt)


**Windows release trust:** tag builds can Authenticode-sign the application and setup installer before publication, retaining GitHub provenance attestations. See [release trust guidance](docs/RELEASE_TRUST.md); this does not bypass SmartScreen or antivirus scanning.

![Ivan-VHS](assets/ivan-vhs-brand.svg)

> **Project Atlas:** [Native Markdown architecture map](PROJECT_ATLAS.md) · [Native Qt Control Center guide](CONTROL_CENTER.md)


**Deterministic sample creation and multitrack audio production.**
[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)

- **Engine:** [src/](src/) · [engines/](engines/) · [native/](native/) · [native-autofill/](native-autofill/)
- **Workstation:** [studio/](studio/) · [ui/](ui/) · [control-center/](control-center/) · [mobile/](mobile/) · [mini-apps/](mini-apps/)
- **Audio resources:** [assets/](assets/) · [presets/](presets/) · [config/](config/) · [vocabulary/](vocabulary/) · [data/](data/)
- **Contracts + QA:** [schemas/](schemas/) · [integrations/](integrations/) · [tests/](tests/) · [examples/](examples/)
- **Docs + design:** [docs/](docs/) · [design-system/](design-system/) · [site/README.md](site/README.md)
- **Tooling + governance:** [.github/](.github/) · [automation/](automation/) · [scripts/](scripts/) · [tools/](tools/) · [cmake/](cmake/) · [.architecture/](.architecture/) · [.vhs/](.vhs/)
## Ventu DAW v1

The VentuSample Studio home screen follows a three-column 16:9 workstation composition: Neural Prompt & Timbre Lab on the left, Arrangement / Multi-Track plus Spectral Waveform in the centre, and the generated Sample Library / Generation History on the right. The top transport row provides Studio Home / Live DAW / DSP Rack navigation; a five-item workspace bar switches the Profile, Rhythm, Process, Chop / Source and Render / Print parameter pages. The creative brief is informational; explicit parameters continue to control deterministic rendering.

The Ventu DAW tab adds a device-connected multitrack workflow to the existing generator:

- Create audio tracks and buses; import bounded PCM16 WAV audio as timeline clips.
- Keep alternate takes on a clip and choose which take is active.
- Play the arrangement through the selected output device. Select input/output devices explicitly.
- Arm an audio track and capture a new take from the selected input. Recording starts only when the user activates the transport.
- Control channel gain, pan, mute, solo, record arm and output-bus routing; adjust master gain and observe peak/RMS meters.
- Print the shared project mix to PCM16 WAV through Ventu's linked true-peak offline mastering path.
- Optionally insert native VST3 audio effects and edit their normalized parameters when the official Steinberg SDK host is enabled.

The portable C++20 project graph also supports pre/post-fader sends, gain/pan automation lanes, ordered track/master insert chains and processor latency/tail reporting. The first desktop mixer exposes the basic channel controls; send and automation editors remain future UI work.

### V1 boundaries

V1 is a real, limited DAW foundation, not a claim of feature parity with established workstations. The current desktop UI does not yet provide project save/load and crash recovery, undo/redo, waveform rendering/editing, clip drag/trim/fades, grid/snap, loop/punch regions, MIDI playback/recording/instruments, a piano roll, send/automation lane editors, native VST3 editor embedding, plug-in state persistence, automatic plug-in delay compensation, sidechain/multi-bus plug-in layouts or high-quality sample-rate conversion.

DAW imports currently use the existing bounded PCM16 WAV loader and clips in one session must share a sample rate. The audio-device adapter preallocates fixed blocks and keeps file/UI work out of its QIODevice methods, but Qt and OS audio backends are not represented as hard-real-time certified. Plug-ins execute native code in-process; load only trusted modules.

## What the generator produces

The generator turns repeatable configurations into local audio files and versioned pack metadata. Under the same supported implementation, inputs and seed are intended to reproduce the same generated result.

![VENTUSAMPLE — visual concept board](docs/uiux/concept-board.svg)

> **Visual concept:** [Open board](docs/uiux/concept-board.svg) · [Refresh specification](docs/uiux/CONCEPT_REFRESH_2026.md) · [16:9 native workstation specification](docs/uiux/NEURAL_WORKSTATION_16X9.md). The SVG is a concept reference; consult the new specification for the current native implementation status.

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg).


> **Experience system:** [IVHS Design System 2027](https://github.com/Ivan-VHS/Reaper/blob/chore/ivhs-experience-system-2026-12/docs/IVHS_DESIGN_SYSTEM_2027.md) · [Local product profile](docs/IVHS_EXPERIENCE_PROFILE.md)

![Ivan-VHS brand standard](assets/ivan-vhs-brand.svg)

The canonical portfolio lockup follows the **Ivan-VHS brand standard**. Product identity, interoperability references and third-party notices remain distinct.

> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).
> **Unified experience:** [IVHS Unified Experience 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_UNIFIED_EXPERIENCE_2027.md)

> **Design convergence:** [IVHS Visual Convergence 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PORTFOLIO_DESIGN_CONVERGENCE_2027.md) · [Product naming](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PRODUCT_NAMING_STANDARD.md)

> **Shared experience system:** [IVHS Modern Editorial 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_MODERN_EDITORIAL_2027.md).

VentuSample is a desktop audio workstation for arranging, recording, mixing and mastering audio, alongside its deterministic sample generator. Its portable engine combines C11 DSP components with a C++20 multitrack graph. The Qt 6 desktop application uses Qt Multimedia for explicit audio-device input/output; native VST3 effect hosting is optional and uses the official Steinberg SDK.

## Features

- Native desktop interface built with Qt 6 Widgets.
- C++20 and C11 core for procedural generation, sample handling and offline DSP.
- Seeded, reproducible stereo patterns across 14 hip-hop and adjacent style profiles.
- WAV import for PCM16, PCM24 and IEEE Float32 sources, with selectable 4/8/16/32 cuts per bar and semitone resampling.
- PCM16 WAV export with peak and RMS metadata.
- Pack manifests, bounded asset inspection and deterministic metadata comparison.
- Optional local C# music engine for arrangement and full-song rendering when the .NET 10 SDK is available.

## Technology and requirements

- CMake 3.21 or newer.
- C++20 and C11 toolchains.
- Qt 6 Widgets for the native desktop interface.
- .NET 10 SDK for the optional C# composition and rendering engine.

The CMake project can keep the native core buildable when the optional .NET SDK is unavailable. Neural model weights are not bundled; the music engine uses its documented procedural backend.

## Build and test

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The desktop target is enabled when a compatible Qt 6 installation is available. CMake reports when the optional .NET music engine is skipped.

## Project scope

VentuSample owns music production, sample generation, offline synthesis and audio rendering in this project family. Other applications can consume exported audio or reviewed pack data without embedding a second production engine.

## Documentation

Run `python tools/repository_atlas.py` to create `ATLAS.md`, a GitHub-renderable repository map. Run `python tools/repository_atlas.py --check` to validate discovered architecture JSON files.

## Contributing and license

See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [LICENSE](LICENSE).


## Market, enterprise and growth strategy

See the [2027 market positioning, enterprise packaging, SaaS fit, SEO and 90-day growth plan](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md). It distinguishes current capabilities from commercial roadmap items and defines measurable adoption goals.


## Product site and market operations

- **Public product page source:** [product-site/index.html](product-site/index.html)
- **Quick start, team evaluation and alternatives:** [product-site/guides/](product-site/guides/)
- **Market, demo and enterprise runbook:** [marketing/GO_TO_MARKET_SYSTEM.md](marketing/GO_TO_MARKET_SYSTEM.md)
- **Privacy-safe CRM import template:** [marketing/crm/lead-import-template.csv](marketing/crm/lead-import-template.csv)
- **Search and growth strategy:** [docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md)

The product site is a static source in this repository. Its quality workflow checks titles, descriptions, headings, structured data, local links and accessibility basics. After this change is merged, enable **Settings → Pages → Build and deployment → Source: GitHub Actions** to publish it. Verify the generated Pages URL before adding canonical URLs, a sitemap or a custom domain. The CRM template contains pseudonymous IDs only; keep contact data in an approved CRM, not in Git.
