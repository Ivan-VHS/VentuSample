# ADR-0005: Local playback deck and preview boundary

- **Status:** Accepted
- **Date:** 2026-12-21
- **Scope:** Qt desktop local audio playback, generated-sample audition and playback UX

## Context

VentuSample's portable C++20/C11 engine is the authority for deterministic offline generation, DSP, analysis and print. The Qt desktop previously opened generated WAV files through the host's default file association; it did not provide an in-app transport or audition queue.

A production workflow benefits from listening to generated samples without leaving the application. This is not the same as implementing a real-time DAW or routing the offline DSP engine through an audio callback.

## Decision

Add a desktop-only **Playback Deck** backed by Qt 6 Multimedia:

- QMediaPlayer owns local file playback and transport state.
- QAudioOutput owns the system audio sink, output selection, mute and volume.
- The queue is local and bounded to 512 tracks. Paths are canonicalized and duplicate entries are not added.
- The player supports play, pause, stop, previous, next, seek, playback speed, shuffle, repeat-off/all/one, folder import, drag-and-drop, and bounded local M3U playlists.
- A WAV waveform preview is computed off the UI thread with the existing bounded ventu_audio_load_wav and ventu_audio_build_waveform APIs. The preview is an envelope only; it does not mutate source samples.
- Double-clicking a generated WAV in the results list queues and auditions it in the Playback Deck.
- Playback is optional at configure time: if Qt Multimedia is not available, the portable core and the rest of the desktop remain buildable, and the player target is not compiled.

## Boundaries

1. The player is a local preview and listening surface, not a DAW transport, multitrack arrangement engine, live recording system, VST/AU host or external plugin loader.
2. It does not capture microphone or line input, scan devices in the background beyond Qt's audio-output enumeration, or start any network transfer. Remote playlist URLs are rejected; only local files are accepted.
3. It does not move audio samples through the offline renderer or change generation parameters, seeds, render ordering, DSP output, manifests or session receipts.
4. Qt types remain outside the portable engine and DSP libraries. Qt Multimedia is linked only to the desktop application and its UI tests.
5. Supported playback codecs depend on the installed Qt Multimedia platform backend. The UI must surface backend errors instead of promising that every extension plays on every machine.
6. Waveform preview is currently limited to WAV files accepted by the existing bounded PCM16 decoder. Other playback formats remain playable where the platform backend supports them, but do not receive an invented waveform.
7. Device choice selects an existing system audio output through Qt Multimedia. No driver is installed, modified or accessed directly by VentuSample.

## Verification

- C11 waveform tests cover mono/stereo extrema, invalid column requests, non-finite input and alias rejection.
- Qt widget tests cover queue bounds and deduplication, extension filtering, local M3U round-trip, remote URL rejection and queue removal.
- Qt-enabled Linux and Windows CI build and run the player target when Qt Multimedia is installed.
- Playback on a physical sound device remains a manual platform smoke test; CI does not claim acoustic verification.
