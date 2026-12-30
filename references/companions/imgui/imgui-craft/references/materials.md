# Surface and motion

Pick one finish per surface. Preserve the same alignment, spacing, focus and control states when comparing finishes. Never force effects into a reference built around hard edges. Respect color exclusions across highlights, shadows and backdrop tint.

## Matte and satin

For static UI, begin with a neutral opaque substrate. As a starting point for dark sRGB, lift the navigation surface by 5–10 code values above the body. Separate sections with space and a faint rule. Use one low-contrast directional gradient across a large surface for satin. Keep the equivalent flat version if the gradient competes with text. Light themes use subtler shadows and darker ink. Recheck contrast after compositing.

Use one conspicuous accent per active region. Reserve a glow for a live point such as a selected thumb. Start with a crisp 2–4 px core, feather over 6–12 logical px, peak outer opacity 8–14%. Bound it to the row. For many controls batch a reusable radial texture. Avoid stacks of large translucent rectangles, colored text shadows and a luminous border around every panel. In full static mode keep state changes immediate, including selection and focus.

## Liquid Glass inspired surface

A clear alpha fill alone is transparency. A softened backdrop alone is frosted glass. For a lens-like surface make the background bend at the rim, retain a quiet center, add a restrained directional reflection and keep typography sharp. Prefer one continuous lens on navigation or a floating control. Do not layer glass over glass. This is a visual approximation, not the Apple system material.

1. Source only an application-owned scene before UI submission. Resolve MSAA if needed. If pixels are unavailable, choose matte or an explicitly simulated scene. Do not capture the desktop. With a uniform background skip expensive distortion.
2. Build a reusable background blur. Try half-resolution separable Gaussian passes or a small downsample chain. Expand the sampled region by blur support plus maximum displacement. Keep read and write resources separate. Cache static scenes by size, revision and scale. Do not run blur once per widget.
3. For each lens pixel let d be signed distance to the rounded boundary, negative inside. Use coverage from antialiased d. For inward distance t = clamp(-d / rim, 0, 1), displacement weight = 6.75 × t × (1 − t)². Use the outward unit normal from the SDF gradient with a zero-length guard. Sample at uv − normal * weight * offsetPixels / sourceDimensions, where sourceDimensions is the source dimensions in pixels. Start with rim 10–20 logical px, offset 3–9 px scaled once. Clamp samples. Verify UV origin against a labeled asymmetric test image.
4. Mix sharp and blurred scene, add neutral tint and a directional rim strongest toward the light. Use a dark backing under dense text. Composite linear light where supported, convert sRGB exactly once and match straight or premultiplied alpha to the pipeline. Draw UI afterward. Avoid applying scene blur to glyphs, focus rings or popups.
5. Check on bright, dark, moving and detailed scenes. Disable refraction and switch to higher opacity with reduced transparency, heavy GPU load or unavailable resources. For a frozen synthetic scene a precomputed CPU surface uploaded once is a useful portable demo. Label it accurately.

## Motion choreography

For menu entry, dismissal, rapid reversals and reduced motion see [Opening and closing](motion.md). The following timings apply to individual widgets.

State and hit testing change immediately. Only presentation interpolates. Keep a bounded cache keyed by stable widget IDs. On first appearance initialize to actual state. Retarget from the current value on reversal. For exponential smoothing use k = 1 − exp(−dt / tau), then value += (target − value) * k. At 3 tau about 95% is complete. For exact durations use elapsed time and smoothstep. Never use a fixed per-frame fraction.

| Event | Suggested duration | Animate | Keep fixed |
| --- | --- | --- | --- |
| Hover | 80–110 ms | tone or local highlight | geometry |
| Switch | 120–160 ms | thumb position and track | clickable area and model |
| Category | 140–190 ms | marker and subtle opacity | baseline, scroll and input |
| Slider | immediate | ease only release halo | thumb under pointer and value |
| Popup | 90–130 ms | background opacity | position, text readability and focus |

Check rapid reversal, loss of focus, resume and 30/60/144 Hz. Honor reduced motion by snapping, removing parallax and disabling decorative loops. Request redraw only while the host needs it. Measure the same scene with effects enabled and disabled, including GPU time where available. Never claim a frame budget without measurements.

