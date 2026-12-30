# Implementation decisions

## Map the host before adding code

Trace input → frame start → UI submission → render data → backend. Insert at the existing UI submission point. Avoid creating another context, polling loop or renderer inside a panel. For a new host, follow its version's official backend example. Check docking and multi-viewport support before designing around them.

For Dear ImGui, forward input to its platform backend regardless of capture. Gate application handling with WantCaptureMouse and WantCaptureKeyboard per the host event timing. Do not infer capture from a hovered window. If the host pairs key presses and releases, remember which presses were consumed so an edit ending on Return cannot leak a release to the application. Check navigation flags and backend support.

## State has different lifetimes

| Lifetime | Example | Owner |
| --- | --- | --- |
| Persisted | active preset, saved gain | domain model or existing settings service |
| Edit session | draft, dirty flag, original value | panel state keyed by object |
| Transient | highlight, delayed hint | bounded view cache keyed by object and control |
| One frame | available width, hovered flag | render function |

Use stable object keys, unique within a parent. In Dear ImGui use PushID/PopID around repeated rows, ## for a hidden distinguishing suffix and ### for a changing visible title with constant identity. Keep arbitrary filenames or user strings out of ID syntax and printf formats. Use unformatted text next to an independently keyed item. Avoid changing ID scopes during responsive reflow. Resolve selection by key after sorting, deletion or refresh. Evict obsolete cache entries when objects disappear.

For live preview distinguish changed this frame from committed. Snapshot before the edit, preview changes, commit a single undo entry on completion if the final value differs. With Dear ImGui, query activation and deactivation immediately after the associated item. Capture the pre-widget value in case the first click changes it. Handle Escape, disappearing rows and closing windows explicitly. For Apply/Cancel, validate the entire draft, commit atomically on Apply, preserve errors for correction and restore any preview on Cancel. Avoid saving to disk every frame.

## Custom widget recipe

Example for a compact channel toggle with a level meter.

1. Scope by stable channel key. Submit a real checkbox with an accessible visible label. Read its screen-space item rectangle and focus/active state before submitting another item. Keep the native check and focus mark unobstructed.
2. Reserve remaining space for the meter with a layout item such as Dummy. If insufficient, move it below or use a numeric reading. Derive drawing bounds from this second item's rectangle. Skip invisible work. Clamp finite readings to the supported range and display missing data distinctly from zero.
3. Draw the track, fill and peak tick on the window draw list clipped to the reserved rectangle intersected with the parent clip. Pair clip pushes and pops. Put the numeric value in layout, with units. Never overlay a second clickable region on the checkbox.
4. For fully custom interaction, first verify keyboard navigation on the chosen primitive in this exact binding. An invisible button may lack navigation by default. Provide equivalent focused activation, visible focus, disabled behavior and an alternative to dragging. Prefer a native fallback when these cannot be preserved. Avoid private internals unless already supported by the project.

## Scale and throughput

Start with an unscaled style baseline per context. Recompute sizes from it on scale changes. Check whether the backend already scales fonts or coordinates. Framebuffer scale is not necessarily UI scale. Check glyphs using real translations, accented names, units and symbols such as “−12 dB”. Older atlases may need explicit glyph ranges. Follow the version's font and texture lifetime rules. Never rebuild fonts per frame.

Cache expensive sorting, filtering, resource lookups and text measurements by data revision, font, locale and scale. For uniform rows use a supported list clipper over filtered indices. For variable heights measure or index actual extents. Downsample long plots to pixel buckets preserving extrema. Keep UI calls on the context thread, consume consistent snapshots from workers. Measure frame time and allocations before and after changes using identical data. Check draw calls, clipping and texture changes with built-in metrics when available.

Consult the [Dear ImGui FAQ](https://github.com/ocornut/imgui/blob/master/docs/FAQ.md), [public API](https://github.com/ocornut/imgui/blob/master/imgui.h), [demo](https://github.com/ocornut/imgui/blob/master/imgui_demo.cpp) and [backends](https://github.com/ocornut/imgui/blob/master/docs/BACKENDS.md) at the project's tag. Upstream master may differ from the installed binding.
