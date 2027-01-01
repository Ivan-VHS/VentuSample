# VentuSample: generative audio and media quality lane

This profile is centered on beat production, sample packs, stems and reusable sound material. It is designed to improve both AI-assisted creative briefs and the measurable quality of local renders.

## Build a focused brief

```bash
python media_generation/prompt_builder.py --modality audio --brief "Instrumental East Coast hip-hop beat" --style "sample-driven, warm melodic chop, hard punchy drums" --audio "92 BPM, minor key, tight kick/snare pocket, mono-compatible sub, separate drum/bass/music stems, no vocals"
python media_generation/prompt_builder.py --modality image --brief "Cohesive sample pack cover artwork"
python media_generation/prompt_builder.py --modality gif --brief "Animated looping sample-pack preview"
python media_generation/quality_gate.py
python -m unittest discover -s tests -p 'test_media_generation*.py' -v
```

## Audio production standard

- **Master:** WAV, 48 kHz, 24-bit, stereo; preserve at least 1 dB peak headroom before final delivery processing.
- **Stems:** sample-aligned WAV exports with identical start/end points; name BPM, key, role and take consistently.
- **Low end:** control sub envelope and phase; keep kick and bass readable on small speakers and mono playback.
- **Drums:** protect transient definition; avoid clipping, over-limiting and harsh top-end.
- **Samples:** track source, ownership/license, edit/chop decisions and any transformation. Do not claim clearance from an AI-generated description.
- **Loudness:** choose the target for the intended release platform; record measured integrated LUFS and true peak from a real meter. Metadata-only checks do not measure loudness.

## ChatGPT sound capability boundary (2027-01-01)

ChatGPT Work can interactively generate instrumental music, sound effects, ambience and speech. It is not exposed as a public music-generation API; standalone sung songs, lyrics and imitation of a specific artist are not supported. VentuSample remains the local production and mastering authority. Any AI audio API must be a separately configured provider adapter with explicit provenance.

Never upsample a low-resolution render and label it as improved fidelity. Quality comes from source quality, arrangement, sound selection, gain staging, mastering and verified export settings.
