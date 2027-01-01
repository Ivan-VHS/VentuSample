# VentuSample Music Style Catalog v1

**Status:** versioned catalogue and three-level workstation browser.

## Three-column model
1. **Musical direction** — broad navigation domain.
2. **Genre family** — primary source parent or clearly editorial browse family.
3. **Genre / style / substyle** — stable catalogue record.

Styles can have multiple parents or be fusions. The table shows one primary family for browsing; JSON preserves broader, narrower, fusion and influence relations. Top-level directions are editorial navigation, not exclusive genre identities.

## Snapshot and coverage
- All **2,186** musical genre records from the MusicBrainz/Soundlore snapshot.
- Stable source identifiers and available hierarchy, fusion and influence relations.
- Additional Discogs style labels not already represented in MusicBrainz; non-musical formats and instrument/production facets excluded.
- Existing **14** native VentuSample renderer profiles.
- Existing **24** UTKA mix/mastering presets.
- Clearly labelled VentuSample-specific hybrid style concepts.

An entry without a renderer profile ID is searchable metadata only; it does not mean the current renderer can synthesize it faithfully. Renderer profiles are grounded in src/generator.cpp and src/genre_contract.cpp. Native rendering remains limited to the existing 14 DSP patterns until new styles have tested deterministic implementations.

## Data provenance
- MusicBrainz core genre names and relations imported through Soundlore. Its data licence identifies MusicBrainz/Wikidata core data as **CC0 1.0**. Artist-vote extracts and restricted data are not imported.
- Discogs labels are supplementary names from the MIT-licensed extraction project. Extra names use lexical_inference and provisional confidence, not source hierarchy claims.
- VentuSample renderer IDs and curated hybrid names are labelled separately.
- MusicBrainz snapshot source commit: **2026-10-11**. Discogs extraction date in upstream README: **2026-02-03**.

Sources:
- https://musicbrainz.org/
- https://github.com/aydearcas/Soundlore/blob/main/viewer/genres.json
- https://github.com/aydearcas/Soundlore/blob/main/DATA-LICENSE.md
- https://github.com/hastefuI/discogs-dataset-genres-styles
- https://github.com/Ivan-VHS/Reaper/blob/main/docs/MUSIC_GENRE_LANGUAGE_V1.md

## Reaper boundary
VentuSample owns the taxonomy, DSP and workstation records. Reaper remains the reusable semantic-profile and orchestration contract: render requests may carry a catalogue ID and supported renderer-profile ID, but Reaper does not duplicate this taxonomy or claim metadata-only styles are renderable. Existing Reaper genre parsing, blending and distance operations are semantic operations, not an audio renderer.

## Extension rules
- IDs are stable; names can be translated or aliased without changing IDs.
- Never recycle a removed ID; deprecate it and retain a replacement link in a later schema version.
- Add styles only with source provenance or explicit VentuSample editorial classification.
- Preserve multiple source relations even though the browser has one primary family.
- New renderer support needs a DSP implementation, genre contract, deterministic fixtures and render regression test.
- Regenerate JSON and CSV from one source pipeline; do not edit the export independently.

There is no finite authoritative set called “all musical styles”. New names, regional traditions, local variants and microgenres continue to emerge; this release is a broad attributed snapshot with a controlled extension path.
