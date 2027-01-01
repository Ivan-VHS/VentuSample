# VentuSample — Native Visual Concepts 2027

This folder contains editable vector concept graphics and the semantic presentation profile for the native application family.

## Files

- [ventusample-native-concept.svg](./ventusample-native-concept.svg) — primary native desktop/workbench visual.
- [ventusample-application-atlas.svg](./ventusample-application-atlas.svg) — individual app and window-surface concepts.
- [ventusample-native-concept.tokens.json](./ventusample-native-concept.tokens.json) — palette, spacing, geometry, typography and accessibility profile.

## Application surfaces covered

- Session
- Track Editor
- Chop Desk
- Pocket Editor
- Tone Lab
- Export
- Generator Profile
- Rhythm & Texture
- Processing Rack
- Arrangement / Waveform
- Track / Take
- Comp Editor
- Mixer / Master

## 16:9 desktop contract

The desktop target is **1600 × 900**, with supported scaled canvases at **1280 × 720** and **1920 × 1080**. The generator is divided into five compact workspaces—Profile, Rhythm, Process, Chop / Source, and Render / Print—instead of one tall form. The DAW keeps transport, device selection, arrangement, take selection, comp controls, mixer and master status inside the same 16:9 working area.

The arrangement overview draws waveform peaks from the active take's PCM samples. It is a read-only overview; clip and take selection remains in the Track / Take surface. The overview does not substitute simulated waveforms or fictional device telemetry.

All panels use compact 8 px spacing, consistent control heights, and opaque content surfaces. Any overflow stays inside the relevant workspace rather than expanding the whole screen vertically.

## Native integration direction

Native workstation and Android surfaces with shared session, track and device concepts.

The SVG files are high-fidelity visual specifications, not a claim that the corresponding native runtime screens have already been implemented. Connect each surface to the existing repository contracts, state models and capability boundaries before enabling actions. Values labelled as preview or concept must not be represented as live telemetry or evidence.

## Figma references

- https://www.figma.com/design/eVrKE5zXo7xUqgss6bQ5Ub/Reaper-Ecosystem---Application-Windows-2026
- https://www.figma.com/design/VEB2C0YtVYwtbdRxY677D0/Mora-OS-native

The accessible Figma references were used to establish layout and visual direction. The connected Figma MCP Starter workspace enforced a tool-call limit during this operation, so this package is a curated visual adaptation of the accessible references, **not a complete export of every layer in every supplied Figma file**. Unmapped references remain unimported.

## Design and asset policy

- Preserve the repository's existing product palette and platform implementation.
- Use repository-owned or properly licensed artwork only.
- Keep status readable without color alone; retain keyboard focus and reduced-motion alternatives.
- Do not move domain logic, authorization or evidence generation into decorative UI components.
