# Reaper-native migration contract

**Status:** planning contract; Python cutover is not complete.  
**Target:** C11 DSP and C++20 production engine remain authoritative; Reaper may own portable declarative production/workflow policy. Native desktop and build tooling replace Python-only helpers.

## What must move

Inventory and migrate Python build scripts, release preparation, validation utilities, test runners, preset/catalog generators and any launcher that requires Python. Do not rewrite the established C11 DSP or C++20 engine as a migration exercise. Do not introduce Reaper or any managed runtime into real-time audio callbacks, DSP hot loops or low-latency render paths.

## Target architecture

- C11/C++20 own DSP, sample processing, musical timing, deterministic rendering and export.
- Reaper owns only shared declarative contracts, asset manifests and offline orchestration where that removes duplicated Python logic.
- Qt/C++ owns the desktop host; CMake and native command-line tools own build, test, packaging and verification.
- Preset/session/report schemas remain versioned and byte-stable across migration.
- Reproducible seeds, render determinism, sample-format behavior, latency and audio callback constraints are preserved.

## Required migration gates

1. Inventory all Python sources, scripts, generated artifacts, package metadata, PyInstaller usage, workflow setup actions and release commands.
2. Freeze golden audio/metadata fixtures covering seeded generation, sample import/chopping/resampling, effects, routing, analysis and exports.
3. Port helper behavior to C++20/C11 or Reaper contracts with exact fixtures; keep DSP on native paths.
4. Compare PCM output hashes where deterministic, plus metadata, peak/RMS/loudness, exit codes and error envelopes.
5. Build and package desktop releases with Python absent; assert no Python DLL, standard library, site-packages or PyInstaller loader is included.
6. Delete old scripts only after native CI and release artifacts pass.

## Definition of done

A clean native toolchain builds, tests, renders fixtures and packages the desktop workstation without Python. Real-time audio behavior remains native and deterministic.
