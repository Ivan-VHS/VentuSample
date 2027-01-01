# Ventu .vnt Front-End v1 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: use the established TDD cycle and preserve the VentuSample repository boundaries.

**Goal:** Implement the first bounded, testable \`.vnt\` lexical, syntactic and static graph-checking path.

**Architecture:** Add a standalone C++20 front end under \`language/ventu/\`. It produces a source-spanned AST and validates the small, documented offline node catalogue; it does not lower or execute audio. Keep VAS, Reaper policy and the existing C++20/C11 audio engines separate.

**Tech Stack:** C++20, CMake, CTest, GitHub Actions.

**Spec:** \`docs/VENTU_DAK_AUDIO_GRAPH_LANGUAGE_V1.md\`.

## Global Constraints

- Preserve the \`.vnt\` source spelling and \`ventu.audio-graph/v1\` contract.
- Syntax tokens and identifiers are ASCII; string/comment text is valid UTF-8.
- Source and token limits are 65,536 bytes and 4,096 tokens.
- Only \`offline_render\`, mono/stereo and the explicitly listed graph nodes are supported.
- Keep \`.vas\` separate and do not add device, real-time, plug-in-loading or filesystem effects.
- Reaper remains the cross-domain policy/orchestration owner.

## Review Focus

- Malformed UTF-8, NUL, string escapes and Unicode syntax must fail closed.
- Decimal overflow, unit mismatch and equivalent units must behave predictably.
- Duplicate names/fields, unknown references and dependency cycles must be diagnosed.
- Nyquist, frame, output-byte and working-set boundaries must be checked before any future lowering.
- Export paths must remain relative and traversal-free; the parser must not write files.

---

### Task 1: Lexer, parser and AST

**Files:** \`language/ventu/vnt_frontend.hpp\`, \`language/ventu/vnt_frontend.cpp\`, \`tests/test_ventu_vnt_frontend.cpp\`.

- [x] Define byte-accurate source spans, tokens, quantities, call expressions and module declarations.
- [x] Lex ASCII syntax, UTF-8 strings/comments, comments, escapes, decimal numbers and explicit units under bounded source/token limits.
- [x] Parse module declarations, budgets, optional seed, graph statements and local exports.
- [x] Cover the canonical notification graph and malformed/boundary source in C++ conformance tests.

### Task 2: Typed offline graph checks

**Files:** \`language/ventu/vnt_frontend.cpp\`, \`tests/test_ventu_vnt_frontend.cpp\`.

- [x] Resolve graph references and produce stable topological order; reject duplicate identities and cycles.
- [x] Type-check oscillator, envelope, multiply, gain and quantize nodes.
- [x] Enforce sample rate, Nyquist, format/layout, frame, output-byte and minimum working-set rules.
- [x] Reject unsafe exports and unimplemented real-time target requests.

### Task 3: Build, contract and CI wiring

**Files:** \`CMakeLists.txt\`, \`docs/VENTU_DAK_AUDIO_GRAPH_LANGUAGE_V1.md\`, \`docs/VENTU_VNT_FRONTEND_V1.md\`, \`.vhs/workstream-map.v1.json\`, \`examples/ventu/notification_pack.vnt\`, \`.github/workflows/ventu-vnt-frontend.yml\`.

- [x] Register the library and conformance executable in CMake/CTest.
- [x] Publish the supported subset and honest non-goals in the language specification.
- [x] Update the workstream status and add the executable example.
- [ ] Run CI for the focused conformance target.
