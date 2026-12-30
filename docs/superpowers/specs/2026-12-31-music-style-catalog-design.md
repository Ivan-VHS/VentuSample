# Music Style Catalog — Design

**Status:** Accepted implementation direction  
**Primary workstream:** Domain & Integration Engineering  
**Primary repository:** Ivan-VHS/VentuSample  
**Reaper participation:** Preserve the Reaper GENREFLOW / genre-descriptor boundary; do not duplicate its parser or semantic runtime.

## Intent

Give VentuSample one durable, machine-readable three-level style catalogue that can be browsed, validated and consumed by authoring tools:

1. **Family** — broad musical domain (for example Electronic, Hip-Hop, Classical).
2. **Genre** — a coherent grouping within a family (for example House, Trap, Bebop).
3. **Style** — the concrete genre, subgenre, regional form or named style.

The catalogue is a vocabulary and navigation layer. It must not imply that every vocabulary entry has its own renderer algorithm.

## Scope

- Import the complete 757-style snapshot from the CC0 Discogs-derived dataset published from the Discogs Data Dump (snapshot dump: `discogs_20260801_releases.xml.gz`, extracted 2026-08-30).
- Preserve every upstream style label exactly.
- Add the 14 existing VentuSample native generator profiles to the same style table, linked to their existing renderer identifiers.
- Assign every style to exactly one primary genre and every genre to exactly one family. Optional related-family links represent genuine cross-family entries without duplicating the row.
- Include stable IDs, aliases, provenance, classification confidence and explicit generation-support metadata.
- Validate relationships, uniqueness, expected snapshot coverage and native-profile parity in CI.

## Approaches considered

1. **Expand the `Style` enum to hundreds of values.** Rejected: the renderer has only 14 distinct rhythmic profile implementations. Adding enum values would silently route most names through a generic fallback and misrepresent support.
2. **Keep a flat string list.** Rejected: it cannot express the requested three-level table or prevent UI/preset lists from drifting apart.
3. **Versioned catalogue + explicit renderer capability mapping.** Selected: it separates music vocabulary from executable support, preserves current audio behavior and provides a stable extension point.

## Compatibility and ownership

- The existing C++20/C11 renderer, 14 `Style` enum values, preset v1 serialization and audio output stay unchanged.
- Catalog-only entries are metadata; they do not create DSP, instrument, rhythm or neural-model support.
- Existing native styles are linked to the current renderer IDs. No new renderer profile is claimed.
- Reaper remains the owner of GENREFLOW syntax and genre-descriptor semantics. VentuSample stores a local catalogue projection for its own music-production UX and keeps its genre-profile interchange compatible.
- No runtime network request is added. The checked-in snapshot is deterministic and usable offline.

## Data contract

The catalogue has four top-level collections: `families`, `genres`, `styles`, and `native_profiles`. Each style references one genre; each genre references one family. The browser-facing columns are exactly Family, Genre, Style.

A style carries:
- stable `id` and canonical `label`;
- `aliases` (possibly empty);
- `genre_id` and optional `related_family_ids`;
- `entry_kind` to distinguish musical styles from adjacent/non-musical descriptors in upstream vocabulary;
- `generation_support` (`native_pattern` or `catalog_only`);
- `native_renderer_style_id` only when a current native renderer profile exists;
- source provenance and classification confidence.

## Non-goals

- Claiming a mathematically closed list of every musical style ever created.
- Automatic genre recognition, cultural-origin inference or machine-learning classification.
- Adding 743+ new native DSP patterns or changing current renderer output.
- Duplicating Reaper's genre parser or GENREFLOW runtime.

## Verification

The validator and tests must prove:
- every imported upstream label is retained;
- IDs and normalized labels are unique;
- every style→genre→family relationship resolves;
- all 14 current native renderer profiles are represented exactly once;
- catalog-only rows never advertise a native renderer profile;
- the data contract and table column order remain versioned.
