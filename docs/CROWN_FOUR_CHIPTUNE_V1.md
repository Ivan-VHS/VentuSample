# CROWN//FOUR chiptune pack

The mini-game uses a deterministic two-bar 112 BPM arcade loop authored in code.
The pack is 22.05 kHz stereo and uses square-wave lead, triangle bass, a short
synthesized kick and deterministic noise snare. It contains no borrowed samples,
network assets or random seed dependency.

The rendering API writes a bounded caller-owned float-stereo buffer. It rejects
unsupported rates and insufficient capacity without partially writing output.
The game remains responsible for cue timing; move, check, mate and error are
separate short event cues in DAK's optional desktop presentation layer.

Run the existing game-audio runtime tests and the dedicated
`ventusample-crown-four-theme` CTest target.
