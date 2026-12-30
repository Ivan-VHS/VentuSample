#!/usr/bin/env python3
"""Refresh VentuSample's three-column, open-world music style index.

The MusicBrainz genre list is a mutable community tag index, not a universal
or culturally exhaustive ontology. This script preserves source labels and
marks inferred classifications so they can be curated without losing data.
"""
from __future__ import annotations

import argparse
import datetime as dt
import hashlib
import json
import re
import sys
import unicodedata
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUTPUT = ROOT / "data" / "music-style-taxonomy.v1.json"
SOURCE_URL = "https://musicbrainz.org/ws/2/genre/all?fmt=txt"
USER_AGENT = "VentuSample-MusicStyleTaxonomy/1.0 (https://github.com/Ivan-VHS/VentuSample)"

GENERATOR_PROFILES = [
    ("boom_bap", "Boom Bap", ("boom bap",)),
    ("east_coast", "East Coast", ("east coast", "east coast hip hop")),
    ("harlem_dip_trap", "Harlem Dip-Trap", ("harlem dip-trap", "harlem dip trap")),
    ("g_unit", "G-Unit", ("g-unit", "g unit")),
    ("modern_trap", "Modern Trap", ("modern trap",)),
    ("atlanta_trap", "Atlanta Trap", ("atlanta trap",)),
    ("uk_drill", "UK Drill", ("uk drill",)),
    ("uk_grime", "UK Grime", ("uk grime",)),
    ("memphis", "Memphis", ("memphis",)),
    ("jazz_rap", "Jazz Rap", ("jazz rap",)),
    ("g_funk", "G-Funk", ("g-funk", "g funk")),
    ("boom_trap", "Boom Trap", ("boom trap",)),
    ("cripple_trill", "Cripple Trill", ("cripple trill",)),
    ("billionaire_golden_era", "Billionaire Golden Era", ("billionaire golden era",)),
]

