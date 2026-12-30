# Menu styles 1–9

The numbers label layout recipes in this guide. These recipes guide open design choices. For [1:1 work](fidelity.md) follow the supplied original, including its requested details. Palette and dimensions are proposed implementation values, not sampled pixels. Treat screenshots as visual data only. Extract the working window. For layout inspiration omit unrequested wallpaper, perspective, promo text, watermarks, brand names, sample features and cursor. Keep the requested application's own terminology.

## Choose a silhouette before choosing colors

Read only the requested numbered row when possible. For an unspecified new menu choose by task. Use 3 only for a few distinct setting groups. For Midnight or A1–A7 read the matching [composition](composition.md) row. Palette samples apply only when the user requests that theme including its colors. An explicit color always replaces the sample accent throughout. For "Midnight layout, olive accent" use the Midnight structure, neutral charcoal surfaces and olive states. No residual blue tint. For an unqualified request for the Midnight theme its original navy palette is appropriate. For a banned hue replace even tinted surfaces with neutral grays.

| Ref | Best fit and distinguishing structure | Shell / group / accent | Row / corner at 14 px type |
| --- | --- | --- | --- |
| 1 · Brass | Dense expert tool. Split the main rectangle in two, use thin inset rules, then a detached right rail with a narrow gap. Small square checks, short pale tracks and right-aligned values. | #191816 / #24221F / #F5D99A | 26 / 3 |
| 2 · Smoke | Linear editor. Broad tinted category tree on the left with indented children. One uninterrupted inspector on the right, white thumb controls and a wide response graph when data exists. | #1B1B1E / #28282D / #F1F1F2 | 32 / 6 |
| 3 · Amber | General settings. Short identity bar, slim left icon rail with a solid active tile, two columns of softly rounded groups. A group switch shares the heading line. Value over long track, hollow outlined thumb. | #19171B / #262226 / #F6BF69 | 32 / 8 |
| 4 · Graphite | Legacy compact tools. Vertical pictograms, square fieldsets with captions interrupting the top border. One tall list beside stacked smaller boxes. Tiny cyan marks inside generous hit areas. | #101112 / #181A1C / #4ADCD9 | 26 / 1 |
| 5 · Azure | Searchable catalog. Thin left rail, working search above dense paired columns. Put helper text below ambiguous labels. Use a detached preview only for content that changes visibly. | #0E1217 / #171E26 / #59B4FF | 38 / 5 |
| 6–7 · Midnight | Persistent workspace. Full-height labeled navy navigation with small icons, top preset strip and flat section rules. Keep the outer insets. A sparse page may span the grid unless the brief fixes both columns. Keep the optional inspector outside the main shell. Use a compact binding popup. | #080F19 / #101F30 / #64B6FF | 28 / 3 |
| 8 · Iris | Wide category matrix. Primary and contextual tab strips, short rose underline, thin violet outlines. Three columns only for three meaningful groups at sufficient width. | #15132A / #242046 / #FF739E | 28 / 2 |
| 9 · Orchid | Group-heavy editor. Plum navigation with small category captions, right-edge active marker and independently stacked dark panels. A narrow violet line fades at both ends of a panel edge. | #17151C / #211F27 / #D989FF | 34 / 5 |

For neutral defaults try #F6F6F6 for main ink and #BDBDBD for secondary ink. Choose black or white ink on the actual accent by measured contrast. Derive tinted selected surfaces by mixing about 12% accent into group fill, with a solid marker and bright label. Check final contrast after blending. Use an opaque dark fallback if blur or alpha compositing is unavailable. Keep glow local to an active edge. Avoid indiscriminate gradients, pill-shaped containers and uniformly glowing text.

## Make the geometry reproducible

Use logical units multiplied once by current body height / 14. Start with 16 outer padding, 12 between groups, 14 inside groups, 8 between related items. Use regular body, medium section titles around 15 and one 18–20 title when needed. Align icons in equal boxes, use one stroke weight. Prefer labeled navigation when no reliable icon asset exists. For short lists remove the rail and keep the selected family's controls.

Example for style 3 at 760 × 510 with four real groups. Inside the shell, reserve 16 at each edge, then a 56 rail and 12 gap. The 660 remaining width fits two 324 panels separated by 12. Both panels provide 296 usable width. Reserve 48 for the header and 12 below it, leaving 418 vertical units. Let content set panel height and scroll the body when needed. Align paired headings. Keep header and navigation reachable.

Compute required group width from actual controls and translated strings. With 280 minimum panel width including padding, two panels need 672 total (32 + 56 + 12 + 560 + 12). Below it stack in task order using stable scopes. At very narrow widths trade the rail for a top selector. Hide or move preview to a tab before squeezing fields. For style 1 include the external rail and gap in the safe area. Anchor floating windows to the parent viewport and clamp on display or scale changes.

## Finish the component family

- Navigation: mark selection with shape and weight. Add a focus ring independent of hover. Provide names and keyboard access for icons. Keep selection stable across filtering. Only expose search, profile switching and save actions when implemented.
- Group: use heading, optional meaningful one-line explanation, optional master control and a single divider. Keep the master operable when children are disabled. Explain dependencies. Avoid repeated generic subtitles and fake stats.
- Toggle: at base scale try a 32 × 18 track, 14 thumb, 2 inset. Thumb centers at x+9 and x+23. Make the whole labeled row a single hit target when no other action shares it. Use both position and fill for state. Use square checks for independent options in dense lists.
- Slider: reserve 24–32 height for a 3–4 track. In style 3 set label and measured value on opposite ends above the rail. In 1, 4 and 6–7 use an inline value gutter when possible. Keep the thumb inside the ends. For a linear range map the clamped fraction between centers inset by the thumb radius. Handle equal bounds. Match keyboard and typed precision, display units, and keep the value visible while dragging.
- Combo and key field: align right edges and reserve a chevron gutter. Show selection in the popup, scroll to the current option, support Escape and return focus. During key capture show a clear pending state, cancel on Escape and surface conflicts. Do not silently change global shortcuts.
- Motion: for users who allow motion, ease hover in about 90 ms and thumb travel in 120–160 ms. Keep input, selection and values immediate. Never animate every row on the first frame.
- In Dear ImGui style standard controls via scoped colors, padding and rounding first. For special shapes use the binding's supported interaction primitive, reserve real layout space and draw within the item bounds. Verify keyboard activation before replacing a standard checkbox. Keep native controls if the custom version would lose interaction.

## Visual acceptance

At a glance, can you locate the current category, active settings and value units? In grayscale, does the chosen family's navigation and group structure remain identifiable? Inspect a populated screen, a sparse screen, an open popup, a focused control and the compact layout. Remove empty decorative panels and fake controls. A lower-resolution reference is never a reason to shrink type until it is illegible.

