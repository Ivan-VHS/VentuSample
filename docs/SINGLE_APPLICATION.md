# One Program Contract — VentuSample

**Target product:** VentuSample Workstation  
**Canonical entry point:** the Qt application created by `src/main.cpp`  
**Canonical model:** CrateGraph session  
**Application boundary:** audio creation, arrangement, analysis and rendering.

## Composition

One Workstation and one session graph own:

- source import, metadata, provenance and deterministic seeds;
- non-destructive chopping and sample mapping;
- tempo, meter, groove and swing;
- sampler voices, synthesis, filters and modulation;
- arrangement, clips and routing;
- peak, RMS, loudness, crest and phase analysis;
- offline print/export, preview and session receipts.

## Single-program rules

- Every UI, CLI and automation surface uses the same session facade and CrateGraph.
- One authoritative DSP implementation owns audio semantics.
- Offline rendering and real-time processing share domain models but keep separate execution policies.
- Real-time callbacks must not allocate, block, access files/network or wait for UI work.
- Optional SDKs and companion engines are internal backends, not separate user-facing products.
- Audio/DSP ownership stays in VentuSample; other repositories integrate through versioned contracts.

## Migration gate

Inventory every generator, renderer, previewer and engine entry point. Route them through the session facade, then remove duplicate DSP only after deterministic numeric-parity and render tests pass.

**Completion means:** one VentuSample application and one project/session model from creation to verified export.
