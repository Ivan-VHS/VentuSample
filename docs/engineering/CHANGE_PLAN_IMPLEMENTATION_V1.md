# Repository change-plan implementation — wave 1

**Date:** 2026-12-28  
**Branch:** `maintenance/plan-wave-1-20261228`  
**Scope:** Deterministic offline audio/DSP and export integrity.

## Ownership boundaries

VentuSample is the sole audio-production and DSP owner in this project family. DIND may describe creative audio requirements and consume delivered media, but must not grow a second DSP or rendering engine. Reaper supplies language/runtime integration only.

## Wave 1 acceptance

- [ ] Validate buffer length, channel count, sample rate and format before DSP entry.
- [ ] Reject non-finite samples and invalid numeric parameters at public boundaries.
- [ ] Bound allocations and render duration; make cancellation release worker-owned resources.
- [ ] Verify deterministic generation using fixed input/seed/algorithm-version fixtures.
- [ ] Test session serialization, atomic save and recovery without overwriting a valid project on parse failure.
- [ ] Re-open exported PCM with an independent reader and compare headers, sample counts and manifest metadata.
- [ ] Keep portable core independent of optional Qt, VST3 SDK and .NET companion tools.

## Existing portable verification

```sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
```

The workstation and optional plugin-host profiles require their own dependency-present CI jobs. A portable-core pass does not certify the desktop or VST3 host.
