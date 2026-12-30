# VentuSample — Documentation Profile v1

> **Purpose:** make every VentuSample product, audio-engine, DSP, plugin and workflow document independently understandable while preserving deterministic sample-generation and signal-processing contracts.
>
> **Role:** repository-specific editorial profile. The shared normative rules live in [Ivan-VHS Unified Documentation and Semantics Standard v1.3](https://github.com/Ivan-VHS/DAK/blob/docs/standalone-visual-documentation-v1/docs/UNIFIED_DOCUMENTATION_STANDARD.md).

## Reader context

VentuSample is a native hip-hop sample-creation and multitrack music workstation. It contains deterministic sample generation, audio processing, a sample library and an evolving multitrack DAW workflow. Each page must identify whether it describes the generator, offline renderer, live playback/recording, DSP, plugin host, desktop UI, preset/resource format or integration.

## Facts every relevant page must keep explicit

- Distinguish deterministic/offline rendering from live playback, device I/O and recording.
- State sample rate, channel count/layout, sample format, frame count, bit depth, parameter units and supported ranges whenever relevant.
- Preserve random seeds, deterministic variation rules, ordering of processing stages and output-normalization behavior.
- For recording, name the selected input device, explicit arm/start action, buffer/latency assumptions and resulting take semantics.
- For timeline and mixer behavior, document clip/take ownership, track/bus routing, gain/pan laws, automation, sends and processor order only to the extent implemented.
- Distinguish native DSP from optional VST3 hosting and state required SDK/provider gates.
- A visible UI control or project graph does not prove project save/load, crash recovery, plugin-state persistence, automatic latency compensation or other unimplemented DAW features.
- Keep audio content, sample provenance, rights and third-party notices distinct from technical render validity.

## Recommended visual treatment

| Document subject | Useful visual |
|---|---|
| Sample generation | Prompt/parameters → deterministic engine → processing → sample artifact. |
| Audio engine | Signal-flow diagram with rate, channel and format annotations. |
| Multitrack | Track/bus/send graph with pre/post-fader positions. |
| Recording | Input device → arm → capture → take → playback/print sequence. |
| Plugin host | Host/SDK/provider lifecycle and failure/latency boundaries. |
| Presets | Parameter table with units, ranges, defaults and seed behavior. |

## Self-contained page pattern

1. At a glance: workflow, execution mode, supported format and maturity.
2. Inputs and preconditions: source, device, project, seed, format and host requirements.
3. Contract: parameter ranges, data ownership, signal format and output behavior.
4. Signal/workflow: ordered stages and a valid reproducible example.
5. Limits: real-time/offline boundary, unsupported editor functions and provider gates.
6. Verification: deterministic fixtures, audio assertions, output inspection and known caveats.

## Acceptance

- [ ] Offline and real-time behavior are never conflated.
- [ ] Format, rate, channel, unit, seed and range details are preserved.
- [ ] An unexposed or planned DAW operation is not presented as implemented.
- [ ] Signal-flow visuals identify processing order and routing semantics.
- [ ] Provenance and rights statements remain intact.
