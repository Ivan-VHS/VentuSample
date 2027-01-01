# Ventu DAW Project Format v1

## Purpose

The `.ventu` file is the portable, offline session format for the VentuSample multitrack DAW. It stores the edit graph and embeds its referenced audio so that reopening a project does not depend on the original import path.

## Persisted state

Format v1 stores the project name, sample rate, tempo, time signature and master gain; audio assets and interleaved PCM float samples; track identity, type, gain, pan, mute/solo/record-arm state and output routing; pre/post-fader sends; clip positions and lengths; all takes and the active take; comp regions; and ordered gain/pan automation points.

Shared source assets are written once and referenced by index from takes. A load validates the complete candidate project before replacing the caller's current project. Invalid, truncated, oversized, unsupported-version or checksum-mismatched files are rejected without partially mutating the active session.

## Integrity and bounds

The format uses an eight-byte magic, a versioned little-endian header, a declared payload length and an FNV-1a checksum for accidental-corruption detection. The checksum is not a cryptographic signature. Files are limited to 512 MiB; the loader enforces track, clip, take, asset, send, automation and audio-frame bounds and then applies the DAW domain validator.

Saving writes a temporary sibling file and atomically replaces the destination (`rename` on POSIX and `MoveFileExW` on Windows). A failed write or replacement leaves the previous destination untouched.

The Qt DAW controller reuses this same serializer for a 60-second recovery snapshot in the application's private data directory. Snapshot creation copies the project state on the UI thread, then performs serialization and atomic replacement on a worker thread. Recovery is offered only after the complete project file has passed validation and a temporary audio engine has prepared successfully. The recovery snapshot is removed after a successful manual save/open or an explicit user dismissal. It is retained across shutdown so an unsaved session is not silently discarded. Autosave is paused while recording so an incomplete take is not presented as a complete session.

## Processor-state boundary

V1 does not serialize in-process native audio processor state. The save operation refuses projects containing track or master inserts rather than silently dropping effect settings. A later format revision may add stable processor identifiers, versioned state payloads, migrations and trusted plug-in restoration.

## Tests

`ventusample-daw-project-store` covers a round-trip with shared audio assets, routing, alternate takes, comping, automation and master gain, plus checksum corruption, truncated payloads, invalid signatures, unsupported versions, trailing data, non-mutating failed loads and the unsupported-processor guard. `ventusample-daw-offline-render` covers finite insert tails, comp-region rendering, mastered bounce and empty-project rejection.

## Reaper operation policy

`reaper-ops/project_store.rpr` is the executable admission contract for save/open requests. It requires valid domain state, a valid integrity result for opens, support for inserted processor state and explicit user confirmation. It does not write files or process audio; VentuSample's native project store remains the file and audio owner. The pinned Reaper runtime executes the positive, negative and boundary fixture in `.github/workflows/reaper-project-store.yml`.
