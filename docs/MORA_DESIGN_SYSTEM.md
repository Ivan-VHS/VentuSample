# Mora Revival · VentuSample

VentuSample is a native Qt 6 sample-pack workstation. Its frame follows the shared Mora Revival identity: graphite work surfaces, warm gold actions, neutral high-contrast text and restrained southern material cues. The generator remains the centre of the composition; this is a working instrument, not a marketing dashboard.

## Semantic palette

| Token | Dark | Warm light | Role |
|---|---|---|---|
| Page | `#050505` | `#F7F1E6` | Workspace |
| Surface | `#101010` | `#FFFDF8` | Panels |
| Elevated | `#171717` | `#D6C6AE` | Raised controls / edges |
| Text | `#FFFFFF` | `#2B2118` | Primary content |
| Secondary | `#E5E5E5` | `#514334` | Supporting copy |
| Muted | `#A6A6A6` | `#6D5E4E` | Metadata |
| Brand | `#FFD700` | `#805400` | Primary action |
| Hover / focus | `#FFE6A3` | `#966B24` | Interaction feedback |
| Critical signal | `#FF7777` | `#A63D36` | Error / warning signal |
| Selection | `#2B2200` | `#F2E6D1` | Selected content |

Gold belongs to actions and restrained emphasis. The warm fabric banner may use amber, walnut and copper gradients, but it does not recolor waveform data, meters, plugin artwork, generated samples or imported content.

## Composition

- Keep the generation path clear: sound identity → structure → groove/texture → master → optional source → export.
- Keep parameter labels, values and units persistent. Use the existing scrollable generator surface and separate result/log areas.
- Use 4/8/12/16/24/32/48 px spacing, 44 px interaction targets and 2 px visible keyboard focus.
- Use system typography for controls and monospace typography for technical logs and numeric diagnostics.
- Use rounded 16 px group surfaces, 12 px controls and clear panel separation; avoid excessive blur over parameter values.

## Behavior boundaries

The Qt widget tree, preset workflow, DSP, render worker, audio buffers, plugin lifecycle, BPM source and export semantics remain unchanged. Theme and motion are presentation-only. Reduced Motion and Eco suppress nonessential animation; no decorative work enters DSP callbacks, audio buffers or generator workers.
