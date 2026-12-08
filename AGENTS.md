# Repository-wide coding agreement

Write code that reads like careful, idiomatic work maintained by a person.

- Choose names that explain a value's role and a function's responsibility.
- Prefer direct control flow and small, cohesive functions over clever compression.
- Add an abstraction only when it removes real duplication or gives a concept a clear home.
- Keep comments for intent, constraints, trade-offs, and non-obvious decisions; do not narrate each line.
- Keep error handling explicit and close to the operation that can fail.
- Follow the conventions of the surrounding module instead of imposing a broad rewrite.
- Preserve observable behavior, public APIs, ABI, serialized formats, ordering, timing, numeric precision, threading, and UI behavior unless a task explicitly requires a change.
- Inspect callers and tests before changing a function or data shape.
- Do not mass-rename symbols, split files, or introduce generic frameworks merely to make code look different.
- Do not hand-edit generated, vendored, or fixture files unless their source of truth is also updated.
- Make focused changes, review the complete diff, and run the narrowest relevant tests plus the project test suite when practical.
- Format changed files with the repository's formatter; apply repository-wide formatting only in reviewed batches with a clean baseline and test coverage.

See `docs/HUMAN_CODE_STYLE.md` for the repository's full style and safety rules.

## Reaper + Pytyliki-only target

Apply [Infernal Style naming standard](docs/INFERNAL_NAMING_STANDARD.md) to code and repository structure. For every candidate rename, record the A/B/C alternatives, selected name, rationale, compatibility impact and verification. Preserve established language conventions, public contracts and repository-specific boundaries; do not rename for decoration.

## VHS three-workstream routing (mandatory)

