# Art direction by working context

Start from the actual data. A user scanning 200 events needs stable columns. A user adjusting one parameter while watching a waveform needs a large preview. A small transient menu needs a short path back to the canvas. Choose the most useful comparison and put its two sides close together.

## Three original studies

Use these compositions selectively. Ignore sample hues unless explicitly requested. Preserve the user's palette across all states. Colors in each row are opaque sRGB hex, ordered as canvas / surface / ink / secondary ink / accent / ink on accent.

| Context | Palette | Composition and gesture |
| --- | --- | --- |
| Signal monitor | #10171C / #1A252C / #EDF6F7 / #A9BCC5 / #5EE0BB / #0B241E | Shared time axis across stacked traces. Lock the value gutter, align decimals, show a cursor readout and a labeled Freeze action. Collapse secondary traces to summaries before shrinking the selected trace. |
| Paper atlas | #F0EDE6 / #FFFCF5 / #252922 / #5B6257 / #8F3626 / #FFF9EF | Light, spacious asset contact sheet with a typographic section index. Selection opens a side inspector. At narrow widths replace the sheet with details and a Back action, restoring scroll and selection. |
| Night mixer | #191621 / #282234 / #FAF5FF / #C6B9D7 / #FFB461 / #291B12 | Repeated vertical strips with aligned scales, peak marks and a pinned master. Drag for coarse adjustment, expose a numeric edit for precision. On small screens show one selected bus and a channel picker. |

Example transformation for the same EQ settings. In a studio editor anchor the response curve above aligned frequency, gain and Q fields with one selected band. In a session overlay expose a single band selector, large gain readout, step controls and bypass. Retain the same model. Keep secondary parameters reachable in a details view. If the curve cannot be computed, omit it or clearly mark an illustrative mockup.

## Translate the composition into dimensions

- Use the actual scaled font height H. A possible rhythm is a quarter H for a fine gap, half H between related controls and one H between sections. Align baselines using frame padding. Reserve stronger type or more whitespace for a real change in hierarchy. Use tabular digits where present, or align measured values against a shared right edge.
- Measure the widest relevant localized label L, longest formatted value V (include sign and units), minimum usable editor E and gap G. In a content region W after padding, use a single row if W >= L + E + V + 2G. Otherwise put label and value above a full-width editor. If L + G + V exceeds W, wrap the label separately. Do not count V twice when the editor includes its value.
- Example in logical pixels with L=148, E=160, V=74, G=8. At 398 the row fits exactly. At 397 stack. Keep the same item ID through the transition. Reserve scrollbar space consistently if wrapping makes the scrollbar appear and disappear.
- For a grid use max(1, floor((W + G) / (minimumTileWidth + G))) columns. Distribute remainder across columns, round boundaries from common coordinates. Reflow into a list if a thumbnail obscures the identifying text.
- A border, a change in fill or a gap can each group content. Remove redundant boundaries first. Check that the selected object and editable area still stand out with all accent colors removed.

## Resolve interaction states

Give hover a subtle surface shift, press a firmer edge, selection a persistent mark plus text or shape, keyboard focus an independent outline visible over selection. Disabled controls explain their prerequisite nearby. Show invalid edits beside the field and retain the draft. Reserve destructive color for destructive intent. Label status changes in text. Keep value changes immediate, including under reduced motion.

Check actual composited foreground and background. Aim for at least 4.5:1 for ordinary text and 3:1 for essential control boundaries and focus indicators against adjacent colors. Include hover, active, selected, plot overlays and accent fills. Over variable imagery use a sufficiently opaque backing. These are engineering targets informed by [WCAG text contrast](https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html) and [non-text contrast](https://www.w3.org/WAI/WCAG22/Understanding/non-text-contrast.html), not an accessibility certification.

For optional transitions, store only the visual interpolation per stable key. With time in seconds use a = 1 - exp(-dt / tau), then current += (target - current) * a. At tau=0.06 about 95% of the transition completes in 180 ms. Snap when motion is disabled. Skip animation on initial appearance unless intentional. Avoid moving the hit target while it is being dragged.
