# VentuSample Creative Session v1

**Status:** native C++20 model, strict JSON restoration, bounded atomic file storage and Qt workstation save/restore are implemented. Linux/Windows CI coverage is added by `.github/workflows/native-validation.yml`; current verification state is pending its first run.

## Purpose

Creative Session records the intent behind an offline render: session identity, seed, preset identity/version, timing and format parameters, imported source digests/licence labels, and ordered user-visible operations. It complements pack manifests: the session records how a job was configured; the existing manifest records exported artifacts and measured output evidence.

## Contract

- Schema: `ventusample.creative-session.v1`.
- Deterministic canonical JSON with stable field and array order.
- At most 64 source references and 2048 ordered events.
- Source references contain asset ID, SHA-256 and a licence identifier; the session does not copy or retain audio bytes or source paths.
- Event sequence numbers are contiguous and assigned by the ledger.
- BPM 60..190, bars 1..16, variations 1..32, swing 50..68%, and sample rates 22050/44100/48000/88200/96000/176400/192000 Hz.
- Event identifiers are bounded ASCII tokens; values are bounded printable ASCII.
- Duplicate source IDs, malformed digests, invalid timing, control characters and capacity overflows are rejected.
- The module performs no file I/O, audio-device access, network activity or render execution.

**Reaper boundary:** Creative Session files are local VentuSample workspace persistence. The existing Reaper federation binding `RPR-FED-005` continues to own offline-render admission and orchestration; this change does not move file I/O into the DSP path or alter the Reaper render contract.

## API

`ventu::session::validate`, `registerSource`, `appendEvent`, `canonicalJson` and `fromCanonicalJson` are declared in `src/creative_session.hpp`. `saveToFile` and `loadFromFile` are declared in `src/creative_session_store.hpp` and use a 1 MiB input cap plus atomic replacement. The model parser and file store are linked into `ventusample_core`.

The canonical file contract is published as `schemas/ventusample.creative-session.v1.schema.json`. The parser rejects duplicate/unknown keys, unsupported versions, malformed types, oversized arrays, trailing bytes and invalid session invariants. Failed parsing leaves the destination object unchanged.

## Current boundary

The Qt File menu now exposes **Save Creative Session** and **Restore Creative Session**. It captures generator settings and timing as ordered `parameter.snapshot` events; filesystem paths and source audio bytes are deliberately not embedded, so external source media remains local and must be reselected or relinked as needed. Restore validates the complete document and generator parameters before applying them as one undoable workstation change. This is a saved project-state snapshot, not evidence that a render completed; exported WAV metrics and pack manifests remain authoritative for output evidence.

## Verification

`ventusample-creative-session` tests schema identity, deterministic serialization, JSON restoration, whitespace handling, duplicate-key/version/trailing-data rejection, validation atomicity, source digest/licence retention, timing limits, event sequencing, bounded file reads and atomic file replacement. `ventusample-qt-desktop-user-flow` launches the real Qt application offscreen and runs a save → modify → restore → compare scenario using the same persistence methods as the File menu.
