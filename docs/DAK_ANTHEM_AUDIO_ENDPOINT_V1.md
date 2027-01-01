# DAK Anthem — Audio Endpoint Contract v1

**Owner:** VentuSample owns audio/DSP implementation, routing policy, buffering strategy, media import and creative audio workflows. DAK Anthem owns permissioned endpoint discovery, lifecycle notifications and the hardware-provider boundary.

Anthem should expose a stable, versioned audio service contract for built-in speakers, wired/Bluetooth headsets, microphones, USB audio and other qualified endpoints. Device-specific availability is capability-driven; the OS must not advertise an endpoint that has not been enumerated by its platform provider.

## Endpoint descriptor

A descriptor identifies a stable non-personal endpoint ID, direction, supported sample formats, sample rates, channel layouts, minimum/maximum period frames, latency range and clock domain. It records whether the endpoint is available, permission-gated or temporarily unavailable.

## Runtime behavior

- Applications request microphone/capture permission separately from playback.
- Focus and route changes are delivered as explicit lifecycle events.
- Suspend/resume, call interruption, Bluetooth disconnect and endpoint removal invalidate stale handles safely.
- Audio callbacks are deadline-sensitive; UI work, disk I/O and package operations stay off the real-time audio path.
- Buffer sizes are bounded and formats are negotiated, never guessed.
- This contract describes capabilities; it does not prescribe DSP algorithms or move the audio engine into the OS repository.

The first adapter is a host-side interface definition. No real driver, low-latency guarantee or universal codec support is claimed by this document.
