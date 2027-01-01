# VentuSample — Product Completion Profile (2027)


> **Portfolio baseline:** [Free Toolchain and Product Quality Standard — 2027](https://github.com/Ivan-VHS/Reaper/blob/docs/free-toolchain-standard-2027/docs/FREE_TOOLCHAIN_AND_PRODUCT_QUALITY_2027.md). The shared contract owns default free toolchains, release evidence and common security gates; this profile defines the product-specific implementation.
**Product boundary:** The portfolio's dedicated native audio/sampling workstation. Audio engines, sample generation, DSP and audio-device integration belong here; keep audio modules out of unrelated repositories.

## Primary toolchain
- Core: existing C++20 architecture; use Clang/LLVM 23.1.8 and GCC for portability, MSVC/clang-cl for Windows delivery.
- Build: CMake 4.5.2 + Ninja + CTest; use CMake presets for supported host configurations.
- Desktop: retain the repository's selected native UI toolkit; do not swap UI frameworks without a measured product benefit.
- Media/audio: FFmpeg/FFprobe and the already-approved audio I/O, codec and DSP libraries recorded in third-party notices. Review every new codec/DSP dependency's redistribution license before adoption.
- QA: clang-format, clang-tidy, ASan/UBSan, TSAN for concurrency-sensitive paths, native loopback tests and bounded audio fixtures.

## Release gates
1. Build and launch the actual workstation on supported Windows and Linux hosts.
2. Test device enumeration, explicit input/output selection, device loss/reconnect and unsupported-device errors.
3. Test import, decode, timeline, takes, transport, render/export and sample-library flows with deterministic fixture audio.
4. Exercise real-time callbacks for bounded work, no unbounded allocation/locking and safe shutdown; measure callback deadlines.
5. Compare DSP outputs against golden vectors; test clipping, NaN/Inf handling, sample-rate changes and channel layouts.
6. Validate projects and presets against versioned schemas; reject oversized, truncated and corrupt media safely.
7. Produce installers/archives with dependency notices, checksums, SBOM and an installed-app smoke test.

## Acceptance evidence
Attach actual audio output or deterministic render comparisons, host/device matrix, latency measurements, workflow links and artifact digests. A UI mockup or successful static build alone does not qualify a DAW feature as finished.
