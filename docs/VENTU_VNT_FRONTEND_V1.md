# Ventu .vnt front end v1

**Contract:** \`ventu.audio-graph/v1\`  
**Implementation:** C++20 lexer, parser, source-spanned AST and static graph checker.  
**Execution status:** front end only; no graph lowering, audio execution or real-time service.

## Pipeline

\`\`\`text
.vnt source
  -> bounded ASCII-syntax lexer (UTF-8 strings/comments)
  -> parser with byte offsets and line/byte-column spans
  -> typed AST
  -> symbol resolution and dependency DAG
  -> offline graph type/resource checks
\`\`\`

The public API is \`language/ventu/vnt_frontend.hpp\` in namespace \`ventu::vnt\`:

- \`tokenize(source)\` exposes tokens and lexical diagnostics;
- \`parse(source)\` returns a module AST or parse diagnostics;
- \`check(module)\` validates the supported graph subset and returns stable topological order;
- \`compile(source)\` runs the complete front-end pipeline. It does not render audio or write files.

## Supported v1 subset

A module has one project identity, the exact \`ventu.audio-graph/v1\` language marker, \`offline_render\` target, sample clock, output format/layout, bounded budget block, optional seed provenance and one graph. Export declarations may appear inside the graph body (as in the published example) or immediately after it.

The first typed node catalogue is intentionally small:

| Declaration | Operation | Contract |
|---|---|---|
| \`source\` | \`oscillator\` | positive frequency below Nyquist; positive integer frame count |
| \`node\` | \`envelope\` | non-negative \`attack\` and \`release\` in milliseconds; positive combined duration |
| \`node\` | \`multiply\` | two graph values; audio × envelope or shape-compatible audio × audio |
| \`node\` | \`gain\` | one audio input; finite gain from -120 to +24 dB |
| \`output\` | \`quantize\` | one audio input; output format must match the module format |
| \`export\` | \`local_asset\` | one output and one safe relative asset name; no filesystem write occurs |

Supported sample formats are \`pcm16\`, \`pcm24\`, \`f32\` and \`f64\`; the first checker supports \`mono\` and \`stereo\`. Intermediate generator buffers use \`f32\`. The checker rejects unknown operations rather than assuming that a catalogue name has an implementation.

The six required budget keys are \`input_bytes\`, \`output_bytes\`, \`max_frames\`, \`working_set\`, \`max_nodes\` and \`max_parallel_branches\`. All are positive \`at_most\` bounds. Byte budgets accept \`bytes\` or \`MiB\`; frame budgets accept a unitless integer or \`frames\`; count budgets are unitless integers. Output byte size is calculated from frames, channels and output sample width. The working-set check verifies that the declared budget can hold at least one intermediate float buffer; it is a static lower bound, not measured peak memory or a reservation.

Numbers are base-10 decimal literals without exponent notation. Quantities are unit-bearing where the parameter requires a physical dimension. \`kHz\` converts to \`Hz\`, and \`s\` converts to \`ms\`. \`%\` is a lexical quantity unit but has no executable node parameter in this slice. Strings accept \`\\\"\`, \`\\\\\`, \`\\n\`, \`\\r\` and \`\\t\`. Identifiers and syntax tokens are ASCII; comments and string contents are valid UTF-8.

## Safety and determinism boundaries

- Source is capped at 65,536 bytes and 4,096 tokens.
- Source spans preserve byte offsets; line and column values are one-based, with columns counted in bytes.
- Duplicate declarations, duplicate budget keys, unknown fields/operations/references, dependency cycles, mismatched types, invalid units and output path traversal are rejected.
- Graph ordering is deterministic for a fixed source declaration order. This is a static order, not a scheduler or proof of cross-platform bit identity.
- The seed declaration is preserved as provenance only. No PRNG is run by the front end.
- \`local_asset\` is only a typed destination declaration. Parsing and checking do not touch the filesystem.
- \`realtime_service\`, device access, dynamic plug-in loading, network access and background capture are not implemented.
- VAS \`.vas\` remains the separate bounded DSP-chain language. No \`.vnt\` lowering into VAS or renderer commands is implied.
- Reaper continues to own cross-domain policy/admission; Ventu owns the audio graph semantics. This front end does not duplicate Reaper's service policy or load a runtime.

## Diagnostics

Lexical diagnostics use \`VNT-Lxxx\`, parser diagnostics use \`VNT-Pxxx\`, and graph/type/resource diagnostics use \`VNT-Txxx\`. Codes are stable identifiers; messages may be refined without changing the codes. The conformance executable is \`ventusample_vnt_frontend_tests\`, registered as \`ventusample-vnt-frontend-v1\` in CTest.

## Build and test

\`\`\`sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_CSHARP_MUSIC_ENGINE=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --target ventusample_vnt_frontend_tests --parallel
ctest --test-dir build -R '^ventusample-vnt-frontend-v1$' --output-on-failure
\`\`\`
