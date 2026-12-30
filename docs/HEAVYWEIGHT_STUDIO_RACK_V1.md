# Neo-Dipset Heavyweight Studio Rack v1

**Format:** executable Ventu Audio Script (.vas)  
**Path:** examples/audio-scripts/neo-dipset-heavyweight.vas  
**Engine:** Ventu unified offline workstation processor chain

## Signal order

1. Quark Confiner — restrained low-frequency focus.
2. Strange Quark — harmonic body at a conservative wet blend.
3. Pion Punch — transient contour before saturation.
4. Tape Saturator Pro — low wet mix for density without forcing sample-peak clipping.
5. Live Humanizer Microswing — light offline timing/texture variation.
6. Charm Exciter — restrained upper-detail recovery.
7. Coherence Meter — measurement only.

This rack deliberately avoids the “everything at 100%” trap. Extra loudness is not extra audio quality: the aim is a solid centre, audible transients, controlled harmonics, useful upper detail and a stereo image that survives mono playback.

## Recommended render/export path

- Start from the original source or an unprocessed generated variation; do not destructively overwrite the only source.
- Render the rack offline at the project sample rate. Keep the generator seed fixed when comparing versions.
- Run Ventu Sound Completion analysis and inspect the reported low/mid/high balance, stereo phase, integrated loudness and estimated true peak.
- Apply Sound Completion only after reviewing its plan. It works on a private buffer copy and commits only after successful processing.
- For delivery, enable the separate offline Mastering stage and retain a true-peak ceiling with headroom (the existing mastering API defaults to -1.0 dBTP). Its interpolated true-peak result is an estimate, not a compliance certificate.
- Export Float32 for further production. Use PCM24 for loss-conscious delivery; PCM16 should use the existing TPDF dither path when quantizing.

## What the preset does not claim

The VAS rack is an offline DSP chain. It does not run neural inference, access the live device callback, load third-party VST3 binaries or perform final mastering by itself. The Reaper Generation Copilot is a separate local policy/learning module; it returns reviewed control suggestions and does not process audio samples.

For live recording/playback, use the standalone DAW device/transport graph. The optional VST3 adapter currently hosts user-selected mono/stereo Float32 audio effects only. VST3 instruments/MIDI event processing, automatic plug-in delay compensation, vendor editor embedding, persistent plug-in state, multi-bus/sidechain layouts and crash recovery remain separate engineering gaps.
