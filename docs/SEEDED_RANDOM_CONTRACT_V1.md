# Ventu MusicEngine seeded random generator v1

**Implementation:** `engines/Ventu.MusicEngine/Core/SeededRandom.cs`  
**Verification:** `engines/Ventu.MusicEngine.Tests/Program.cs`  
**Target framework:** `.NET 10`  
**Status:** deterministic C# helper with golden-vector tests.

## Scope

This page specifies the C# `SeededRandom` helper used by MusicEngine code that opts into this class. It is **not** the same algorithm as the C++ offline generator's domain-isolated `vhs-domain-mix32-mt19937-v1` streams. The latter has six stable domain tags and its own compatibility manifest; the two PRNGs must not share an algorithm/version label.

## C# algorithm

The class stores one unsigned 64-bit state.

1. Construction converts the signed 32-bit seed to its unchecked unsigned 32-bit representation.
2. Initial state is `Mix((uint)seed + 0x9E3779B97F4A7C15)`.
3. If this state equals zero, it is replaced with `0xA0761D6478BD642F`.
4. Every `NextUInt64` adds `0x9E3779B97F4A7C15` modulo 2^64, then applies the fixed Mix function:

```text
value = (value XOR (value >> 30)) * 0xBF58476D1CE4E5B9
value = (value XOR (value >> 27)) * 0x94D049BB133111EB
result = value XOR (value >> 31)
```

All arithmetic is unsigned modulo 2^64.

### Derived values

- `NextDouble` uses the high 53 bits of `NextUInt64`, multiplied by 2^-53, producing a value in [0, 1).
- `NextInt(n)` requires n > 0 and returns `NextUInt64() % (uint)n`, in [0, n).
- `Chance(p)` compares `NextDouble()` with `Math.Clamp(p, 0, 1)`.

The current `NextInt` modulo mapping has a small modulo bias when the requested bound does not divide 2^64. This v1 description records existing behavior; changing to rejection sampling would change some sequences and must be treated as an algorithm compatibility change, with a new version and golden fixtures.

## Golden vectors

The first four `NextUInt64` outputs for seed 7719 are:

| Index | Unsigned decimal output |
|---:|---:|
| 0 | 17501377749722190032 |
| 1 | 4648194029234449432 |
| 2 | 5027691043145530066 |
| 3 | 17005261043794245181 |

For seed 0, the first output is `12035550249420947055`.

## Verification

The MusicEngine test executable verifies the golden vectors, same-seed instance equivalence, unit-interval output bounds, integer exclusive bounds, one-element integer ranges, rejection of non-positive bounds and the endpoint behavior of `Chance(0)` / `Chance(1)`.

Run:

```sh
dotnet run --project engines/Ventu.MusicEngine.Tests/Ventu.MusicEngine.Tests.csproj --configuration Release
```

The broader composition and render tests additionally compare repeated song plans, event streams and same-runtime rendered sample arrays. These checks establish reproducibility on the tested runtime; they do not promise bit-identical floating-point audio across every CPU, compiler and math library.
