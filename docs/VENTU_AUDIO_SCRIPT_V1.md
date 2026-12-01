# Ventu Audio Script v1

**Extension:** `.vas`  
**Language owner:** VentuSample  
**Domain:** deterministic offline audio and DSP chain composition  
**Status:** bounded source compiler backed by the transactional Quantum Audio chain API.

## Purpose

Ventu Audio Script (VAS) is a small declarative language for writing, validating and applying an offline audio-processing chain. It makes DSP authoring and algorithmic processing readable without turning VentuSample into a general-purpose programming language or a live DAW.

A VAS program declares an audio task, an ordered chain and per-plugin controls. The compiler resolves each plugin against the built-in Quantum Audio catalogue and lowers the source into `QuantumAudioChainStep` records. The resulting plan is passed to the existing transactional `processQuantumAudioChain` operation.

## Example

~~~vas
audio "G-Unit 93" {
    chain {
        plugin "strange-quark" {
            amount = 0.62;
            tone = 0.78;
            rate = 0.24;
            mix = 0.71;
        }
        plugin "pion-punch" {
            amount = 0.78;
            tone = 0.38;
            rate = 0.15;
            mix = 0.82;
        }
    }
}
~~~

A plugin name may be either its stable catalogue ID or its display name. Controls omitted from a plugin block inherit that module's built-in defaults.

## Grammar v1

~~~ebnf
document       = "audio", string, "{", "chain", "{", plugin+, "}", "}", EOF ;
plugin         = "plugin", string, "{", { assignment }, "}" ;
assignment     = parameter, "=", number, ";" ;
parameter      = "amount" | "tone" | "rate" | "mix" ;
number         = digit+, [ ".", digit+ ] ;
string         = '"', { valid_utf8_char | escape }, '"' ;
escape         = '\\"' | "\\\\" | "\\n" | "\\r" | "\\t" ;
~~~

Whitespace and `#` line comments are allowed between tokens. Strings cannot contain raw line breaks. The grammar intentionally has no variables, functions, loops, conditionals, imports, arbitrary expressions or external calls.

## Compiler and limits

The public API is declared in `src/audio_script.hpp`:

- `compileAudioScript(source, output, diagnostic)` is a pure source-to-plan operation.
- `executeAudioScript(program, audio)` delegates to the transactional offline DSP chain.

Compiler checks include UTF-8 and embedded-NUL validation, syntax, plugin identity, parameter names, duplicate parameter assignments, finite values and the inclusive `[0, 1]` range.

| Limit | v1 value |
|---|---:|
| Source bytes | 65,536 |
| Tokens | 4,096 |
| Plugin steps | 133 |
| Script name | 96 UTF-8 bytes |
| Parameter values | finite double in [0, 1] |

A failed compile clears the output program and returns a stable `VAS-*` diagnostic with byte offset, line and column. Compilation itself does not process audio, access files, load plugins, launch processes, access the network or touch audio hardware.

## Runtime boundary

VAS programs are plans, not arbitrary executable scripts. Execution applies known DSP modules to an in-memory `AudioBuffer` through the offline processor. The chain works on a private candidate buffer and commits the new signal only when every step succeeds. A failed step leaves the caller's original audio unchanged.

VAS is not parsed or run from a real-time audio callback. It does not provide filesystem access, shell/process access, dynamic module loading, network access, device access or firmware operations. It does not claim real-time playback or hard real-time guarantees.

## Reaper and Pytyliki relationship

Reaper remains the general language and source-level orchestration owner. Pytyliki owns native processor, memory, device, ABI and target mechanisms. Ventu owns VAS syntax and audio-domain lowering. Future interchange between these projects must use explicit versioned schemas; no project silently adopts another project's language semantics.

The VAS compiler does not reinterpret Iron Syntax records or hardware IR as DSP instructions. A validated source-origin record remains provenance metadata, not an audio command.

## Acceptance

The dedicated native test target covers valid compilation, catalogue resolution, default parameters, offline execution, failed execution plans, malformed strings, unknown plugins and parameters, duplicate assignments, out-of-range/non-finite values, UTF-8/NUL handling and source/token bounds.
