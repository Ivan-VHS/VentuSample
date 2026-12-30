# Ventu Production AI Assistant v1

## Purpose

The Production AI Assistant is a local, trainable helper for generator settings. It is not a replacement for the renderer, mix engineer, listening tests or producer decisions. It provides a repeatable way to translate signal evidence and accepted production choices into future parameter recommendations.

## Runtime and repository reuse

- The neural inference/training core is vendored from Ivan-VHS/Pytyliki/src/neuro_suite.c and its public header. The upstream MIT notice is retained in src/ai/PYTYLIKI_NEURO_LICENSE.txt.
- The native feature analyser is the existing ventusample_signal_analysis C11 library.
- The quality report is the existing analyzeSampleQuality gate (sample peak, true peak, RMS, crest, clipping, DC, mono fold-down and spectral evidence).
- Musical timing context comes from the existing analyzeMusicReference path (estimated BPM/swing when confidence is sufficient).
- Generated settings are validated by the canonical Ventu generator contract before they are applied.
- Existing Pytyliki DSP, Reaper bridge and SAM privacy/routing work remain separate contracts; no foreign runtime is loaded into the audio callback.

## Model contract

The bounded starter model is a dense 13 → 16 → 6 network:

- 13 normalized inputs: peak, RMS, crest, low/mid/high energy shares, stereo correlation and validity, DC offset, BPM, swing, density and a generator-derived impact proxy.
- 16 hidden ReLU neurons.
- 6 sigmoid outputs: density, grit, saturation, stereo, warmth and transient-punch percentages.

Initialization is deterministic from a seed. A new model is deliberately neutral; it is not presented as a pretrained audio model. It begins learning only through learnFromAcceptedResult(audio, before, accepted, ...), which must be called after the producer accepts a result. The before settings describe the context used for the recommendation; the accepted settings are the training target.

## Learning and privacy

- Training is a bounded single-example Jumpju update from Pytyliki's native C11 engine.
- The caller controls the learning rate; Ventu restricts it to 0.000001..0.20.
- The training call validates Pytyliki's Ghostery privacy contract with external transfer, telemetry, raw-input persistence, remote updates and dynamic code all disabled.
- Audio and extracted feature vectors are not written to the checkpoint.
- Model analysis and training are worker-thread operations. They must never be called from an audio device or VST callback.
- There is no network access, remote provider fallback, paid inference or automatic collection of unapproved preferences.

## Checkpoints

The explicit local checkpoint contains a versioned header, seed, generation counter, weights and biases only. Loading validates the file type, size, topology, finite numeric values and trailing data before replacing the active model. Saving uses a temporary sibling file and a rename. Choose a regular local file path in an application-owned model directory.

## Current boundaries

This is a trainable production-settings assistant, not an audio foundation model. Its early recommendations are neutral until enough approved examples have been supplied. It does not claim to judge artistic quality or replace listening. It does not yet add MIDI instrument tracks to the live DAW, VST3 instrument hosting, plug-in editor embedding, persistent VST3 state, automatic plug-in delay compensation, or a complete desktop project workflow. Those remain separate DAW/VST workstreams.
