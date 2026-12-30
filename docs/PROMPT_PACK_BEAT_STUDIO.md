# Prompt / Pack / Beat Studio

Native Qt workflow for composing a production prompt, generating a Sample Pack and rendering complete beats in one offline export.

## Workflow
- Edit concept, mood, sample palette, drum pocket, bass character and arrangement.
- Tune energy, swing, grit and transient punch. These controls map to density, groove, saturation/vinyl sampler, transient shaping and snare placement.
- Edit and copy the positive/negative prompts. The prompt and recipe are saved into the output pack.
- Render complete arranged WAV beats, Drums/Bass/Melody stems, MIDI, eight one-shot categories and optional CINEFORGE SFX.

## Output layout
```text
<pack>_seed_<seed>/
  Music/Music_01.wav
  Music/Music_01.mid
  Stems/Drums_01.wav
  Stems/Bass_01.wav
  Stems/Melody_01.wav
  OneShots/kick_01.wav
  SoundFX/                 # optional
  Prompts/positive_prompt.txt
  Prompts/negative_prompt.txt
  creative_pack.json
```

Each Music_XX.wav is a complete beat for the chosen bar count. Existing no-overwrite and 512 MiB guards remain active.

## Renderer boundary
The renderer is a deterministic local procedural composer and DSP pipeline. Prompt generation is a transparent structured recipe-to-parameter mapping, not a cloud call or pretrained text-to-audio model. The prompt may be copied into an external generator.
