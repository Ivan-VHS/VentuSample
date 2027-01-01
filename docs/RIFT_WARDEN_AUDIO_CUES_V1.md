# Rift Warden — game-audio cue map v1

**Status:** cue contract for VentuSample's documented game-audio runtime. This maps events to sound-design intent; it does not claim that PCM assets or a shipped mix have been authored.

## Runtime boundary

- DAK emits gameplay events from its deterministic 60 Hz simulation.
- VentuSample owns PCM decoding, voice allocation, buses and mixing.
- The desktop host owns the physical output device.
- Audio playback must not change simulation state, input timing or replay digests.
- Cue delivery is best-effort and bounded. Missing audio assets must degrade to silence, not block or stall a game tick.

## Cue map

| Event ID | Trigger | Bus | Sound-design direction |
|---|---|---|---|
| `player.tether_charge` | charge rises while the action is held | `DAK_GAME_AUDIO_BUS_COMBAT` | low iron resonance with a restrained rising overtone |
| `player.tether_release` | stored charge becomes orbital impulse | `DAK_GAME_AUDIO_BUS_COMBAT` | chain snap, heavy air-cut and short sub impact |
| `player.phase_shift` | beat pulse changes Solid/Echo | `DAK_GAME_AUDIO_BUS_COMBAT` | two clearly distinguishable tonal signatures |
| `player.resonant_shield` | shield window begins | `DAK_GAME_AUDIO_BUS_COMBAT` | amber metallic ring with a short spectral tail |
| `warden.telegraph` | next 36-tick counterattack is visible | `DAK_GAME_AUDIO_BUS_COMBAT` | dry warning scrape; no long tail over the beat |
| `warden.counterattack` | counterattack resolves | `DAK_GAME_AUDIO_BUS_COMBAT` | deep stone/iron impact, with a clear transient |
| `warden.seal_broken` | one of six seals is removed | `DAK_GAME_AUDIO_BUS_COMBAT` | bright forged-metal fracture; six hits should remain countable |
| `player.hull_damaged` | hull is reduced | `DAK_GAME_AUDIO_BUS_COMBAT` | short low-frequency damage cue |
| `player.overheat` | heat reaches the limit | `DAK_GAME_AUDIO_BUS_COMBAT` | unstable steam/pressure release |
| `warden.defeated` | sixth seal breaks | `DAK_GAME_AUDIO_BUS_MUSIC` | layered amber chord resolving the rift-violet drone |

## DAK audio ABI mapping

The current DAK host ABI exposes four cue buses only: `MUSIC`, `AMBIENCE`, `COMBAT` and `UI`. The cue table therefore uses those exact enum identities; `ritual` is a creative cue family, not a fifth ABI bus, and `master` is the final output stage rather than a cue destination. If a future VentuSample profile adds logical sub-buses, it must map them into the four DAK bus IDs without changing the ABI or inserting a mixer into the simulation tick.

## Mix and implementation constraints

1. Keep the main beat pulse intelligible; telegraph and impact cues must not mask the pulse window.
2. Use separate `combat`, `ritual`, `environment` and `master` buses; no per-frame bus creation.
3. Preload or cache decoded clips before combat. Do not allocate or decode in the 60 Hz callback.
4. Coalesce repeated low-priority charge cues; never coalesce the six `warden.seal_broken` events.
5. Use explicit event priority and bounded voice stealing; never block on a full queue.
6. Record cue asset IDs and mix settings in a versioned VentuSample pack manifest.

## Suggested visual-to-audio palette

Hogfather: hide, butchered iron and forge amber. Swamp Golem: damp stone, root creak, spores and muted violet. Clockwork Executioner: ratchet, chain, rain-on-metal and a cold spectral overtone. These are authoring directions, not existing audio assets.
