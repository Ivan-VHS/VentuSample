# VentuSample — Application Modularization v1

**Product boundary:** VentuSample Beat & Sample Pack Workstation  
**Portfolio task:** `2027-01-01-application-modularization`  
**Status:** canonical target map created; source migration is not yet claimed complete.

## User-facing product

Keep the complete VentuSample experience intact. The user reaches a cohesive product through its canonical entry points: Native engine build; Optional Qt 6 desktop workstation. Internal modules are implementation boundaries, not separately installed applications or fragmented user workflows.

## Canonical module ownership

| Module | Responsibility | Owns | Contract |
|---|---|---|---|
| `session-projects` | Own complete creative projects, session lifecycle and shared project settings. | project identity, session state, creative settings | project/session contract |
| `generation-engine` | Generate deterministic beat variations from profile, tempo, key, groove, sound character and explicit seed. | generation profile, seed, variation | generation API |
| `sample-catalog` | Own one-shot/source-material organization, names, metadata, provenance and pack manifests. | sample identity, pack manifest, catalog metadata | sample pack contract |
| `audio-processing` | Own audio DSP, chopping, sound design, analysis, mastering, routing and real-time buffer behavior. | DSP graph, audio buffers, processing state | audio engine API |
| `render-export` | Own audition/print decisions, WAV and supported MIDI export, manifests and reproducible render receipts. | render job, export profile, render receipt | render/export contract |
| `workstation-shell` | Present the complete beat/sample workflow and route UI commands to the shared project and engine services. | navigation, command palette, workspace presentation | desktop application API |

Implementation roots currently identified: `src/`, `config/`, `tests/`. The manifest `config/application-modules.v1.json` is the machine-readable module ownership map.

## Canonical data and compatibility

- APIs, ABI, schemas and stable identifiers stay canonical under their current owners.
- Domain data, project/workspace state, preferences and project history stay in the canonical stores described in the manifest: Versioned generator, DSP, project, render and pack-manifest APIs remain canonical within VentuSample. Project sessions, musical profiles, BPM/key/groove settings, source audio, generated variations and pack manifests remain in their domain stores. Creative preferences, device/routing selections and export defaults are centralized in project/workstation settings. Project revisions, variation audition history, selected takes and render receipts remain recoverable. Seeds, engine/DSP version, source hashes, profile, BPM, key, groove and export settings remain attached to generated artifacts.
- Old entry points are not renamed or deleted during the initial inventory. Exact legacy aliases will be added only after locating real callers and entry paths; none are guessed in this first map.
- Once identified, each old entry point becomes a thin facade to its canonical module. It must not own duplicate state or repeat implementation logic.

## Migration order

1. Inventory actual files, callers, settings stores, serialized formats, generated outputs and entry points.
2. Consolidate one responsibility at a time behind the module's canonical API.
3. Add compatibility facades and migrate internal callers in controlled batches.
4. Verify parity for normal, boundary, failure, persistence, restart and recovery behavior.
5. Remove superseded code and aliases only after every cleanup gate is evidenced.

## Cleanup is deliberately gated

Do not delete legacy implementation, user data, project files, settings or history in this phase. Old implementation code is removed only after no live callers remain, supported consumers have migrated, parity tests pass, rollback is proven, and build/CI/package/docs no longer reference it. Preserve Git provenance and record every retirement with successor module and verification evidence.

The portfolio-wide rules are maintained in [Reaper's modularization standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/APPLICATION_MODULARIZATION_PORTFOLIO_STANDARD_V1.md). The canonical manifest shape is defined by [application-modules.v1.schema.json](https://github.com/Ivan-VHS/Reaper/blob/main/schemas/application-modules.v1.schema.json).

## Existing local task-path compatibility

This repository's current local portfolio workflow still consumes `config/.portfolio/task.json`. It is retained as a temporary compatibility mirror of the canonical root `.portfolio/task.json`; its pre-migration content is archived under `config/.portfolio/history/`. Remove this path only after the workflow and all callers migrate and CI verifies the root path exclusively.
