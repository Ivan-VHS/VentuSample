# VentuSample — Project Atlas

> Crate · Chop · Pocket · Arrange · Print

**Repository:** [Ivan-VHS/VentuSample](https://github.com/Ivan-VHS/VentuSample)  
**Type:** Offline audio workstation  
**Mission:** VentuSample turns seeded source material and bounded parameters into repeatable samples, arrangements, mixes and PCM exports. The same map connects generation, DSP, editing and delivery without implying a cloud or live-render service.

## From idea to reproducible crate

01. **Source** — Select or import bounded audio material with explicit metadata.
02. **Chop** — Split source material into repeatable slices and takes.
03. **Pocket** — Reshape pitch, timing and sample placement.
04. **Sound Design** — Apply supported offline DSP and seeded effects routing.
05. **Arrange and mix** — Compose tracks, buses, sends and repeatable session state.
06. **Print** — Render PCM output and a versioned pack/session manifest.

## Native product modules

| Module | Layer | Responsibility | Source |
|---|---|---|---|
| **Source catalog** | Input | Audio import, source identity and seed-aware session setup. | [docs/visual-atlas/IDENTITY.md](docs/visual-atlas/IDENTITY.md) |
| **Chop and Pocket** | Sample editing | Slice, resample and arrange repeatable sample material. | [docs/visual-atlas/IDENTITY.md](docs/visual-atlas/IDENTITY.md) |
| **Offline DSP** | Sound design | Supported filters, saturation, compression and seeded effects routing. | [README.md](README.md) |
| **Arrangement and session** | Production | Tracks, buses, sends, alternate takes and versioned creative-session data. | [README.md](README.md) |
| **Analysis and export** | Delivery | Peak/RMS and loudness analysis, PCM16 WAV and pack-manifest output. | [README.md](README.md) |
| **Qt workstation** | Presentation | Optional desktop application profile over the portable core. | [README.md](README.md) |

## Source of truth

| Source | Kind | Purpose | Path |
|---|---|---|---|
| **Product overview** | overview | Deterministic generation, multitrack production and build profiles. | [README.md](README.md) |
| **Visual identity and product map** | identity | The Crate / Chop / Print vocabulary and verified product surfaces. | [docs/visual-atlas/IDENTITY.md](docs/visual-atlas/IDENTITY.md) |
| **Architecture** | architecture | Core ownership and subsystem boundaries. | [ARCHITECTURE.md](ARCHITECTURE.md) |

## Verification

### Configure portable release

> cmake --preset portable-release

Configures the portable core without requiring the Qt workstation.

### Build portable release

> cmake --build --preset portable-release --parallel 2

Builds the portable release profile.

### Run tests

> ctest --preset portable-release

Runs the documented portable test preset.

## Product contracts

### Deterministic offline product

The product map describes seeded, bounded, offline generation and processing; it does not claim cloud rendering or a live performance engine.

### Desktop is a separate profile

The Qt workstation is a separate desktop build profile; optional VST3 hosting depends on the official Steinberg SDK.

### Audio ownership stays here

Other repositories may orchestrate or consume rendered audio, but audio-production and DSP ownership remains in VentuSample.

## Ecosystem links

| Repository | Responsibility |
|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Can provide language/tooling integration; it does not duplicate the audio engine. |
| [DIND](https://github.com/Ivan-VHS/DIND) | Consumes a mastered VentuSample WAV in the documented short-anime delivery path. |

---

Generated from project-atlas/atlas.json by tools/project_atlas.py.
This is a Markdown architecture map. The application interface and audio runtime are native C/C++ and Qt modules.
