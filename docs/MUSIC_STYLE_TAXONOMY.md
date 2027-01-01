# VentuSample Music Style Taxonomy

**Contract:** \`ventusample.music-style-taxonomy\` v1  
**Shape:** three columns — **Family / musical tradition → Genre → Style / subgenre**  
**Owner:** VentuSample. Audio rendering, style envelopes and generator profiles remain in this repository.

## What is in the catalogue

The checked-in snapshot imports the complete MusicBrainz genre-name index available at refresh time and adds any VentuSample-local renderer profiles that do not have an exact source row. Each source label is preserved in \`source_genre_name\`; the three display columns are a navigable classification, not a claim that every musical culture has one universally agreed hierarchy.

The catalogue intentionally includes genres that VentuSample cannot yet render. \`support_status\` makes that distinction explicit:

- \`implemented\`: a real built-in VentuSample generator profile exists and \`generator_profile_id\` points to it.
- \`catalog_only\`: the style is indexed for discovery and classification but has no dedicated generator profile yet.

Do not map a catalogue-only style to a nearby renderer silently. The existing 14 generator profiles and their rendering behavior remain unchanged.

## The three-column model

| Family / tradition | Genre | Style / subgenre |
|---|---|---|
| Hip-Hop & Rap | Trap | Atlanta Trap |
| Hip-Hop & Rap | Boom Bap | Boom Bap |
| Electronic & Dance | House | Acid House |
| Jazz | Jazz | Bebop |
| Classical & Art Music | Classical | Baroque |
| Latin & Caribbean | Cumbia | Cumbia Villera |

The importer uses transparent heuristic parent mapping. The original source spelling is retained, while \`classification_confidence\` records whether the family mapping was high-confidence, a fallback, or a locally curated row. Review and refine the hierarchy as cultural context requires; never discard an unmapped source label.

## Refreshing the open-world index

Run:

\`\`\`bash
python tools/sync_music_style_taxonomy.py
\`\`\`

Check whether the committed snapshot matches the live MusicBrainz index:

\`\`\`bash
python tools/sync_music_style_taxonomy.py --check
\`\`\`

The sync tool uses the public MusicBrainz Genre endpoint, supplies an identifying User-Agent, preserves source names and regenerates the three columns deterministically (except the recorded refresh date). Internet access is needed only for refresh/check; the desktop catalogue is bundled offline.

## Why "absolutely all" is an open-world requirement

There is no final, universally accepted list of every musical style: genre labels are community-defined, culturally situated and continually coined. This catalogue therefore means **all entries in the selected source snapshot plus VentuSample-local styles**, with a repeatable import path for additions—not a false claim that music has a closed taxonomy.

## Compatibility and ownership

- The native renderer enum in \`src/generator.hpp\` remains a fixed 14-profile contract.
- The new catalogue is metadata and discovery; it does not alter renderer enum ordering or numeric genre envelopes.
- VentuSample owns the data, importer and UI. Reaper remains a general-purpose integration/runtime participant and does not receive a parallel music-style engine.
- Existing \`reaper.music.genre-profile.v1\` numeric profile reports remain unchanged.

## Verification

Run focused checks:

\`\`\`bash
python -m unittest tests.test_music_style_taxonomy -v
\`\`\`

The test suite checks the three-column contract, known family mappings, preservation of all 14 renderer profiles, unique IDs and snapshot completeness.
