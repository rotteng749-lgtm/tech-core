# Review by observed failure

Choose checks relevant to the task. Reproduce with realistic data and the same host state before and after the fix.

| Symptom | Probe | Pass condition |
| --- | --- | --- |
| A page looks busy but says little | Compare a sparse and a dense state. Cover each repeated readout. | Each group serves a distinct task. The main action and selection remain legible with the accent muted. |
| A row hugs a divider | Compare the first heading, label and rightmost value to a correct sibling at the same scale. | Intended insets and gaps survive long translations and a visible scrollbar. |
| The bottom row looks cut | Scroll to the end and focus the last control. Open its popup there. | The whole control can clear the footer. The popup may cross a panel edge if it stays usable in the viewport. |
| Same still, different interaction | Replay a title drag, a Tab cycle, a mouse click and a long press at the same times. Compare focus rings and values as well as pixels. | Confirmed behavior matches, including controls deliberately skipped during navigation. Inferred behavior stays labeled. |
| Labels have a doubled outline | Inspect the native label and the custom draw pass. Disable each separately. | One text submission per visible label. With custom drawing use a stable hidden item label, preserve focus and any accessible name. |
| HUD disappears with the menu | Trace its call relative to the menu visibility branch and later opaque draws | Only requested panels remain, without blocking clicks or covering a modal. |
| First click changes another row | Create two equal labels, reorder while selected, edit the second | Only the intended model key changes. Focus follows the key or resets deliberately. |
| A slider jumps back | Log state before submission, after edit and on next frame | The accepted value survives. No temporary wrapper or stale snapshot overwrites it. |
| Content vanishes after editing | Inspect short-circuit conditions and stack balance, collapse the window | All subsequent controls submit. No assertion on hidden frames. |
| A custom control looks clickable but fails | Tab to it, activate, drag away and release, try disabled state | Visible focus, one action per intended activation, no stuck drag or disabled mutation. |
| A panel jitters | Resize across the exact wrapping boundary with a scrollbar present | Stable layout at rest. No overlap, oscillation, clipped units or lost draft. |
| Text appears blurred or clipped | Compare 100%, 150%, 200%, then return to 100%. Include Cyrillic and negative values. | Original dimensions recover. No double scaling or missing glyphs. |
| Overlay leaks input | Click through empty space, type in a field, finish with Return | The host receives only intended events. |
| Dense view stutters | Compare idle, scrolling and filtering at realistic maximum size | Report measured frame time, allocation or draw-call changes with workload. |
| Saving feels unsafe | Edit, cancel, reopen, apply, reopen, simulate validation failure | Cancel restores, Apply persists as specified, invalid input remains recoverable. |

Inspect the affected view before and after the change with the same data. Include its normal state and the most demanding relevant state. At thumbnail size identify the active object and primary action. At native size check baselines, optical centering, truncation, contrast, focus and clipping. Check the requested change and verify that neighbors still work. Distinguish visible facts from inferred causes. If only code is available, mark visual checks pending.

For a proposed redesign explain the change through an observable outcome. Example: “At 420 logical pixels the old second column hid the units. The new stacked editor keeps the value and units together.” Only use measured numbers when actually observed.
