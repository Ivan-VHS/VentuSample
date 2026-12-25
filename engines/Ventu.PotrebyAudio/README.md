# Ventu.PotrebyAudio // Combat Transient Renderer

A deterministic, offline sound-effects pass for Potreby. The engine consumes a bounded event stream from the game's 60 Hz simulation clock, schedules impact transients at exact sample offsets, and exports PCM16 mono WAV plus an \`.audio.json\` manifest.

## Event contract

Supported event types mirror Potreby's C++ combat runtime: \`RoundStarted\`, \`CellStarted\`, \`AttackConnected\`, \`AttackBlocked\`, \`CounterConnected\`, \`CellFinished\` and \`RoundFinished\`. Each item carries its source \`Frame\`, \`Player\`, \`Damage\`, \`CounterDamage\` and \`Combo\` tag.

Sample alignment is calculated as \`round(frame * sampleRate / 60)\`. The renderer is deterministic for a given seed and event list. It opens no device, starts no callback and adds no real-time audio dependency to Potreby.

## Guardrails

- Sample rate: 8–192 kHz.
- At most 10,000 events over a 120-second source timeline.
- Tail: 20–2,000 ms.
- Output: PCM16 mono WAV; a JSON manifest records tags and timing policy.

## Run

From the VentuSample repository root:

~~~sh
dotnet run --project engines/Ventu.PotrebyAudio -- --self-test
dotnet run --project engines/Ventu.PotrebyAudio -- \\
  --request engines/Ventu.PotrebyAudio/examples/potreby-combat-events.json \\
  --output build/potreby-round.wav
~~~

The output is a procedural SFX pass, not a full adaptive score or a live audio-device integration.
