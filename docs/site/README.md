# VentuSample — Product and Search Reference

**Preferred product title:** VentuSample — Native Hip-Hop Sample and Music Workstation

**Search description:** Offline-first sample creation and multitrack audio production for Windows and Linux. Seeded generation, native DSP, sample editing, arrangement, mixing and reproducible PCM export.

## Product definition

VentuSample is a native desktop audio workstation and deterministic sample
generator. The C11/C++20 engine transforms explicit source material, seeds and
bounded parameters into repeatable samples, arrangements, mixes and PCM
exports. The optional Qt 6 Widgets workstation provides the production
interface; offline rendering remains separate from playback audition.

## Core capabilities

- Deterministic sample generation with explicit seeds and style profiles.
- Bounded sample processing, chopping, pitch and timing adjustment.
- Native DSP with measurement and validation boundaries.
- Multitrack arrangement, buses, sends and alternate takes.
- Optional native VST3 hosting when the official Steinberg SDK is available.
- Reproducible PCM export and evidence-bearing render metadata.

## Canonical source references

- [Product overview](../README.md)
- [Architecture](../ARCHITECTURE.md)
- [Native Control Center](../CONTROL_CENTER.md)
- [Native module catalog](../mini-apps/README.md)
- [Build and release instructions](../README.md)

## Transparency

VentuSample is an offline-first desktop product. Planned workstation features
are not presented as shipped capabilities. The repository source, tests and
release artifacts are the source of truth for current implementation status.
No separate browser application, JavaScript launcher or WebView is shipped.
