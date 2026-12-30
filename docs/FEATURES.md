# Feature matrix

| Feature | Contract |
|---|---|
| Playback Deck | Qt Multimedia local file playback; queue ≤512; seek, volume, device selection, speed, shuffle/repeat; local M3U only |
| Waveform preview | Non-mutating min/max envelope for WAV accepted by the bounded PCM16 reader; ≤1,800 columns in the desktop view |
| Generator | loops, melody, drums, bass, 8-hit kits |
| Composition Rework | 4/8/16-bar sectioned musical samples; harmony, motif, bass, drums, texture, optional source phrase rearrangement, WAV stems and MIDI events |
| Profiles | 14 procedural styles incl. Billionaire Golden Era |
| Golden Era | fixed four-slice order 0–2–1–3, kick/snare voicing, restrained hats |
| Source | PCM16 WAV, mono/stereo, 8–192 kHz, ≤128 MiB, ≤20M frames |
| Chop | Legacy generator: 4 slices. CRATE Sample Workbench: up to 64 transient/grid/micro/asymmetric slices, bounded low-amplitude boundary alignment and deterministic sequence rendering |
| MPC sample workbench | Per-lane sixteenth-step offset helper; Sample lane swing 54–58%; semitone resampling ±12; cut-on-next; attack/release shaping; rhythmic gate, parallel half-speed layer and tape-stop |
| Sample intelligence | Peak/RMS/crest, opening 150 ms RMS, approximate 20–110 Hz and 200–450 Hz bands, stereo correlation and source advisories; diagnostics only, not auto BPM/key/licence detection |
| Low-end / headroom guard | Optional sample-bus high-pass, phase-aligned low-frequency mono fold and non-expanding sample-peak ceiling (default −6 dBFS); true-peak mastering remains separate |
| Variation | fixed/derived seeds, phrase turns every 4 bars |
| Timing | shared drum/melody swing, snare offset, micro-humanization |
| Processing | filters, saturation, linked stereo bus compression |
| Export | PCM16 WAV + manifest v2; v1 compatibility retained |
| Analysis | peak, RMS, crest and gated integrated LUFS (BS.1770-5) per file; mastering report includes interpolated true peak and limiter reduction | bounded in-memory analysis; no audio-device access |
| Procedural instruments | Four native C++20 archetypes, bounded polyphony, MIDI-note rendering, seeded genome mutation/crossover and offline fitness diagnostics |
| Key labels | key/mode on pitched material; no fabricated drum key |
| Reaper | v1 manifest metrics/comparison; JSON only, no waveform audit |
| Ventu Audio Script v1 | bounded .vas source compiler; plugin catalogue resolution; offline transactional DSP plans; no general-purpose execution or real-time callback |
| QMR-20 | 20 quality × cohesion × rhythm controls and regression gates |

Integrated LUFS is reported for outputs at least 400 ms long. The opt-in offline mastering pass does not apply a programme-loudness target or claim EBU R128 programme compliance. See [Offline mastering](MASTERING.md).

Profiles are original procedural patterns, not artist or recording emulations.

## CRATE Hip-Hop Production Suite

- Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print rooms mapped to the existing offline audio core.
- Four starter presets using the current `ventusample.preset.v1` contract: East Coast 93, Boom Bap 88, G-Unit 93 and Golden Era 90.
- Native preset tests load all four JSON examples through the application preset parser.
- Production checks cover source bounds, chop placement, groove, drum balance, loop roles, texture, mix, WAV print and replay.
- This is a hip-hop workflow layer, not a real-time DAW, live recorder or VST/AU host.

Starter files: `examples/hip-hop-presets/`. Full room map and boundaries: [CRATE Production Suite](CRATE_PRODUCTION_SUITE.md) · [Sample Intelligence & MPC Workbench](SAMPLE_INTELLIGENCE_MPC_WORKBENCH.md) · [Russian edition](CRATE_PRODUCTION_SUITE_RU.md).

## Stochastic Router

- 8 weighted DSP effects, each independently selectable in the pool.
- Serial, parallel and hybrid graphs; file, bar and generator-onset triggers.
- Deterministic routing by seed and variation; manifest v2 route summaries.
- Wet ≤65%, feedback ≤72%, 5–20 ms fades, bounded RMS compensation and −0.3 dBFS sample-peak protection.
- Integrated into offline WAV export and exposed as the 19th built-in plugin.

## Automatic Sound Completion

- Deterministic signal-gap analysis with tonal balance, low-end stereo, crest, DC, clipping and true-peak evidence.
- Curated auto-selection from existing Quantum Audio modules; separate mastering finalizer.
- Source-bound plans, proposal revalidation and all-or-nothing offline application.
- Qt WAV workflow for profile selection, chain preview and separate-file export.
- No arbitrary extension loading or objective “perfect-sound” claim.

## Quantum Audio Engine

- 133 named audio DSP modules across five scientific/conceptual families.
- 21 reusable C++ DSP kernels with individual module IDs and parameter defaults.
- Ordered offline WAV processing chain with per-module Amount, Tone, Rate and Wet/Dry controls.
- Local chain and module-control persistence, signal scope and PCM16 WAV export.
- Independent native test target exercises every catalogue entry and invalid-input guards.
