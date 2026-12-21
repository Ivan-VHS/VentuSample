# NEXT-10: VentuSample Playback Deck v1

**Repository:** Ivan-VHS/VentuSample  
**Branch:** feat/ventusample-audio-player-v1  
**Primary workstream:** Domain & Integration Engineering  
**Status:** implementation branch prepared; GitHub CI verification pending

## Known / Inferred / Unknown

- **Known:** VentuSample owns audio UX and processing. The portable C++20/C11 offline engine is Qt-free; the optional Qt 6 desktop is the presentation client.
- **Known:** the existing C11 WAV reader accepts bounded PCM16 mono/stereo WAV and protects file, frame and sample-rate limits.
- **Known:** Qt Multimedia provides QMediaPlayer, QAudioOutput, media metadata and output-device enumeration. The build has Windows and Linux Qt desktop jobs.
- **Inferred:** a local Playback Deck with an independent player object is the smallest appropriate in-app audition facility; it should not share the offline renderer's worker or session state.
- **Unknown:** actual codec availability and sound-device behavior depend on each machine's Qt Multimedia backend. CI can compile and test widget/queue behavior but cannot prove acoustic output or every codec.

## Rolling stages

| # | Outcome / acceptance gate | Dependency and risk | Confidence | Status |
|---|---|---|---|---|
| 1 | Inspect audio ownership, desktop UI, WAV contracts, Qt build and product boundaries | Read AGENTS, ADRs, CMake, UI sources, WAV decoder and CI before changing anything | High | Verified |
| 2 | Define local-only playback boundary and keep offline renderer authoritative | Explicitly exclude recording, DAW timeline, VST/AU, remote streaming and hardware-driver work | High | Verified |
| 3 | Add bounded min/max waveform-envelope API to existing C11 WAV layer | Reuse the validated PCM16 decoder; do not introduce a second WAV parser or mutate source samples | High | Implemented; compile pending |
| 4 | Add local Playback Deck transport and Qt Multimedia output integration | Codec support and output device behavior remain host-backend dependent | High | Implemented; Qt build pending |
| 5 | Add queue, dedupe, folder/drop import, local M3U, seek, volume, device, speed, shuffle and repeat | Queue capped at 512; playlist capped at 1 MiB; remote playlist URLs denied | High | Implemented; Qt tests pending |
| 6 | Add asynchronous PCM16 WAV waveform preview | Worker cancellation/stale-result guard and 1,800-column preview limit | High | Implemented; Qt tests pending |
| 7 | Integrate generated-WAV audition and theme with MainWindow | Keep optional feature compile-time gated when Qt Multimedia is unavailable | High | Implemented; desktop build pending |
| 8 | Add C11/Qt regression tests and Linux/Windows Qt Multimedia build dependencies | Existing CI runners must install the multimedia development module and platform package | Medium | Implemented; CI pending |
| 9 | Update ADR, product/architecture docs and English/Russian/Ukrainian/Chinese README | Avoid implying a DAW or real-time DSP callback | High | Verified by source review |
| 10 | Run full CMake build/CTest on Linux and Windows, inspect PR checks and reconcile failures | Sound output and codec matrix need manual smoke testing on physical hosts | Medium | Pending |

## Evidence boundary

Implemented in the proposal branch:
- Local playback uses Qt Multimedia and the system output selection; no network or input capture path is added.
- The WAV envelope uses the existing bounded PCM16 reader and a separate non-mutating min/max API.
- The portable engine remains buildable without Qt Multimedia; only the desktop Playback Deck target is optional.

Not yet verified:
- No Qt build, CTest run or physical audio-device smoke test has been performed in this execution environment.
- GitHub Actions must be used for the actual Windows/Linux build evidence after PR creation.
- Codec availability is a platform dependency, not guaranteed by file-extension filtering.

## Rollback

Close the PR or revert the focused playback changes. The offline renderer and its public render/pack contracts remain unchanged.