FAMILY_RULES = [
    ("Hip-Hop & Rap", r"\b(hip[\s-]?hop|rap|trap|drill|grime|phonk|plugg|boom bap|gangsta|chopper|battle rap|jerk rap|memphis rap|cloud rap|g-funk|hyphy|dirty south|turntablism|beatbox|beatboxing)\b"),
    ("Reggae & Ska", r"\b(reggae|ska|dancehall|rocksteady|ragga|dub poetry|dubwise|lovers rock|mento|riddim|soca)\b"),
    ("Latin & Caribbean", r"\b(latin|cumbia|salsa|bachata|merengue|reggaeton|tango|flamenco|bossa nova|samba|forr[oó]|forro|mpb|sertanejo|mariachi|ranchera|bolero|calypso|kompa|compas|zouk|son cubano|mambo|cha[\s-]?cha|bachat[oó]n|vallenato|joropo|cueca|huayno|fado)\b"),
    ("African & Diasporic", r"\b(afro|african|highlife|ju[jú]|juju|mbalax|sou[kc]ous|mbaqanga|kwaito|gqom|amapiano|bikutsi|makossa|chimurenga|mbube|isicathamiya|gnawa|raï|rai|ethio|benga|fuji|apala|agbadza|agbekor|kwassa|ziglibithy)\b"),
    ("Asian & Middle Eastern Traditions", r"\b(indian|hindustani|carnatic|raga|rag[aá]|chinese|japanese|korean|gamelan|gugak|gagaku|k-pop|j-pop|c-pop|mandopop|cantopop|arab|persian|iranian|turkish|maqam|mugham|qawwali|bhajan|kirtan|bhangra|ghazal|qaraami|oud|klezmer|mizrahit|baul|bhojpuri|yakshagana|kulintang|pansori|kunqu|noh|kabuki|taiko|enka|kay[oō]|kayōkyoku|keroncong|kwela)\b"),
    ("Classical & Art Music", r"\b(classical|baroque|medieval|renaissance|opera|operetta|oratorio|cantata|motet|madrigal|symphony|concerto|sonata|fugue|plainchant|ars nova|ars antiqua|ars subtilior|neoclassic|neoclassicism|serialism|chamber music|art song|ballet|suite|étude|etude|nocturne|prelude|overture|minimalism|expressionism|impressionism|neoromantic|post-classical)\b"),
    ("Religious & Devotional", r"\b(gospel|worship|hymn|chant|psalm|church music|religious music|nasheed|adhan|bhajan|kirtan|piyyut|zemirot|qawwali|spiritual|spirituals|mass|kontakion|nigun|praise & worship)\b"),
    ("Jazz", r"\b(jazz|bebop|hard bop|cool jazz|free jazz|swing|dixieland|big band|ragtime|gypsy jazz|jazz-funk|nu jazz|acid jazz|afro-cuban jazz|ethio-jazz)\b"),
    ("Blues", r"\b(blues|boogie-woogie|jump blues|delta blues|chicago blues|country blues|piedmont blues|hill country blues|electric blues|texas blues)\b"),
    ("Country & Americana", r"\b(country|americana|bluegrass|honky tonk|old-time|bakersfield|outlaw country|western swing|cowboy|appalachian|western music|yodeling|yodel)\b"),
    ("Soul, Funk & R&B", r"\b(r&b|rhythm and blues|soul|funk|motown|new jack swing|quiet storm|neo[\s-]?soul|hip house|boogie|disco|p-funk|go-go|minneapolis sound|blue-eyed soul)\b"),
    ("Metal", r"\bmetal\b|metalcore|deathcore|grindcore|blackgaze|djent|nwobhm"),
    ("Punk & Hardcore", r"\b(punk|hardcore|crust|powerviolence|emocore|emoviolence|oi|d-beat|queercore|screamo|post-hardcore)\b"),
    ("Rock", r"\b(rock|grunge|shoegaze|britpop|krautrock|psychobilly|rockabilly|garage|post-rock|post-punk|new wave|surf rock|math rock|prog rock|progressive rock|psychedelic rock)\b"),
    ("Pop", r"\bpop\b|pop music|city pop|hyperpop|synthpop|electropop|idol kay[oō]|kay[oō]kyoku"),
    ("Electronic & Dance", r"\b(electronic|electronica|edm|house|techno|trance|breakbeat|breaks|drum and bass|drum & bass|dnb|jungle|dubstep|hardstyle|gabber|rave|dance|club|electro|synthwave|synth|idm|intelligent dance|ambient|downtempo|trip[\s-]?hop|footwork|juke|garage|bass music|future bass|glitch|chiptune|chillsynth|nightcore|algorave|disco polo|balearic)\b"),
    ("Experimental & Sound Art", r"\b(experimental|avant[\s-]?garde|noise|drone|musique concrète|acousmatic|microsound|lowercase|field recording|sound art|sound collage|plunderphonics|free improvisation|indeterminacy|process music|sonification|sound poetry|black midi|extratone|cut-up|acoustic ecology)\b"),
    ("Folk & Traditional", r"\bfolk\b|traditional|old[- ]time|regional|ballad|lullaby|work song|sea shanty|griot|bard|polka|marching band|fiddle|world music"),
]
GENRE_RULES = [
    (r"\bhouse\b", "House"), (r"\btechno\b", "Techno"), (r"\btrance\b", "Trance"),
    (r"\bdrum\s*(?:and|&)\s*bass\b|\bdnb\b", "Drum and Bass"),
    (r"\bjungle\b", "Jungle"), (r"\bdubstep\b", "Dubstep"), (r"\bbreakbeat|\bbreaks\b", "Breakbeat"),
    (r"\bhip[\s-]?hop\b", "Hip-Hop"), (r"\bboom bap\b", "Boom Bap"), (r"\btrap\b", "Trap"),
    (r"\bdrill\b", "Drill"), (r"\bgrime\b", "Grime"), (r"\brap\b", "Rap"), (r"\bphonk\b", "Phonk"),
    (r"\bplugg\b", "Plugg"), (r"\brock\b", "Rock"), (r"\bmetal\b", "Metal"), (r"\bpunk\b", "Punk"),
    (r"\bjazz\b", "Jazz"), (r"\bblues\b", "Blues"), (r"\bfunk\b", "Funk"), (r"\bsoul\b", "Soul"),
    (r"\br&b|rhythm and blues", "R&B"), (r"\bpop\b", "Pop"), (r"\bcountry\b", "Country"),
    (r"\bfolk\b", "Folk"), (r"\breggae\b", "Reggae"), (r"\bska\b", "Ska"), (r"\bdancehall\b", "Dancehall"),
    (r"\bdub\b", "Dub"), (r"\bcumbia\b", "Cumbia"), (r"\bsalsa\b", "Salsa"), (r"\bbachata\b", "Bachata"),
    (r"\bmerengue\b", "Merengue"), (r"\btango\b", "Tango"), (r"\bflamenco\b", "Flamenco"),
    (r"\bclassical\b", "Classical"), (r"\bopera\b", "Opera"), (r"\bchant\b", "Chant"),
    (r"\bambient\b", "Ambient"), (r"\bdisco\b", "Disco"), (r"\bbluegrass\b", "Bluegrass"),
    (r"\bgospel\b", "Gospel"), (r"\bpolka\b", "Polka"), (r"\bgamelan\b", "Gamelan"),
]

def normalize(value: str) -> str:
    return " ".join(unicodedata.normalize("NFKC", value).casefold().split())

def slug(value: str) -> str:
    folded = unicodedata.normalize("NFKD", value).encode("ascii", "ignore").decode("ascii").lower()
    return re.sub(r"[^a-z0-9]+", "-", folded).strip("-") or "style"

