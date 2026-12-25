# VentuSample Studio — 16:9 native interface

## Visual direction

A precision sample workstation in a deep graphite shell, with arctic cyan for selected/active work, champagne amber for transport and secondary emphasis, and green reserved for genuine ready/healthy states.

| Token | Value |
|---|---|
| Canvas | `#0B1118` |
| Panel | `#121C26` |
| Raised panel | `#1B2A36` |
| Border | `#2D414F` |
| Text | `#F1F6F8` |
| Muted text | `#93A6B3` |
| Primary accent | `#67D9E5` |
| Secondary accent | `#E9BD86` |
| Success | `#42D59A` |
| Alternate signal | `#B69CEB` |

## Canvas and sizing

The primary desktop reference is **1600 × 900 (16:9)**. The interface is designed to scale to 1280 × 720 and 1920 × 1080 while retaining the same panel hierarchy. The native window opens at 1600 × 900 when the available desktop area permits it.

The main application avoids one continuous vertical generator form. Each production stage has its own workspace page, so profile, rhythm, processing, source/chop and print controls are not all stacked into one viewport. Device controls and the DAW transport remain in compact horizontal strips.

## Generator workspaces

1. **Profile** — genre, output type, key, scale, sampler character, timbre, sample rate, tempo, bar count, variations and seed.
2. **Rhythm** — swing, density, sampler grit, saturation and stereo width.
3. **Process** — filters, humanization, triplet rolls, vinyl texture, stochastic chain, trigger, effect pool, topology, peak normalization and PCM16 export options.
4. **Chop / Source** — source WAV, source blend, pitch, MPC chop grid and Music DNA analysis/application.
5. **Render / Print** — export destination, Composition Rework guidance, generation, cancel, progress and result state.

These pages reuse the existing generator model and controls. The layout change does not introduce new audio-generation capabilities.

## DAW workspace

The DAW keeps device input/output selection, track/bus/import actions, transport and print controls, plus the UTKA insert strip at the top.

The central area has two surfaces:

- **Arrangement / Waveform** — a read-only multitrack overview with a musical bar ruler and waveform peaks derived from each clip's active take. It does not fabricate live audio data.
- **Track / Take** — the existing selectable track, clip and take hierarchy.

Take-comp range controls, track gain/pan/mute/solo/record-arm/output routing, master gain and transport meter remain visible below the arrangement area.

## Visual and interaction rules

- Keep panel geometry compact and consistent; use opaque panels behind waveforms and plots.
- Keep keyboard focus, accessible names, and visible disabled states.
- Use colour as a secondary signal; labels and state text remain explicit.
- Respect reduced-motion preferences already present in the application.
- Do not describe a concept-only value as live telemetry.
- Do not claim the waveform overview is an editor; editing and take selection remain in existing controls.

## Verification status

The native UI and its waveform overview have been added on the `feat/ventusample-neural-studio-16x9` branch. A successful compile, automated test run, and screenshot comparison are still required before calling the redesign fully verified.
