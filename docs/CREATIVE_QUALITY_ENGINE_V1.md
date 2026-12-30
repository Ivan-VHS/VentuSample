# Creative Quality Engine v1

**Owner:** VentuSample audio domain; Reaper orchestration and policy.  
**Status:** first implementation slice.  
**Execution:** deterministic offline render planning and native Ventu DSP.

## What this adds

- A Reaper-side, bounded generation brief for East Coast, Harlem/Dipset, G-Unit, Boom Bap and Trap.
- Repeatable style recommendations for tempo, swing, density, grit, saturation, stereo, warmth, transient punch, width and de-harshing. Generation settings are mapped through bounded, deterministic profile defaults; output quality is admitted only by the final automatic conformance gate.
- A quality-profile contract for 48/96 kHz, PCM24 or Float32, aligned processing blocks, 2x/4x/8x peak estimation and an explicit true-peak ceiling.
- An AI-adapter admission contract. The deterministic guidance path works without a model. A local model adapter is only admitted when a real local runtime and model asset are installed and their hashes/capabilities are machine-verified, while network upload and audio-callback execution remain disabled. No local model runtime is currently bundled, so model admission remains closed. This policy is not itself a bundled model or an inference implementation.
- Machine-verification/locality/callback-safety checks for VST3 effect records using the existing Reaper audio-shell contract.
- An ordered offline production plan: freeze inputs, derive seeds, map genre intent, compile the VAS rack, generate arrangement/stems, process the rack, optionally run Stochastic Router and Living Audio Enhancer, apply linked true-peak mastering, measure loudness/crest/phase, automatically remediate safe findings, remeasure and export only a passing receipt.

## Reference rack

The new heavyweight East Coast VAS example uses catalogued IDs from the current Quantum Audio, Audio Suite and Live Humanizer engines. It is a starting rack, not a mastering preset that should be blindly applied to every source. Use the rack through Ventu's unified workstation, with the Stochastic Router, Living Audio Enhancer and linked true-peak mastering flags enabled as separate final stages.

Recommended final print: PCM24 with deterministic TPDF dither and a -1.0 dBTP ceiling. Keep Float32 as the intermediate format when another mastering or delivery stage follows. A 96 kHz intermediate is supported by the quality contract; source-rate conversion is still subject to the native importer/resampler's actual support and must not be assumed for every source.

## Boundaries that remain

- DSP, synthesis, stems and export remain executed by VentuSample's existing native audio engines; Reaper validates and orchestrates but does not process samples.
- The AI contract reserves a safe local-model adapter boundary. There is no new neural audio model or learned audio-to-audio generation backend in this slice.
- VST3 remains the existing optional Steinberg-SDK effect host. This slice adds policy validation, not instruments, vendor editor embedding, persistent plug-in state or automatic PDC.
- No VST2 implementation is claimed.
- No external audio upload, arbitrary DLL loading, or model/VST code execution is performed by the Reaper policy module.

## Verification

The Reaper contract test runs in both the tree-walk reference runtime and the bytecode VM. Existing CTest targets ventusample-audio-script-v1 and ventusample-audio-workstation-332 continue to verify the Ventu VAS compiler and the 332-module workstation catalogue.
