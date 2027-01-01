# DAK Shell integration contract

**Repository:** `Ivan-VHS/VentuSample`
**Status:** scoped integration contract added on the DAK Shell cross-platform feature branch; runtime adapter acceptance remains tied to the evidence listed below.

## Contribution

**Role:** audio-production-workbench.

**Surface:** Mora application launch target and optional DAK sound-theme asset origin.

## Exposed capability scope

- Existing native audio/sample workstation launch metadata
- User-authored sound-theme pack export
- WAV/manifest provenance for any included DAK sound assets

**Platform scope:** Windows, Linux, macOS.

**Authority model:** local files, explicit export; no unsolicited audio capture.

## Verification commands

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Explicit non-goals

- All audio/DSP implementation remains in VentuSample
- No playback engine is added to Mora or DAK Shell
- No copyrighted sound assets are redistributed without rights

## Integration rule

DAK Shell consumes only a versioned public contract and a host adapter that has passed its own tests. This document does not claim that an unfinished adapter, platform port, runtime integration or release artifact already exists. Update this contract together with implementation and test evidence when the exposed scope changes.