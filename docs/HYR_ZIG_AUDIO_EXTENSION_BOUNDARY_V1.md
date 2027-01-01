# HYR ↔ VentuSample Zig audio extension boundary

**Task:** `2027-01-01-hyr-zig-native-profile`  
**Owner role:** VentuSample — exclusive owner of audio, DSP, samples and audio-device work.

## Ownership

HYR remains audio-free. VentuSample may use Zig for bounded native DSP kernels, offline sample transforms or native utility tools where Zig improves predictable memory and build behavior. The game engine sends semantic event identifiers and timing metadata only; it does not own audio buffers, device callbacks, DSP graphs or sample libraries.

## Contract

- Audio assets and DSP implementation remain VentuSample-owned.
- Cross-project calls use versioned C ABI records with explicit buffer length, sample format, channel count and frame count.
- A buffer is borrowed only for the documented call duration; no hidden ownership transfer.
- Real-time callbacks must not allocate, block on I/O, or invoke unbounded work.
- Offline rendering may allocate, but must be deterministic for a fixed source, parameter set and toolchain.
- Python is not a required build/runtime dependency for the HopeYouRise bundle; VentuSample's independent workflows retain their own declared requirements.

## Verification

Any Zig DSP kernel requires reference vectors, boundary-size tests, clipping/overflow tests, deterministic render hashes and a target-specific performance measurement. This contract does not claim that an audio kernel has been ported in this task.

## Combat-event cue handoff

The expanded HYR combat primitive can emit immutable event records for confirmed hit, guard/block, clash and KO outcomes. A consuming game may map those committed events to stable semantic cue IDs such as `combat.hit.confirmed`, `combat.block.confirmed`, `combat.clash.confirmed` and `round.fighter.ko`.

The cue event must carry the authoritative simulation tick, source/target fighter IDs and sequence. VentuSample still owns cue-to-asset mapping, synthesis/DSP, mixing, offline rendering and device output. Do not place an audio mixer or device callback inside the HYR C17 runtime; missing cues and queue overflow must never block or mutate simulation.
