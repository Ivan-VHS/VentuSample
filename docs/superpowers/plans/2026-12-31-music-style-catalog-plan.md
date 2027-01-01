# Music Style Catalog — Implementation Plan

## Global constraints

- Work only on `feat/complete-music-style-catalog`; never write to `main`.
- Preserve native audio output, public `Style` enum, preset v1 and Reaper ownership boundaries.
- Do not claim universal completeness: this is a versioned, sourced 757-style Discogs snapshot plus Ventu's 14 existing native profiles.
- Keep the catalogue offline and deterministic.

## Tasks

### Task 1 — Build the three-level catalogue

Create `catalog/music-style-catalog.v1.json` and `schemas/music-style-catalog.v1.schema.json`.

Expected:
- 757 exact labels from the pinned CC0 source snapshot are retained.
- The 14 native Ventu profiles are cross-linked.
- Every row belongs to one family and one genre.
- Support status distinguishes `native_pattern` from `catalog_only`.

### Task 2 — Add executable integrity checks

Create `tools/validate_music_style_catalog.py` and `tests/test_music_style_catalog.py`; register the validator in CTest's existing Python test section.

Expected:
- JSON shape, IDs, aliases, foreign keys, coverage and native profile mapping are checked.
- Invalid duplicates, missing parents, false renderer claims and missing native profiles fail.

### Task 3 — Document use and limitations

Create `docs/MUSIC_STYLE_CATALOG.md`, link the catalogue from the README's documentation section and align `docs/GENRE_CONTRACTS.md` with the current Reaper ownership boundary.

Expected:
- Documentation shows the Family → Genre → Style model.
- It states that cataloguing is not renderer support and identifies provenance and update boundaries.

## Final review checklist

- Inspect every changed file and the complete diff.
- Run the validator and targeted unit tests if an executable repository checkout is available.
- Run CMake/CTest if the environment permits; otherwise report exactly which checks could not run.
- Confirm no existing audio generator, preset or renderer contract was changed.