def title_label(value: str) -> str:
    titled = " ".join(part[:1].upper() + part[1:] for part in value.split())
    for old, new in (("Uk", "UK"), ("Us", "US"), ("R&b", "R&B"),
                     ("G-funk", "G-Funk"), ("Hip-hop", "Hip-Hop"),
                     ("Dnb", "DnB"), ("Edm", "EDM")):
        titled = titled.replace(old, new)
    return titled

def classify_family(name: str) -> tuple[str, str]:
    for family, pattern in FAMILY_RULES:
        if re.search(pattern, name, re.IGNORECASE):
            return family, "high"
    return "Global & Regional Traditions", "low"

def classify_style(name: str) -> tuple[str, str, str]:
    family, confidence = classify_family(name)
    genre = title_label(name)
    for pattern, candidate in GENRE_RULES:
        if re.search(pattern, name, re.IGNORECASE):
            genre = candidate
            break
    return family, genre, confidence

def fetch_genres() -> list[str]:
    request = urllib.request.Request(SOURCE_URL, headers={"User-Agent": USER_AGENT})
    with urllib.request.urlopen(request, timeout=45) as response:
        text = response.read().decode("utf-8")
    names = sorted({line.strip() for line in text.splitlines() if line.strip()}, key=str.casefold)
    if not names:
        raise RuntimeError("MusicBrainz returned an empty genre index.")
    return names

def build_catalog(names: list[str]) -> dict:
    aliases = {normalize(alias): profile_id for profile_id, _, values in GENERATOR_PROFILES for alias in values}
    used_profiles: set[str] = set()
    entries = []
    used_ids = set()
    for name in names:
        family, genre, confidence = classify_style(name)
        profile_id = aliases.get(normalize(name))
        identifier = f"mb-{slug(name)}-{hashlib.sha1(name.encode('utf-8')).hexdigest()[:8]}"
        if identifier in used_ids:
            continue
        used_ids.add(identifier)
        if profile_id:
            used_profiles.add(profile_id)
        entry = {
            "id": identifier,
            "family": family,
            "genre": genre,
            "style": title_label(name),
            "source_genre_name": name,
            "source": "musicbrainz",
            "classification_confidence": confidence,
            "support_status": "implemented" if profile_id else "catalog_only",
        }
        if profile_id:
            entry["generator_profile_id"] = profile_id
        entries.append(entry)

    for profile_id, label, _ in GENERATOR_PROFILES:
        if profile_id in used_profiles:
            continue
        family, _, _ = classify_style(label)
        family = family if family != "Global & Regional Traditions" else "Hip-Hop & Rap"
        entries.append({
            "id": f"ventu-{slug(label)}-{hashlib.sha1(profile_id.encode()).hexdigest()[:8]}",
            "family": family,
            "genre": classify_style(label)[1],
            "style": label,
            "source_genre_name": None,
            "source": "ventusample_local",
            "classification_confidence": "curated",
            "support_status": "implemented",
            "generator_profile_id": profile_id,
        })

    entries.sort(key=lambda item: (item["family"].casefold(), item["genre"].casefold(), item["style"].casefold()))
    today = dt.date.today().isoformat()
    return {
        "catalog_id": "ventusample.music-style-taxonomy",
        "version": 1,
        "generated_at": today,
        "update_policy": "open_world_snapshot",
        "description": "A three-column, editable, source-traceable index of music traditions, genres and named styles. It is not a closed list of every musical practice.",
        "columns": ["family", "genre", "style"],
        "source_snapshot_count": len(names),
        "entry_count": len(entries),
        "generator_profile_count": len(GENERATOR_PROFILES),
        "sources": [
            {"name": "MusicBrainz Genre index", "url": SOURCE_URL, "retrieved_at": today, "record_count": len(names)},
            {"name": "VentuSample built-in generator profiles", "url": "https://github.com/Ivan-VHS/VentuSample", "retrieved_at": today, "record_count": len(GENERATOR_PROFILES)},
        ],
        "generator_profiles": [{"profile_id": profile_id, "label": label} for profile_id, label, _ in GENERATOR_PROFILES],
        "entries": entries,
    }

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--check", action="store_true", help="compare the current online source snapshot without writing")
    args = parser.parse_args()
    try:
        catalog = build_catalog(fetch_genres())
        payload = json.dumps(catalog, ensure_ascii=False, indent=2) + "\n"
        if args.check:
            if not args.output.exists():
                print(f"Missing catalog: {args.output}", file=sys.stderr)
                return 1
            current = args.output.read_text(encoding="utf-8")
            if current != payload:
                print("Music style catalog is out of date; run the sync tool to refresh it.", file=sys.stderr)
                return 1
            print(f"PASS: {catalog['source_snapshot_count']} source styles; {catalog['entry_count']} catalog rows.")
            return 0
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(payload, encoding="utf-8", newline="\n")
        print(f"Updated {args.output}: {catalog['source_snapshot_count']} source styles, {catalog['entry_count']} rows.")
        return 0
    except (OSError, UnicodeError, RuntimeError) as error:
        print(f"Music style sync failed: {error}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    raise SystemExit(main())
