# Rift Warden audio handoff

VentuSample is the exclusive implementation owner for sound design, DSP, mixing, sample import, realtime buffers and device output. This contribution defines only a Reaper-side event vocabulary and bounded cue envelope.

Cue events cover perfect/normal parry, phase shift, Pulse Vault hit, Warden strike/shield, overheat, victory and defeat. Sequence and tick ordering are monotonic; gain, pan, asset identity and priority are bounded. A cue is descriptive intent and does not prove an audio asset exists or an endpoint was opened.