# Offline Render and Export Quality v2

## Defaults

New VentuSample generator configurations render at **48 kHz** and write stereo **24-bit PCM** packs by default. Integer PCM export uses deterministic TPDF dither. The dither seed is derived from the project seed and export ordinal, so identical inputs produce repeatable output.

The desktop UI exposes three formats: **PCM24** (default delivery), **Float32** (headroom-preserving intermediate; dither disabled), and **PCM16** (legacy compatibility). Direct `writeWave()` calls retain their historical PCM16 default; the new default applies to generator-created packs.

The render rate remains selectable: 48 kHz is the default and 96 kHz is available for workflows that benefit from extra processing bandwidth. Raising sample rate alone does not recreate information missing from a source recording.

## Source sample reconstruction

Source chopping and semitone transposition use a 32-tap Blackman-windowed-sinc interpolator. Its low-pass cutoff follows the source-frame step, attenuating frequencies above the new Nyquist limit during downsampling or upward pitch shifts. This reduces aliasing versus linear interpolation while retaining deterministic offline rendering. Each chop is filtered independently, so adjacent slices are not blended together.

## Headroom and normalization

True-peak-aware normalization is used only when explicitly selected. It measures an inter-sample peak estimate before applying export gain. Offline mastering, DC removal, high-pass filtering and the lookahead limiter remain optional; the engine does not force loudness normalization or tone changes onto every generated sound.

Float32 preserves intermediate headroom, including values above unity. Integer PCM formats are quantized into their representable range. TPDF is applied only to PCM16/PCM24 and is reproducible from the recorded seed.

## Manifest and validation

Each pack records its sample format, bit depth, dither mode and resampler identifier in `ventusample_manifest.json`. Higher bit depth cannot recreate detail absent from the source or compensate for arrangement and mix decisions: PCM24 reduces quantization error, Float32 preserves processing headroom, and band-limited resampling avoids introducing unnecessary aliasing when pitch or playback rate changes.
