# Native UI migration — VentuSample

**Branch:** `native-ui/migration-20261228`  
**Inventory:** 5 HTML, 13 CSS, 11 JavaScript files.

## HTML entry points

- `PROJECT_ATLAS.html`
- `control-center/index.html`
- `docs/resource-allocation-500-uah.html`
- `mini-apps/index.html`
- `site/index.html`

## Native destination

- **C++20 + Qt 6:** the primary workstation surface belongs in the existing native desktop profile. Audio generation, arrangement, routing and export remain owned by VentuSample's C++/C11 engine.
- **C# .NET 10:** `engines/Ventu.MusicEngine/` remains an offline companion engine; it must be called through the established process/contract boundary, not by duplicating generation logic in UI code.
- **Audio ownership:** no audio-production modules are moved into unrelated repositories.
- **Atlas/site/docs:** preserve product information as Markdown and structured manifests; use SVG/PNG for static visual references.

## Acceptance criteria

Native UI must support deterministic seeds, bounded parameters, visible engine status, local media selection, undo-safe edits and reproducible export. The GUI must never claim an audio render succeeded until the native engine returns a successful artifact receipt. No WebView/HTML runtime is allowed in the shipped workstation.

**Status:** native Qt/C++ and C# engine destinations verified in repository configuration; static product and catalogue pages remain to be retired after equivalent native/documentation outputs exist.
