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

- **768 canonical style rows**.
- **757 exact source labels retained** from the imported Discogs-derived vocabulary. A case-only duplicate is retained as an alias with its original source row index, rather than shown twice.
- **16 families** and **67 genre groupings**.
- **14 native VentuSample renderer profiles** mapped one-to-one to the existing `Style` enum values.
- Adjacent terms from the source vocabulary remain present and are marked `musical_descriptor` or `non_musical_adjacent` so a style-only view can filter them without losing provenance.

### Provenance

The 757-label snapshot comes from [discogs-dataset-genres-styles](https://github.com/hastefuI/discogs-dataset-genres-styles), which extracts the unique style vocabulary from the official Discogs Data Dump. Its README records the input dump as `discogs_20260801_releases.xml.gz`, extracted on August 30, 2026; the extracted dataset is released under CC0 1.0. The snapshot is pinned in the catalogue metadata and is usable offline.

Discogs' own database guide describes its model as hierarchical genres and styles, with styles functioning as sub-genres. The local catalogue adds a practical family layer and explicit cross-family links for navigation. See [Discogs Database Guidelines: Genres / Styles](https://support.discogs.com/hc/en-us/articles/360005055213-Database-Guidelines-9-Genres-Styles).

MusicBrainz describes its genre list as a community-expanded, subjective tag vocabulary and provides an API endpoint for retrieving its current genre list. That is useful as an additional future import source, not as proof that any one catalogue can represent every music tradition or local scene. See [MusicBrainz Genre API](https://musicbrainz.org/doc/MusicBrainz_API) and [MusicBrainz genre terminology](https://musicbrainz.org/doc/Genre).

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

The checks verify source-row coverage, ID and label uniqueness, all three hierarchy links, related-family references, the one-to-one mapping of the 14 native renderer profiles and the prohibition on catalog-only rows claiming native rendering.

## Extension policy

Treat this as an open, versioned vocabulary. New local, regional, historical, hybrid and emerging styles can be appended with stable IDs, source provenance and a primary family/genre placement. Do not delete unfamiliar terms merely because they do not have a native renderer profile. When a future source sync introduces a new label, preserve the previous snapshot and update the source metadata and coverage tests in the same change.
