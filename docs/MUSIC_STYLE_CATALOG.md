# VentuSample Music Style Catalog v1

**Status:** Implemented catalogue and integrity gate  
**Data file:** `catalog/music-style-catalog.v1.json`  
**Schema:** `schemas/music-style-catalog.v1.schema.json`  
**Validator:** `python tools/validate_music_style_catalog.py`

## Three-part table

The catalogue has one stable, versioned hierarchy:

| Family | Genre | Style |
|---|---|---|
| Hip-Hop & Rap | Trap, Drill & Related Rap | Atlanta Trap |
| Hip-Hop & Rap | Hip-Hop & Rap | Boom Bap |
| Electronic & Dance | House, Garage & Club | Amapiano |
| Jazz | Traditional Jazz, Ragtime & Swing | Bebop |
| Classical & Art Music | Early & Historical Classical | Baroque |
| Folk, World & Country | Country, Americana & Roots | Bluegrass |
| Latin & Caribbean | Brazilian Music | Bossa Nova |
| Rock & Metal | Heavy Metal & Extreme Metal | Black Metal |

The table is navigable from the broad family to a grouped genre and then to the exact style label. Hybrid styles may additionally reference related families without duplicating their primary row.

## Coverage in this snapshot

- **2,493 distinct rows in the combined browser** after normalized-name deduplication across both sources.
- **768 canonical Discogs/Ventu style rows**, including all **757 exact Discogs-derived labels**. The case-only duplicate is retained as an alias with its original source row index.
- **2,233 MusicBrainz genre records** with source UUID, exact display name and disambiguation preserved. Their current rule-assisted classification is 1,503 high-confidence, 21 medium-confidence and 709 low-confidence entries; the latter remain visible in the Unclassified group for review.
- **16 families** and **67 genre groupings**. The single browser table merges both vocabularies into Family → Genre → Style.
- **14 native VentuSample renderer profiles** mapped one-to-one to the existing `Style` enum values; the other rows are clearly catalog-only.
- Adjacent terms remain present and marked `musical_descriptor` or `non_musical_adjacent`, so the style-only view can hide them without losing provenance.

### Provenance

The 757-label snapshot comes from [discogs-dataset-genres-styles](https://github.com/hastefuI/discogs-dataset-genres-styles), which extracts the unique style vocabulary from the official Discogs Data Dump. Its README records the input dump as `discogs_20260801_releases.xml.gz`, extracted on August 30, 2026; the extracted dataset is released under CC0 1.0. The snapshot is pinned in the catalogue metadata and is usable offline.

The second source is the live [MusicBrainz Genre API](https://musicbrainz.org/ws/2/genre/all?fmt=json), fetched on December 31, 2026. The endpoint reported **2,233 genre records** across 23 pages. The complete set is pinned offline in the same catalogue with all 2,233 stable IDs, exact names, optional disambiguations and a local Family/Genre assignment. MusicBrainz describes genres as a community-expanded, subjective vocabulary; this broader list is treated as a complementary source rather than a universal or final authority. Its public database is distributed under CC0 1.0.

Discogs' own database guide describes its model as hierarchical genres and styles, with styles functioning as sub-genres. The local catalogue adds a practical family layer and explicit cross-family links for navigation. See [Discogs Database Guidelines: Genres / Styles](https://support.discogs.com/hc/en-us/articles/360005055213-Database-Guidelines-9-Genres-Styles).

The catalogue preserves the exact upstream source labels and source IDs. Classification is rule-assisted, carries a per-entry confidence level and can be corrected without changing the source spelling. Of the 2,233 MusicBrainz records, 709 currently remain low-confidence and are visibly retained in the Cross-Genre / Unclassified grouping instead of being silently dropped. This is a deliberate review queue, not a claim that those traditions are genuinely cross-genre.

## Catalogue membership is not renderer support

The renderer still has the existing 14 native style profiles. This release does **not** expand the C++ `Style` enum or add hundreds of unimplemented DSP patterns.

Each row declares `generation_support`:

- `native_pattern`: linked to one of the existing native renderer profile IDs.
- `catalog_only`: available as a canonical music-style term and descriptive generation input, but not backed by a dedicated native rhythmic profile.

This distinction is deliberate. A name in a list must never be mistaken for a separate synthesis algorithm, trained model or proven genre-specific arrangement.

## Reaper integration boundary

VentuSample owns this local style vocabulary projection because it is used by Ventu's authoring and audio-production UX. Reaper remains the owner of GENREFLOW and the shared genre-descriptor semantics. The catalogue does not copy the Reaper parser or create a second genre runtime; any semantic profile exchange must keep using the pinned Reaper-compatible profile contract.

## Validation

Run:

```sh
python tools/validate_music_style_catalog.py
python -m unittest discover -s tests -p test_music_style_catalog.py -v
```

CTest registers the catalogue validator and unit tests when Python is available:

```sh
ctest --test-dir build -R music-style-catalog --output-on-failure
```

The checks verify all 757 Discogs source rows and all 2,233 MusicBrainz IDs, ID and label uniqueness, all three hierarchy links, related-family references, the one-to-one mapping of the 14 native renderer profiles and the prohibition on catalog-only rows claiming native rendering.

## Extension policy

Treat this as an open, versioned vocabulary rather than a claim that a closed list of every musical tradition can exist. New local, regional, historical, hybrid and emerging styles can be appended with stable source IDs, provenance and a primary family/genre placement. Do not delete unfamiliar terms merely because they do not have a native renderer profile. When either source changes, pin the new snapshot and update coverage metadata, classification review and tests in the same change.
