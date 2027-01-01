# VentuSample — Modular Monolith Contract

**Status:** target architecture with an executable integration baseline; complete migration is not claimed.

## Executable integration baseline

See [VENTU_UNIFIER.md](VENTU_UNIFIER.md) for the current owner map, façade/build wiring, feedback contracts and executable regression gates. The native build now compiles the shared façade into ventusample_core, links the one canonical ventusample_daw implementation and registers a cross-domain façade test. This is an integration milestone, not a claim that every UI action or every persistence/device path has already migrated.

## Product boundary

VentuSample is the ecosystem's sole owner of audio production, sample generation, music analysis, DSP, routing and rendering. The DAW Workstation and sample-generation workflows are surfaces over one canonical project/session graph and one audio engine.

## Canonical modules

1. **CrateGraph** — project, sources, metadata, seeds, presets, graph and history.
2. **Source and Chop** — bounded import, non-destructive slicing and playback mapping.
3. **Pocket** — musical time, groove, swing and deterministic variation.
4. **Tone Engine** — sampler voices, synthesis, filters, saturation and modulation.
5. **Route Graph** — buses, effects, cycle detection, latency and automation.
6. **Realtime Engine** — device callback and bounded control queues.
7. **Print Engine** — deterministic offline render and export.
8. **Meter and Receipt** — measurements, provenance, parameters and output hashes.
9. **Workbench Adapters** — desktop, CLI, import/export and optional plug-in host.

## Monolith rules

- Keep one authoritative audio graph, engine and session model; do not build separate generators or DSP stacks for each UI.
- Keep offline rendering deterministic and separate from realtime playback/recording.
- The realtime callback performs no allocation, blocking lock, filesystem/network I/O or UI wait.
- Plug-in hosting remains an explicit extension boundary; it must not fork the native engine's routing or session semantics.
- All audio/DSP code remains in VentuSample. Other repositories may consume versioned metadata or control APIs, not duplicate DSP.
- Reaper may provide scripting/expressions but does not own audio buffers or callbacks.
- Preserve offline project creation and rendering where supported; external devices are optional adapters.

## Build and verification gate

Build the portable engine once and link all supported desktop/CLI surfaces to it. Required checks: graph validation, deterministic render fixtures, sample-format bounds, routing-cycle and latency tests, real-time callback allocation/lock checks, device-adapter tests and one end-to-end create→arrange→mix→print path. Mark optional SDK/plug-in features explicitly.

## Migration sequence

1. Inventory engine, DAW, generator, UI, device, plug-in and export paths.
2. Identify duplicated audio/session models and choose the canonical graph.
3. Route generators, preview and workstation operations through the same engine API.
4. Separate realtime and offline execution contracts without duplicating DSP semantics.
5. Remove obsolete paths only after golden renders, project compatibility and callback evidence pass.

## Acceptance invariants

- One CrateGraph and one audio/DSP owner.
- Offline output is reproducible within its declared numeric model.
- Realtime code respects hard callback constraints.
- UI and device adapters cannot redefine audio semantics.
- Plug-in and SDK optionality does not fragment the core product.


## Implemented composition slice — VentuKernel v1

The first executable application-level unifier is now `VentuKernel`, compiled into the same `ventusample_core` target as the existing generator, DAW, DSP and workstation services.

- The public `FacadeRequest` path now belongs to the core build and has a registered native test.
- The sample-pack workflow routes through the facade and `VentuKernel`; the existing worker, cancellation and queued progress path remains intact.
- A bounded feedback hub exposes 256 retained events and up to 16 observers. MainWindow receives non-application module events through Qt's queued event mechanism.
- An attached `CreativeSession` can record operation metadata without owning audio buffers.
- Real-time block rendering and input capture remain outside this control-plane hub. They continue through the prepared engine and atomic telemetry path.
- Reaper remains the optional policy/orchestration boundary; this integration does not duplicate DSP or claim a default linked Reaper runtime.

See [VentuKernel Integration v1](docs/VENTU_KERNEL_INTEGRATION_V1.md). The complete source/consumer migration and clean native CI verification are still required before the modular-monolith migration can be called complete.
