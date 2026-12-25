# Audio Intelligence Assist v1

**Status:** Reaper policy contract and VAS preset introduced; native UI dispatch is not yet wired.  
**Execution:** deterministic, local, offline. Not a neural network.

## What is implemented

- Reaper validates the 19-field measured quality snapshot and the four user-intent biases.
- It creates a reproducible `LivingAudioOptions` profile: warmth, transient punch, stereo width, de-harsh and output ceiling, plus a separate mastering trim.
- It chooses a real offline preset: `examples/audio-scripts/heavyweight-punch.vas`.
- It proposes PCM24 export with seeded TPDF dither and a −1.0 dBTP estimated ceiling.
- It checks render identity and signal-safety constraints before a candidate can enter human A/B review.
- It requires an explicit user confirmation before a processing or export request is admitted. Candidate promotion additionally requires listening approval.

## Data handoff

See [the versioned design contract](superpowers/specs/2026-12-25-ventu-audio-intelligence-v1.md) for the exact index/type/range of every input and output field.

The source snapshot must be measured by VentuSample, not guessed by Reaper. Its fields are based on the existing analyzer surfaces:

- sample peak, RMS, DC and crest: existing audio diagnostics and mastering reports;
- estimated true peak and integrated loudness: existing loudness/mastering analysis;
- low/mid/high energy and stereo measures: existing music-reference and stereo-phase analysis;
- tempo and confidence: existing music-reference analyzer;
- render identity: sample rate, channels, frame count and deterministic seed.

A caller must map fresh measurements into the versioned snapshot. Missing measurements are rejected; Reaper does not fabricate zero values.

## Applying the profile

The assist profile maps directly to the existing VentuSample structures:

| Assist field | VentuSample target |
|---|---|
| warmth | `LivingAudioOptions.warmth` |
| punch | `LivingAudioOptions.transientPunch` |
| width | `LivingAudioOptions.stereoWidth` |
| de-harsh | `LivingAudioOptions.deHarsh` |
| output ceiling | `LivingAudioOptions.outputCeiling` (linear amplitude) |
| seed | `LivingAudioOptions.seed` |
| master trim | input trim for the existing mastering stage |
| export profile | existing PCM16/PCM24/Float32 writer policy |

The VAS preset uses existing Quantum module IDs plus the Audio Suite `tape-saturator-pro` and Live Humanizer `microswing` modules. It runs through the existing transactional offline `.vas` executor. The rack centers the low end, adds bounded transient weight and harmonic density, shapes tape colour, applies controlled microtiming, limits peaks conservatively and reports coherence. Use it on a render copy or bus, then compare against the unprocessed version.

The Reaper contract returns an admission decision; it does not yet call the native C++ API or update the desktop UI. The next integration step is a reviewed native adapter from the Reaper profile to `LivingAudioOptions`, `MasteringOptions` and the existing export service, with round-trip and UI tests. Do not treat the policy contract alone as that adapter.

## Safe operation

- Keep generation, analysis, enhancer, mastering and VAS execution on offline workers.
- Do not run any of these operations inside a device callback.
- Do not widen mono material.
- Keep the low end centered and re-check correlation before delivery.
- Never infer sound quality from loudness alone; no automatic loudness maximization is applied.
- The candidate gate only permits A/B audition. It cannot certify artistic quality or replace listening.
- External uploads and remote model inference are not supported.
- Third-party VST3 binaries remain trusted in-process code under the existing optional Steinberg SDK host. This change adds no sandbox.

## What this is not

It is not a trained AI model, neural source separation, text-to-music model, VST3 instrument host, VST editor/state system, automatic PDC, or a completed DAW. The name “intelligence assist” refers to deterministic evidence-based guidance. A local model backend can only be added under a separately reviewed local-only runtime contract with explicit resource, privacy, latency and quality evidence.
