# UI/UX 2026 — VentuSample convergence

**Product:** VentuSample · **Shell:** Qt 6 Widgets · **Visual system:** Mora Revival

VentuSample is an operational audio workstation. The interface should feel modern, powerful and tactile while keeping the generator sequence and numeric parameters immediately understandable. Graphite is the dark work surface, warm paper is the optional light surface, gold is the primary action, and copper/walnut texture is limited to the decorative banner.

## Semantic palette

| Token | Dark | Warm light | Role |
|---|---|---|---|
| bg | #050505 | #F7F1E6 | Workspace |
| surface | #101010 | #FFFDF8 | Panels / editors |
| ink | #FFFFFF | #2B2118 | Primary text |
| secondary | #E5E5E5 | #514334 | Supporting text |
| muted | #A6A6A6 | #6D5E4E | Metadata |
| accent | #FFD700 | #805400 | Primary action |
| accent hover | #FFE6A3 | #966B24 | Hover |
| signal | #FF7777 | #A63D36 | Semantic signal |
| selection | #2B2200 | #F2E6D1 | Selected content |

Do not recolor waveform data, meters, plugin artwork, sample content or exported audio to match shell tokens.

## Hierarchy and density

- Follow sound identity → structure → groove/texture → master → optional source → export.
- Keep the generator scrollable. Separate files/results and logs from parameter controls.
- Use a 4 px base spacing rhythm and 4/8/12/16/24/32/48 px scale.
- Prefer 44 px action targets and 44 px fields where Qt controls allow; keep accessible names and explicit units on sliders and parameter controls.
- Show busy, complete and error states in text as well as visual styling. Prevent duplicate render actions.

## Accessibility and motion

Maintain keyboard traversal, visible focus, native text scaling and device-independent sizing. Target 4.5:1 normal-text contrast, 3:1 focus contrast and 7:1 primary copy where practical. Reduced Motion and Eco suspend the beat indicator and override Expressive Motion. Supported GUI transitions remain bounded by 80–140 ms feedback, 160–240 ms pane changes and 260–380 ms context changes.

## Product-specific boundaries

The existing Qt widget tree, preset flow, DSP execution, audio buffers, render worker, plugin manager and BPM source remain untouched. Animations stay on the GUI thread and never enter DSP callbacks or generation workers. Native display review and 100–200% scaling checks remain release acceptance items; this document does not claim that manual review has already passed.
