# DAK appearance adapter — Ivan-VHS/VentuSample

Scope: audio workstation chrome, sample browser and waveform presentation.

This prepared-opt-in adapter exposes Signal Gold, Ivory and Blackline theme tokens for the workstation chrome and sample presentation UI. Import `theme.css` and set `data-dak-theme` on the presentation root to adopt it. It must remain visually separate from audio data, meters, signal processing, waveform values and playback state.

Guard: Does not change audio processing, DSP, routing, playback or plugin behavior.

Test: `node --test integrations/dak-appearance/adapter.test.mjs`. Canonical DAK theme contract: https://github.com/Ivan-VHS/DAK/blob/main/distribution/dak-appearance-theme-contract.v1.json
