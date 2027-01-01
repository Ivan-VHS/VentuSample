# Heavyweight East Coast / Soul Sample Bus

This preset is a bounded **offline DSP chain** for an existing mono/stereo sample or rendered stem. It uses the mixed-engine Ventu catalogue in this order:

1. `quantum:pion-punch` — transient weight.
2. `quantum:strange-quark` — restrained upper-partial saturation.
3. `suite:tape-saturator-pro` — multiband tape coloration.
4. `suite:glue-bus-titan` — linked-stereo glue.
5. `humanizer:microswing` — micro-timing feel where the input carries supported event metadata.

The chain does not synthesize a complete song by itself, train a model, load a VST3 binary, or run in an audio callback. It must be compiled with `compileAudioScript()` and executed with `executeUnifiedAudioScript()` using the offline Ventu Audio Workstation route.

For loudness safety, keep the existing opt-in mastering stage as the final stage and validate the finished render with the read-only sample-quality gate. Do not compensate for weak source material by driving saturation or the limiter into clipping.
