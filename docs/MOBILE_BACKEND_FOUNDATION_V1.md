# Mobile Backend Foundation — VentuSample

## Decision
VentuSample is a deterministic offline audio workstation/core, not a real-time DAW or cloud audio engine. Mobile backend should expose project/preset/pack exchange and bounded offline render jobs without changing the existing DSP authority.

## Target architecture
- Existing C11/C++20 deterministic engine and versioned pack manifests remain canonical.
- API handles project metadata, preset/seed parameters, source asset transfer, render job lifecycle and WAV/manifest retrieval.
- Rendering uses bounded workers with CPU/memory/time quotas; no implicit microphone capture, background audio recording or telemetry.
- Mobile client manages sessions and preview/download; platform audio playback is a client concern.
- Sync/cloud storage is optional, authenticated and user-selected.

## Implementation stages and gates
1. Audit C ABI, pack v1/v2, WAV constraints, DSP graphs, Qt boundary and build options.
2. Define job, cancellation, progress, artifact and error schemas.
3. Implement service adapter invoking existing offline render APIs only.
4. Add mobile-friendly pack/project control surface and explicit asset transfer.
5. Verify deterministic seeds, peak limits, resource quotas, cancellation and cross-version manifests.
6. Document offline/non-real-time scope and platform support.

## Release acceptance
No VST/AU host, real-time engine or cloud processing claim without actual implementation and tests. Reproducible output and explicit source/licence metadata are preserved.
