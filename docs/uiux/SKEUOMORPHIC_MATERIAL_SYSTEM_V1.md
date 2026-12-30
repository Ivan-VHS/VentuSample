# VentuSample — CrateGraph Skeuomorphic Material System v1

**Status:** implemented presentation layer for the existing Qt 6 workstation. This document describes visual treatment, not new audio capabilities.

## Identity and palette

The workstation uses a tactile sampler / mastering-console language under the CrateGraph identity. The exact product palette is:

| Token | Value | Role |
|---|---|---|
| Coffee Bean | #200C0C | Warm dark instrument surface |
| Lobster Pink | #E95D5B | Primary action and signal accent |
| Black | #0A0809 | Recessed wells and deep chassis |
| Night Bordeaux | #560E11 | Selected / engraved section tone |
| Graphite | #443D3E | Metal edge, border and panel structure |

Text and supporting semantic tones are derived to maintain readable contrast. Audio-domain data colors are not recolored by the brand chrome.

## Material language

- **Chassis:** a deep black-to-coffee faceplate with a quiet top highlight and restrained edge contrast.
- **Machined panels:** grouped settings use stacked vertical gradients, a brighter upper edge, a darker lower edge and a narrow signal-colored rail.
- **Recessed controls:** text fields, selectors and numeric entries use inset shading, dark wells and a crisp inner edge.
- **Raised controls:** buttons use a metal-like highlight and lower shadow edge. Hover brightens the rim; pressed state reverses the bevel and shifts the content.
- **Fader geometry:** sliders use a recessed rail, illuminated active track and a bevelled thumb with a visible hover / pressed state.
- **Signal lamps:** status and BPM labels use a lens-like radial or vertical gradient, with text retained so status is never conveyed by color alone.
- **Instrument readouts:** numeric inputs, progress and status retain their real values and units; the visual language references panel instrumentation without claiming a literal VFD or analogue meter.
- **Section engraving:** group-box headings and tabs establish a visible instrument hierarchy with compact rules and rails.

All material treatments are painted by Qt style sheets on existing native widgets. No perpetual decorative animation, image texture, blur or custom GPU effect is required.

## Mapping to the current application

| Existing surface | Treatment |
|---|---|
| Main window / central chassis | Dark layered faceplate |
| Sound profile and grid cards | Machined, bevelled section panels |
| BPM, bars, variations, seed and other numeric entries | Recessed numeric wells with retained units |
| Genre, target, key, scale, sampler, timbre and rate selectors | Recessed selector body and raised drop-down cap |
| Swing, density, grit, saturation, stereo and filter sliders | Fader-style rail and metal thumb |
| Generate and file actions | Raised mechanical controls with distinct primary action |
| Generation progress | Recessed channel with illuminated progress segment |
| Local/offline and BPM state labels | Instrument-style signal lamps with text |
| Tabs, menu bar, status bar and scrollbars | Matching chassis and bevel language |

The existing controls remain the single source of interaction and truth. No control was added that pretends to process audio when it does not.

## Explicitly deferred from the 50-point reference

The present desktop does not expose a sample waveform editor, cut/slice timeline, physical-style pad bank, tape transport, patch-cable graph, jog wheel, analogue VU meter or physical audio connector panel. Those motifs are not simulated as functional controls in this change. They belong with corresponding implemented product surfaces and must be wired to real domain state before appearing as interactive features.

The current renderer remains deterministic and offline. This theme does not add real-time playback, recording, hardware drivers, VST/AU hosting, network services or background capture.

## Interaction and accessibility

- Standard Qt widgets and their keyboard behavior are preserved.
- Existing accessible names, descriptions, shortcuts, font scaling and scrolling remain intact.
- Focus has an explicit high-contrast border distinct from hover.
- Disabled controls remain visibly disabled.
- Reduced Motion and Eco settings continue to govern existing motion; the material style uses no continuous animation.
- The brand treatment is separate from audio measurements and DSP semantics.

## Verification boundary

The palette contract is covered by tests in tests/test_ui_materials.cpp. The current execution environment did not expose Qt 6 Widgets, so native Windows / HiDPI rendering must still be confirmed by the repository CI and a target-machine smoke test.
