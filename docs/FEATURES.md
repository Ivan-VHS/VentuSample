# Feature matrix

VentuSample has two primary product workflows. The table below separates the core generation promise from the tools that support it.

| Priority | Feature | Contract | Status / boundary |
|---|---|---|---|
| **Primary** | Beat Generator | Full hip-hop loop with profile, BPM, key/scale, groove, phrase length and sound character | Implemented deterministic offline render; four layer/full-loop targets |
| **Primary** | Sample Pack Builder | Multi-variation One-Shot Kit with WAV files and versioned manifest | Implemented in the shared generator; pack cohesion improvements remain a core roadmap priority |
| **Shared core** | Profiles and variations | 14 procedural styles; explicit seed and variation index | Implemented |
| **Shared core** | Rhythm and pocket | BPM 60–190, swing, snare offset, triplet rolls and micro-humanization | Implemented |
| **Shared core** | Source / chop | Bounded WAV import, four generator slices, semitone resampling; separate Sample Workbench supports richer chop maps | Implemented with stated bounds |
| **Shared core** | Offline DSP and sound character | Filtering, saturation, linked stereo compression and deterministic effect routing | Implemented; offline |
| **Shared core** | Render and export | WAV export, pack manifest v1/v2/v3 compatibility and optional MIDI sidecar | Implemented; output claims must match the selected schema and renderer |
| **Shared core** | Quality analysis | Peak, RMS, crest, spectrum and render diagnostics | Implemented offline; metrics are not rights or genre certification |
| **Supporting** | Playback | Local file audition through Qt Multimedia | Implemented desktop adapter; separate from offline rendering |
| **Supporting** | DAW project graph | Tracks, clips, takes, buses, sends, automation and insert chains | Native C++20 engine |
| **Supporting** | DAW arrangement UI | Track/bus list, clip/take hierarchy and WAV import | Secondary Qt workspace; see DAW implementation boundaries |
| **Supporting** | VST3 effect hosting | Optional official Steinberg SDK host | Optional build; not needed for beat or pack generation |
| **Supporting** | Mastering / print | Offline mastering and output protection | Shared output stage; no unsupported loudness-certification claims |
| **Auxiliary** | Creative Pack Foundry | Specialized application/game/system sound packs | Extension workflow; not the main Sample Pack Builder |
| **Auxiliary** | DSP rack, plug-in catalog and experiments | Advanced sound-design utilities | Supporting tools, not primary navigation |

## Product-level acceptance

- The application opens on **Паки и биты**.
- Beat Generator and Sample Pack Builder are the only two primary header actions.
- Selecting Beat Generator routes to the full-loop target; selecting Sample Pack Builder routes to One-Shot Kit.
- The main render button and confirmation dialog reflect the selected target.
- Results sit directly after the generator workspace.
- DAW/arrangement, DSP/effects and specialized pack tools remain reachable without displacing the two main workflows.
- Both primary workflows use the existing deterministic generation path and manifest contract.

## Technical boundaries

The primary generation path is offline and local. The optional .NET full-song engine, Qt audio-device adapters and optional VST3 hosting are not prerequisites for generating beats or packs. Do not describe live recording, live monitoring, plug-in isolation, rights clearance or loudness certification unless the corresponding implementation and tests prove those claims.

The [CRATE production workflow](CRATE_PRODUCTION_SUITE_RU.md) describes the shared producer route. The [Ventu DAW Studio v1](VENTU_DAW_STUDIO_V1.md) document describes the secondary arrangement workspace.
