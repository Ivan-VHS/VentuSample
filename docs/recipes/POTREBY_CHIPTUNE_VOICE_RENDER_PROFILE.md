# Potreby chiptune voice render profile

This is the portfolio audio-authoring recipe for creating the two offline voice registers supplied to Potreby. The game consumes rendered OGG phrases; it does not perform pitch shifting or bit-crushing during combat.

## Signal chain

1. Downmix each source to mono before processing.
2. Band-limit the voice with a 95 Hz high-pass and a 7.6 kHz low-pass.
3. Render a lower preset at -3 semitones and a higher preset at +4 semitones with tempo and formants preserved.
4. Apply light compression (threshold -21 dB, ratio 2.2:1, 6 ms attack, 110 ms release).
5. Blend a 9-bit sample-crusher texture at 0.32 wet mix, with anti-aliasing.
6. Normalize toward -18 LUFS with -2 dBTP ceiling.
7. Duplicate the mono signal into left and right channels. Do not widen or pan.

## Potreby delivery target

48 kHz, two-channel OGG Vorbis. Both channels must decode to identical samples. Phrase files are short, pause-detected edits from all six source recordings. The current package contains 67 clips per pitch profile.

“Male” and “female” remain asset-bank labels for low/high pitch presets. The renderer must not claim to determine speaker gender.
