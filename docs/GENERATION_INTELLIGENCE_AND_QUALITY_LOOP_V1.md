# VentuSample generation intelligence and quality loop v1

## What this slice adds

- A Reaper-native, deterministic generation-profile and offline-render admission contract.
- A bounded quality-gate decision over the existing VentuSample technical report: technical score, sample peak, true peak, RMS, crest factor, DC offset, clipping ratio, stereo correlation, mono fold-down and five-band energy facts (the contract currently consumes the five documented report slots for sub, low, upper-mid and air in addition to the other dimensions).
- A bounded candidate proposal for saturation, warmth, transient punch, stereo width, de-harsh amount and the output true-peak ceiling.
- A local/offline AI-adapter admission contract. Model output is accepted only as a six-number candidate inside fixed bounds and remains subject to owner review.
- A mixed-engine VAS preset combining the existing Quantum, Audio Suite and Humanizer catalogues.

## Render loop

1. Freeze a generation profile and deterministic seed.
2. Generate or import audio through the existing VentuSample engine.
3. Render the selected VAS chain and existing optional final stages offline.
4. Run the read-only Sample Quality Gate and save the report with the render.
5. Ask Reaper for a bounded next-candidate proposal.
6. Require explicit owner approval before using the proposed settings for another render.
7. Re-measure the new output. Stop when the technical gate passes, no safe rule matches, or six refinement rounds have been reached.

The Reaper contract never edits an audio buffer or writes a file. VentuSample remains the owner of audio rendering and technical analysis. A proposal changes only the next render's allow-listed controls; it does not claim to repair the already rendered file.

## AI status

This is an adapter and safety contract, not a connected neural model. The current repository already contains a separate Reaper neural-audio profile contract for offline work, but no production model inference backend is declared by this slice. Remote APIs, external audio upload and audio-callback execution are denied. A future local model must be versioned, reproducible, evaluated against a named dataset, and treated as an advice source rather than an authority.

## Sound quality and loudness

“Fatness” is not implemented as blindly raising every band or maximizing loudness. The existing DSP chain remains authoritative for saturation, transient shape, stereo width, mastering, true-peak and loudness measurement. The advisor reacts to measurable clipping, inter-sample peak, mono compatibility, crest, upper-mid energy and low-band balance. A technical pass is not a guarantee of artistic quality; listening review and genre-specific golden renders remain required.

## Current DAW and plugin limits

This slice does not add MIDI-track playback, piano roll, VST3 instruments, MIDI/event buses, plug-in editor embedding, plug-in state recall, multi-bus/sidechain hosting or automatic plug-in delay compensation. The optional VST3 adapter remains a mono/stereo Float32 audio-effect host that requires the locally installed Steinberg SDK. The current DAW device layer is a soft-real-time Qt Multimedia path, not a hard-real-time guarantee.
