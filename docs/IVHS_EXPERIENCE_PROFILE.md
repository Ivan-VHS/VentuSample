# VentuSample — IVHS Experience Profile

**Product role:** deterministic sample generation, audio processing and multitrack production workstation.  
**Shared authority:** [IVHS Design System 2027](https://github.com/Ivan-VHS/Reaper/blob/chore/ivhs-experience-system-2026-12/docs/IVHS_DESIGN_SYSTEM_2027.md).

## Experience direction

**Modern Audio Atelier.** Use the portfolio's quiet geometry and typography in a dark, stable studio environment. Give the timeline, tracks, mixer and waveform the space they need; do not make the workstation look like a generic admin dashboard.

## Local rules

- Use signal yellow for selected clips, active transport context and primary actions—not as a substitute for audio signal colors.
- Waveforms, peak/RMS meters, clipping indicators and loudness data keep their domain-specific semantics and contrast.
- Keep transport state, recording state, device selection and routing explicit and visible. Never start capture or playback as a decorative effect.
- Use consistent track/bus headers, aligned faders and meters, stable panel spacing and readable automation lanes.
- Keep destructive audio operations and overwrites clearly scoped with a safe cancel path.
- Respect the documented DAW v1 feature boundaries; do not imply unavailable project save/load, MIDI, automation editing or plug-in parity.

## Primary composition

Transport and project context at the top, timeline/arrangement as the dominant surface, mixer and device routing in a lower or contextual plane, and a collapsible browser for samples and generated packs.

## Do not

Do not move audio ownership into other repositories, recolor the signal to satisfy brand consistency, or claim hard-real-time guarantees without certification evidence.
