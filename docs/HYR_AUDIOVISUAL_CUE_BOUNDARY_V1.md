# HYR audio-to-visual cue boundary v1

VentuSample is the sole owner of audio generation, DSP, sample playback, real-time audio buffers, device output and beat analysis. HopeYouRise may consume a small, bounded presentation cue emitted by VentuSample after audio/game-event analysis; it must not read audio buffers or become an audio runtime.

The cue carries a stable event ID, source revision, simulation tick, normalized bass/mid/high envelopes and an allow-listed visual target. The renderer may map these values to bloom, particle emission, chromatic aberration or menu pulse within visual quality and accessibility budgets.

Cues are ephemeral presentation metadata: they cannot mutate combat state, advance the fixed simulation clock, alter deterministic replay data or authorize gameplay events. A missing/expired cue is treated as no modulation. Values outside [0,1] are rejected by the schema.

The schema defines the handoff only; it does not claim the audio analysis or a live cross-process adapter has been implemented.
