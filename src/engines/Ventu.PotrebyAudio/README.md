# Ventu.PotrebyAudio — deterministic game-audio renderer

Ventu.PotrebyAudio is the offline event-to-audio renderer owned by VentuSample. It keeps the existing Potreby combat-event format and also accepts the versioned HopeYouRise cue journal. Both formats produce deterministic PCM16 mono WAV plus a machine-readable `.audio.json` manifest.

This is an offline render tool. It does not open an audio device, create a real-time callback, or claim platform playback qualification.

## Ownership boundary

- **HopeYouRise / Reaper** owns gameplay decisions and emits confirmed, ordered audio cue intents. Audio never changes simulation or combat state.
- **VentuSample** owns cue-to-sound mapping, procedural generation, PCM rendering, export, and audio quality validation.
- **The platform host** owns device enumeration, stream lifecycle, callback scheduling, conversion to the negotiated device format, and physical output qualification.

The event journal contains semantic cues, not PCM buffers or device commands. No duplicate mixer or DSP runtime is embedded in HopeYouRise.

## HopeYouRise event schema

Schema ID: `hope-you-rise.audio-events/v1`

Each request has:
- `seed`: deterministic 32-bit render seed;
- `sampleRate`: output rate from 8,000 through 192,000 Hz;
- `sourceTickRateHz`: source simulation tick rate from 30 through 240 Hz;
- `tailMilliseconds`: output tail from 20 through 2,000 ms;
- `events`: at most 10,000 events, each with a strictly increasing `sequence`, non-decreasing `tick`, cue `kind`, `player` slot, `intensityPermille`, and bounded ASCII `cueId`.

Supported cue kinds: `MatchStarted`, `RoundStarted`, `AttackStarted`, `HitConfirmed`, `AttackBlocked`, `CounterConfirmed`, `Dodge`, `Backstep`, `Slide`, `Jump`, `SpecialStarted`, `Knockout`, and `MatchFinished`.

Sample placement is calculated as:

```text
sampleOffset = round(tick * sampleRate / sourceTickRateHz)
```

The original event order is preserved; duplicate or decreasing sequence numbers, tick regressions, unknown cue kinds, invalid IDs, unsupported rates, and events outside the 120-second source window fail closed.

## Potreby compatibility

The legacy Potreby request remains supported. It uses the existing 60 Hz `Frame` timeline and the original combat event types. The output writer and bounded renderer are shared, so the two formats do not fork the audio implementation.

## Run

From the VentuSample repository root:

```sh
dotnet run --project engines/Ventu.PotrebyAudio -- --self-test

dotnet run --project engines/Ventu.PotrebyAudio -- \
  --request engines/Ventu.PotrebyAudio/examples/potreby-combat-events.json \
  --output build/potreby-round.wav

dotnet run --project engines/Ventu.PotrebyAudio -- \
  --request engines/Ventu.PotrebyAudio/examples/hope-you-rise-events.json \
  --output build/hope-you-rise-match.wav
```

Each render writes a PCM16 mono WAV file and a sibling `.audio.json` manifest containing the sample rate, source tick rate, event count, timing policy, and cue tags.

## Guardrails and release boundary

- Source timeline: at most 120 seconds.
- Output duration: at most 123 seconds, including the longest cue and configured tail.
- Event count: at most 10,000.
- Cue identifiers: 1–64 ASCII characters from `A-Z`, `a-z`, `0-9`, `.`, `_`, and `-`.
- No network access, audio-device access, or callback execution is part of this CLI.

The renderer is suitable for deterministic previews, test fixtures, and offline content generation. A real-time game playback adapter, physical device provider, loopback test, underrun/xrun telemetry, latency measurement, and long-duration device soak remain separate qualification gates.
