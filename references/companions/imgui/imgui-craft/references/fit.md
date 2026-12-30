# Geometry triage

## Which layer is wrong?

Compare the affected row with one correct sibling. Capture only that region if possible. Trace parent content → column → item → text line. Use the same coordinate system throughout. In Dear ImGui, layout positions can be window-local while draw lists and item rectangles use screen coordinates. Sample the item rectangle immediately after submission. A composite item can include its external label. Use the actual frame bounds for centering inside the frame.

- All rows shifted equally? Check parent padding, scroll origin, sidebar reservation and double DPI scaling. Leave child offsets alone.
- One column drifts? Check shared column boundaries, available width after scrollbar and accumulated rounding. Avoid moving the entire window.
- Only text drifts? Inspect font, measured visible string, baseline, inner padding, icon reservation and alignment settings. Leave the hit box in place if correct.
- Only focused input moves? Inspect caret origin, horizontal scroll and active style padding. Never paint a second string on top of a live editor.

## Check the whole row

Start with the actual content rectangle. Reserve fixed bars, padding and the scrollbar only where the host has not already excluded them. Measure the longest translated label, value, units, icons and gaps together. A centered value can still collide with a neighbor. Align related labels to one edge and controls to the other. If the row is too wide, stack the label above the control and include the new height in the scroll range.

## Center and measure

Exclude borders and padding once. Decide whether the target is the whole frame or the remaining text slot. For a visually central title with an end icon, reserve the larger side inset on both sides. For a value beside a unit or clear button, center within its actual slot. For a centered icon plus label, center the combined width including the gap. Align the text line vertically with font metrics. If the drawing API expects a baseline, add ascent to the line top using the renderer's leading convention.

Use actual shaping and font size. Exclude hidden ID suffixes only when the widget hides them. Snap final boundaries once at framebuffer scale. For a fully visible centered line compare the rendered line box midpoint with the intended midpoint. Aim for at most 1 physical pixel of error per axis. Compare line boxes before judging asymmetric glyph ink. Keep deliberate optical corrections if justified by visual evidence.

Example in logical units: frame [100,300] × [40,76], symmetric padding 10 and 6, line 64 × 16. Correct top-left (168,50). Observed (160,50) means 8 left. If the frame is correct, inspect the text slot before changing padding. With a 24-wide trailing action inside that slot, the remaining slot center is 188 and x=156 is correct for slot alignment.

## Input and overflow

Default short single-value fields to centered display. For an editable field use supported text alignment that also positions the caret, selection, IME and hit testing. A button alignment setting does not center InputText. Where unsupported, use a centered inactive value and native editor on activation, preserving focus, draft and cancel. Explain the transition. If continuous centering is required, verify support or identify the limitation. Keep long edits scrollable and multiline text start-aligned. Test empty, placeholder, pasted Cyrillic, select-all, Home/End, blur and Escape.

When width runs out, shrink elastic gaps to their minimum, wrap or stack label and editor, then collapse columns. Do not silently crop units or actions. For read-only secondary labels only, ellipsize with full text available on focus or hover. Keep interactive bounds inside the usable area. Clip scrolled content to its viewport. Intentional shadows and focus halos may cross a group edge if visible and nonblocking. Open popups in their proper layer, flip or clamp to the viewport. Hidden items must not intercept clicks.
