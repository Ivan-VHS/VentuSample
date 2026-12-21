## VentuSample audio-change packet

**Branch family:** `audio/<generator|dsp|render|meter>/<change>` / `pack/<schema>` / `plugin/<catalogue-or-lifecycle>` / `desktop/<surface>`

**Change class:** recipe/generator / DSP node / graph / plugin-preset / measurement / desktop UX / pack-export / Reaper bridge  
**Render mode:** offline only / prepared future interface (not real-time)  
**Determinism:** exact / tolerance-bounded / intentionally stochastic with recorded seed

### 1. Audible or workflow outcome
What can a user create, process, inspect or export after this change?

### 2. Signal path
- Input assets and rights/provenance:
- Recipe and seed derivation:
- Graph/node order and parameter defaults:
- Buffer/channel/sample-rate/sample-format contract:
- Resampling, clipping, quantization and dither behavior:
- Output pack/manifest/schema version:

### 3. DSP correctness and lifecycle
- [ ] Buffers, channels, rates, units and finite-value rules are explicit.
- [ ] State ownership and plugin lifecycle are safe on all supported paths.
- [ ] Failure paths preserve transactional signal/state guarantees.
- [ ] Real-time safety is not claimed for offline code.
- [ ] Reaper hand-off and Pytyliki-native boundaries are versioned.

### 4. Signal evidence
| Metric | Algorithm/standard | Rate/channels | Fixture | Tolerance | Result |
|---|---|---|---|---|---|
| RMS | | | | | |
| Peak / true peak | | | | | |
| LUFS (if applicable) | | | | | |
| Golden render | | | | | |

State alignment, windowing, gating, resampling and any allowed nondeterminism. Artistic descriptors are not measured signal properties.

### 5. Reproducibility
- [ ] Source assets and licence/provenance are pinned.
- [ ] Seed and sub-seed derivation is recorded.
- [ ] Algorithm, plugin catalogue and parameter versions are pinned.
- [ ] Golden fixtures and pack round-trip tests are updated.
- [ ] No private sample, machine-local path or hidden network dependency is introduced.

### 6. Product and delivery
Desktop/accessibility evidence, compatibility/migration, pack digest, release notes, related Reaper PR and merge order:

### 7. Verification status
Exact CMake/CTest/render commands and CI links. Separate actual measurements from pending work.
