# VentuSample soundtrack adapter

VentuSample remains the only audio/DSP owner in this federation. FrameForge exports silent PNG sequences or MP4 video; it does not record audio devices, host plugins, implement another mixer or generate music.

A later offline mux adapter may take an explicitly exported stereo WAV from VentuSample and combine it with the FrameForge video at a declared sample rate, frame rate, start offset and duration. The adapter must report audio trim/pad behavior and preserve the original WAV. CINEFORGE continues to generate deterministic sound-family packs; it is not a video renderer or a sound-separation system.

V1 does not claim soundtrack muxing is implemented. The current hand-off is a silent video file plus a user-selected VentuSample WAV asset.
