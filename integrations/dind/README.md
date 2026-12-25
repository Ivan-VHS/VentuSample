# VentuSample × DIND Motion Studio — final audio hand-off

**Status:** versioned contract plus a small, tested WAV sidecar exporter. No live project-session bridge is claimed.

VentuSample retains all audio generation, DSP, mixing and mastering ownership. DIND receives only a final approved audio file for an animation/video project and muxes it during video delivery.

## Prepare a hand-off

From the VentuSample repository root:

```sh
python integrations/dind/export_audio_handoff.py path/to/final-master.wav --asset-root path/to/project/assets/audio
```

The script writes a sibling `.dind-audio-handoff.json` sidecar containing a project-relative path, SHA-256, size, PCM encoding, sample rate, channel count, frame count and duration. It does not open audio devices, modify the audio or launch a DSP process.

Supported sidecar validation: uncompressed PCM WAV, mono/stereo, 44.1/48/96 kHz, 16/24/32-bit. DIND can also manually import other supported media formats, but this metadata exporter does not inspect FLAC or AIFF.

Recommended master: stereo PCM24, 48 kHz WAV.

## Ownership and security

- VentuSample: sample creation, synthesis, DSP, arrangement, mixing and final master.
- DIND: explicit user import and video mux only.
- No automatic audio regeneration, device capture or hidden background recording.
- The asset must remain under the selected asset root; sidecars contain relative paths rather than arbitrary absolute source paths.

Tests: `python -m unittest discover -s integrations/dind/tests -v`.
