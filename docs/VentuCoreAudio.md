# VentuCore.Audio — offline DSP engine

**Project:** `engines/Ventu.MusicEngine`  
**Runtime:** C# 14 / .NET 10  
**Execution:** bounded, deterministic, local offline processing  
**Integration:** the full-song procedural renderer's stereo master bus

## What is implemented

- **AudioBlock:** an interleaved, dimension-checked borrowed block. Sample rate, frame count, channel count and input/output extents are validated before processing.
- **SignalVault:** a preallocated two-buffer scratch pool. The graph processes bounded blocks and does not allocate per sample. The pool is a normal offline synchronization primitive; it is not advertised as lock-free or safe for a hard real-time callback.
- **ProcessingGraph / AudioEngine:** an ordered processor pipeline with finite-value checks, bounded blocks and per-block commit. A failed stage does not publish its partially written block to the caller.
- **FastMath:** an inline rational tanh approximation and a hardware-vectorized scalar multiply helper, with a portable scalar tail.
- **IronCoreProcessor:** configurable four/eight-times oversampled interpolation, nonlinear shaping, a small stateful hysteresis-inspired memory term and a weighted decimation stage. It is an audio-oriented approximation, not a physical Jiles–Atherton magnetic model.
- **SpectralCompressor:** eight linked bands produced by seven cascaded Linkwitz–Riley fourth-order crossovers. Per-band envelope detection, adjacent-band spreading and configurable attack/release smoothing (1–200 ms / 5–2000 ms) are applied before recombination.
- **Master integration:** the graph runs on the generated stereo master before the existing oversampled true-peak measurement and final ceiling guard. The dry stems remain separate from the master processing path.

## Processing and safety contract

The engine accepts mono through eight-channel interleaved buffers and sample rates from 8 kHz through 384 kHz. The music renderer currently uses the stereo master path. Each processor reads a source span and writes a separate destination span. The graph validates shape and finite values, runs each block through the same ordered processors, and commits the block only after every stage succeeds.

The engine is synchronous and offline. It does not open an audio device, run a driver callback, load VST/AU plug-ins, perform background capture, or claim real-time latency guarantees. The C# implementation is an integrated companion path in the existing procedural music engine; it does not replace VentuSample's canonical native C++20/C11 DSP implementation.

## Verification

The no-NuGet test executable covers the math approximation, SIMD/scalar multiplication, saturation repeatability and bypass, multiband crossover/compression behavior, graph block boundaries, malformed buffers and the integrated full-song WAV/MIDI export. The CMake test suite also invokes the C# engine tests when the .NET 10 SDK is present.

Build and test:

```sh
dotnet build engines/Ventu.MusicEngine/Ventu.MusicEngine.csproj -c Release
dotnet run --project engines/Ventu.MusicEngine.Tests/Ventu.MusicEngine.Tests.csproj -c Release
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```
