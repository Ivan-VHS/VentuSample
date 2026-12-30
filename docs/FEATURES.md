# Feature matrix

| Feature | Contract |
|---|---|
| Playback Deck | Qt Multimedia local file playback; queue ≤512; seek, volume, device selection, speed, shuffle/repeat; local M3U only |
| Waveform preview | Non-mutating min/max envelope for WAV accepted by the bounded PCM16 reader; ≤1,800 columns in the desktop view |
| Generator | loops, melody, drums, bass, 8-hit kits |
| Profiles | 14 procedural styles incl. Billionaire Golden Era |
| Golden Era | fixed four-slice order 0–2–1–3, kick/snare voicing, restrained hats |
| Source | PCM16 WAV, mono/stereo, 8–192 kHz, ≤128 MiB, ≤20M frames |
| Playback | Qt Multimedia local file playback; codec support follows platform backend; local M3U only; queue ≤512 tracks |
| Waveform preview | Min/max envelope for WAV accepted by existing bounded PCM16 reader; ≤1,800 display columns in the desktop view |
| Chop | 4 slices, semitone resampling ±12; speed changes with pitch |
| Variation | fixed/derived seeds, phrase turns every 4 bars |
| Timing | shared drum/melody swing, snare offset, micro-humanization |
| Processing | filters, saturation, linked stereo bus compression |
| Export | PCM16 WAV + manifest v2; v1 compatibility retained |
| Analysis | Peak, RMS, crest and gated integrated LUFS (BS.1770-5) per file; mastering report includes interpolated true peak and limiter reduction. Offline analysis remains in-memory; local playback is a separate Qt Multimedia surface. |
| Key labels | key/mode on pitched material; no fabricated drum key |
| Reaper | v1 manifest metrics/comparison; JSON only, no waveform audit |
| Ventu Audio Script v1 | bounded .vas source compiler; plugin catalogue resolution; offline transactional DSP plans; no general-purpose execution or real-time callback |
| QMR-20 | 20 quality × cohesion × rhythm controls and regression gates |

Integrated LUFS is reported for outputs at least 400 ms long. The opt-in offline mastering pass does not apply a programme-loudness target or claim EBU R128 programme compliance. See [Offline mastering](MASTERING.md).

The CRATE workflow remains the deterministic sample-generation room inside Ventu. The DAW tab adds multitrack arrangement, device playback/recording, mixing and master print.

## Stochastic Router

- 8 weighted DSP effects, each independently selectable in the pool.
- Serial, parallel and hybrid graphs; file, bar and generator-onset triggers.
- Deterministic routing by seed and variation; manifest v2 route summaries.
- Wet ≤65%, feedback ≤72%, 5–20 ms fades, bounded RMS compensation and −0.3 dBFS sample-peak protection.
- Integrated into offline WAV export and exposed as the 19th built-in plugin.

## Playback Deck

- Qt desktop playback of user-selected local audio files through Qt Multimedia.
- Queue capped at 512 tracks; duplicate canonical paths are not added.
- Play/pause/stop, previous/next, seek, speed, volume, mute, output selection, shuffle and repeat off/all/one.
- Local folder import, drag-and-drop, and bounded M3U playlists (1 MiB maximum, remote URLs rejected).
- Generated WAV files can be auditioned directly from the results list.
- Waveform preview uses a non-mutating min/max envelope generated from the existing bounded PCM16 WAV reader; other formats may play through the platform backend without a waveform.
- This is a local listening and audition surface, not a live recorder, real-time DSP callback, multitrack DAW, VST/AU host or hardware driver.

## Quantum Audio Engine

- 133 named audio DSP modules across five scientific/conceptual families.
- 21 reusable C++ DSP kernels with individual module IDs and parameter defaults.
- Ordered offline WAV processing chain with per-module Amount, Tone, Rate and Wet/Dry controls.
- Local chain and module-control persistence, signal scope and PCM16 WAV export.
- Independent native test target exercises every catalogue entry and invalid-input guards.