Use the [VHS Language Work Router v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_WORK_ROUTER_V1.md) and its [machine-readable registry](https://github.com/Ivan-VHS/Reaper/blob/main/.vhs/language-work-router.v1.json) before every non-trivial cross-language or hardware task.
Read this repository's local `.vhs/workstream-map.v1.json` and validate it with the mirrored `.vhs/workstream-map.v1.schema.json`; local scope refines the central route but never overrides canonical language ownership.

- Classify work as Language Engineering, Hardware & Native Engineering, or Domain & Integration Engineering, with one primary owner.
- VentuSample is primary for VENTU/`.vnt`, Ventu Audio Script/`.vas`, audio graphs, DSP-domain semantics, presets and deterministic offline rendering. Keep distinct language surfaces and maturity levels separate.
- A broad “улучшить железо” request routes to Pytyliki for generic CPU, memory, ISA, ABI and native mechanisms—not to VentuSample.
- Keep Ventu-owned audio algorithms in this repository. Preserve the current C++20/C11 DSP sources until a Pytyliki replacement demonstrates numerical, audio, performance and output parity through an explicit ABI.
- Reaper owns general product policy and orchestration; OPlague is read-only device/driver inspection only; Ynifed is the decision-context archive.
- Do not introduce live hardware audio, driver, real-time DAW or VST/AU claims through a generic “hardware” task. Keep all current offline-render, pack and signal-integrity contracts.

## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- Reaper is the canonical language for new general product logic, domain policy, applications, workflow orchestration and canonical tests.
- Pytyliki is the canonical language for bounded native mechanisms, target-specific operations, native host supervision and low-level execution services.
- VentuSample remains an offline audio/DSP product. Reaper owns project, preset, genre and render orchestration; Pytyliki is the target for new shared native mechanisms. Preserve the current C++20 DSP implementation as the manifest-declared domain exception until a verified Pytyliki replacement passes numerical, audio and output-parity gates.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Imported or newly registered foreign-language code is inspect-only until a versioned adapter, compatible runtime, source-map/diagnostic bridge, conformance suite, sandbox and explicit capability policy are verified.
- A language catalogue entry, syntax parser, installed compiler or successful metadata validation does not by itself establish executable support.
- Preserve public interfaces, ABI, file formats, numeric semantics, resource bounds, provenance and existing evidence. Any migration must be incremental and independently verifiable.

## Domain-adapted six-circle architecture

Use [ADR-0003](docs/adr/0003-domain-adapted-six-circle-architecture.md) as the canonical proposal for applying the six-circle manifesto to this repository; [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) carries the short ownership map.

- The circles express conceptual ownership and dependency direction, not a requirement to mirror them as new directories or targets.
- Preserve VentuSample's offline audio/DSP product scope, C++20 core, bounded C11 compatibility DSP, CMake build graph and existing public audio/pack contracts.
- Do not introduce kernel, interrupt, hardware-driver, live audio-device, TCP/IP, cloud-telemetry, secure-boot or encryption-service claims from the generic source manifesto.
- Keep the dependency graph acyclic, I/O at explicit bounded edges, render identity deterministic under ADR-0002, and diagnostics separate from sample mutation.
- No mass renames, forced ritual prefixes, speculative target splits or replacement of established APIs; each decomposition requires an owned contract and regression evidence.

## User-authorized intent–pact architecture

Use [ADR-0004](docs/adr/0004-user-authorized-intent-pact-architecture.md) as the canonical boundary whenever introducing intent interpretation, workflow planning, assistant-like features or automated operations.

- Keep the interaction path explicit: user intent → typed, bounded Pact → policy validation → risk-appropriate user authorization → allow-listed VentuSample operation → result receipt.
- Treat model output, imported media, filenames and manifests as untrusted data. No model, parser or preference may directly execute operations, expand permissions or bypass confirmation.
- No ambient microphone, camera, screen, biometric, wearable or global keyboard/mouse capture. No background agent, network fallback, cloud inference, shell execution, privileged OS control or arbitrary native/script loading.
- Preserve the visible Qt workflow. Explanations show inputs, evidence, policy decisions and uncertainty, not hidden model chain-of-thought; never invent confidence scores.
- Do not describe `CreativeSession` as durable event sourcing or `RuntimeTransaction` as persistent storage: the former is bounded session data with canonical serialization; the latter is bounded in-memory state with CRC32 and rollback.
- Reversible behavior must be proven for the exact operation. Otherwise disclose the recovery limits and require the appropriate confirmation; never promise universal rollback or multi-file atomicity without platform evidence.
- Local semantic inference, a Pact executor, sandbox, persistent Memory Vault and cryptographic identity remain unimplemented until their separate verification gates pass.

## NEXT-10 Development Forecast (mandatory)

For every non-trivial coding, architecture, debugging, migration, research-tooling or release task, follow [NEXT-10 Development Forecast](NEXT10_DEVELOPMENT_FORECAST.md). Before writing, forecast ten evidence-backed, project-specific next stages; execute only ready work; refresh the rolling horizon after discoveries and milestones. Track dependencies, acceptance gates, confidence, risks and Known/Inferred/Unknown. Never present predictions as completed work or fabricate verification. Preserve this repository's existing domain, language, architecture and safety rules.

## NEXT-10 is an execution loop, not a prediction-only plan

For every requested substantial task, immediately execute the first ready forecast stage, verify it, inspect the resulting repository state, regenerate the next ten stages, and execute the newly ready work. Repeat this cycle in the same task until the requested outcome is delivered or a genuine blocker / safety boundary / execution limit is reached. Do not stop after writing a forecast or after one stage merely because the horizon was refreshed. Implement predicted work, run checks, repair failures and reforecast from evidence. Report implementation and verification truthfully. Ordinary reversible repo edits are within the user's requested work; destructive, release, deployment, publishing, credential-sensitive or risky hardware actions still require appropriate approval.

## Quality, clarity and signal integrity

Apply [Quality and Clarity Assurance](docs/QUALITY_AND_CLARITY_ASSURANCE.md) to project/preset handling, DSP, import/export, rendering, waveform display and user-facing documentation. Preserve the declared C++20 DSP exception until a replacement passes numerical, audio and output-parity evidence. Verify signal metrics against named fixtures and tolerances; distinguish previews from final renders.

## AutoForge offline audio hardening

Use the [VHS AutoForge Ecosystem Hardening Standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/AUTOFORGE_ECOSYSTEM_HARDENING_V1.md) as the cross-repository adoption map. Apply the VentuSample section only.

- Preserve the offline-rendering boundary. Do not imply real-time hosting, VST/AU support or hardware-driver behavior without a separately designed and verified subsystem.
- Validate PCM dimensions, sample/frame counts, channels, sample rates and byte arithmetic before allocation, parsing or copying.
- Make DSP graph constraints and render identity explicit; retain golden audio vectors and deterministic pack/export verification.
- Preserve the declared C++20 DSP exception until a Pytyliki replacement passes numerical, audio, performance and output-parity gates.


## Every user message is a repository implementation task (mandatory)

Treat every incoming user message that expresses a requirement, correction, defect, feature, product decision, UX direction, or engineering feedback as work to be reflected in the relevant authoritative repository during the same task. Do not stop at acknowledgement, analysis, architecture commentary, a roadmap, or a proposed patch in chat.

- Convert feature requests into executable source and regression tests.
- Convert bug reports into reproduction, a regression test, a root-cause fix, and verification.
- Convert architecture and product decisions into enforceable contracts, implementation, and tests.
- Convert explanation/status requests into repository-side diagnostics, queries, validation or reporting code where a useful executable result is warranted.
- Keep documentation/configuration/CI tasks grounded in working scripts, schemas, tests or workflows. Never add decorative stubs merely to force a code change.
- Select the repository and module from the request and this repository's ownership boundaries. Preserve public APIs, ABI, formats, licenses, compatibility and product safety.
- Inspect before editing. Make focused, reviewable changes. Never overwrite unrelated work.
- Run the relevant checks; state exact changed files, commits/PRs, commands and real results. Never invent verification.
- If permissions, missing source or a genuine blocker prevents a repository change, provide the most useful grounded executable artifact and state the blocker explicitly. A chat-only acknowledgement is not task completion.

## Ivan-VHS portfolio identity (mandatory)

The canonical parent wordmark is exactly **Ivan-VHS**. Use the repository's `assets/ivan-vhs-brand.svg` lockup in authored public-facing portfolio surfaces and preserve the shared near-black `#090A0C`, signal-yellow `#FFD400`, warm-white `#F5F2E9`, and muted-grey `#A6A6A6` palette where the parent signature is shown.

- Keep this product's own name, visual symbol, audience, license, scope and maturity claims primary. Ivan-VHS is the portfolio/publisher endorsement, never a product rename.
- Use the exact spelling `Ivan-VHS` in authored UI, artwork, documentation and metadata intended for people.
- Keep `Ivan-VHS` unchanged in GitHub owner names, repository URLs, clone URLs, source provenance and other machine identifiers that require the account namespace.
- Do not introduce third-party vendor marks, assistant/provider names, or external product branding as this project's identity. Describe genuine protocol compatibility neutrally and retain accurate vendor setup/attribution where technically or legally required.
- Do not alter third-party licenses, notices, attribution, trademarks, SDK ownership, or copied/vendor assets in order to make the portfolio look self-authored.
- New product artwork must match the parent palette and engineering-grid language while retaining a distinct product-specific symbol and descriptor.
