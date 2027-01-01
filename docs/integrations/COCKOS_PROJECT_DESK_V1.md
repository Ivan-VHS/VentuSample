# Cockos Project Desk v1

**Owner:** VentuSample Workstation  
**Execution surface:** native Qt Widgets panel  
**Format:** read-only REAPER/Cockos RPP inspection  
**Status:** first native vertical slice; no project writer and no external audio engine

## Responsibility

Cockos Project Desk is an internal Workstation module, not a second DAW shell or a separate DSP product. It inspects a user-selected RPP project and reports track names, media-item count, marker count and media-source declarations. Playback, routing, DSP, generation and export stay in the canonical VentuSample session model.

## Safety and limits

- Reads only a user-selected project file; maximum size 32 MiB and maximum 500,000 lines.
- Does not rewrite the source project, resolve media paths, upload files or execute project actions.
- Opening the selected project in its system-associated Cockos/REAPER application requires a separate explicit click.
- Track, media-item, marker and source counts have fixed bounds.
- Invalid roots and oversized files fail closed with a visible status.
- No audio processing, DSP implementation or audio callback is added to DAK or another repository.

## Verification

The test source test_cockos_session_panel.cpp checks the read-only parser against a bounded fixture, verifies tracks/items/markers/sources, and rejects malformed roots and invalid output arguments.
