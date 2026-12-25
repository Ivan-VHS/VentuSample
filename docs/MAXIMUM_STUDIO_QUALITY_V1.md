# VentuSample Maximum Studio Quality v1

## Render and finishing chain

The profile is deterministic and uses the native offline generator. It does not run DSP on the device callback.

1. Render the musical material using the existing genre, sampler, synthesis, sequencing, stochastic-routing and seed-domain infrastructure.
2. Apply Living Audio Enhancer at 4x oversampling with restrained warmth (32%), transient punch (34%), width (20%) and de-harsh (22%). The profile sets its noise injection to zero so the master does not acquire random hiss.
3. Remove DC and run the linked mastering chain.
4. Measure integrated loudness with VentuSample's ITU-R BS.1770-5 analyzer. For clips with a valid 400 ms gating window, apply gain toward -11 LUFS, bounded to +9 dB gain or -12 dB cut.
5. Limit inter-sample peaks with the existing linked lookahead limiter using 8x oversampled peak estimation and a -1 dBTP ceiling. Peak safety takes precedence over the loudness target.
6. Write integer PCM24 WAV with deterministic TPDF dither.
7. Run the read-only Sample Quality Gate on the finished float master and attach the score, grade, and issue count to the pack manifest.

The LUFS target is a ceiling on the gain decision, not a guarantee that every material will land exactly at -11 LUFS. Very transient-heavy or already loud material can be limited below that target. One-shots and short clips without a complete 400 ms block skip integrated-LUFS normalization; they still receive peak-safe mastering. The technical score measures signal integrity, not musical taste.

The C++ generation API keeps the profile opt-in by default. The desktop UI enables it for a new settings profile and saves the choice; users can switch it off to retain the manual PCM16 path. Existing presets are backward-compatible: a missing profile flag means off.

## Cross-repository ownership and reuse

- **VentuSample** owns the renderer, synthesis, offline DSP, loudness analysis, mastering, quality gate, pack manifest, MIDI and WAV export.
- **Pytyliki** contributes its C11 DSP implementation already vendored under `src/compat/pytyliki-dsp`. VentuSample builds and tests that compatibility library; this change does not fork another copy.
- **Reaper** owns language-level contracts and orchestration. Its VentuSample contract validates bounded offline audio requests. The Reaper bridge remains optional and outside audio callbacks; it does not become the PCM renderer.
- **DAK** owns the bounded user-space audio-provider route and the device/driver ABI. Its VentuSample adapter publishes generation-bound preview buffers; hardware access stays behind DAK. The mastering pipeline does not issue kernel or driver operations.
- **SAM** currently provides a versioned contract for deterministic offline neural audio jobs at 48/96 kHz and PCM24/Float32. The repository contract is not pretrained model weights, so this release does not claim neural synthesis or use an unavailable model.
- **OPlague** provides read-only project inspection, plugin metadata, test discovery and contract checking. Its catalog explicitly is not execution authority; it is not loaded as a DSP plugin host.
- **Potreby** provides a source-audio inventory. Its records mark recordings as user-supplied with rights placement not inferred. Those files are not silently mixed into newly generated packs.
- **Kaskad** and **Kungen** have no compatible audio-rendering runtime contract in the inspected repository state, so their unrelated capabilities are not forced into the PCM chain.

## Safety and repeatability

All enhancement seeds derive from the generation seed and the existing AudioEnhancement seed domain. TPDF dither uses the deterministic Noise seed domain and is recorded in the manifest. No unknown third-party plugin is loaded, no external audio is uploaded, and no user source recording is used unless selected in the UI.