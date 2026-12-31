# VentuSample Zig audio metrics

This module provides a bounded, allocation-free RMS primitive for sample windows.
The caller owns the sample buffer and output pointer; Zig does not retain either.
It does not replace the existing C++/C DSP pipeline or C# music engine.

Compiler: Zig 0.17.1 (stable). The maximum accepted window is 4,194,304 samples.
Non-finite inputs are rejected instead of contaminating downstream meters.

From this directory run `zig fmt --check build.zig src/root.zig`,
`zig build test` and `zig build`. The static library is installed under
`zig-out/lib`; include `include/ivhs_ventusample_zig.h` in a C/C++ host.
