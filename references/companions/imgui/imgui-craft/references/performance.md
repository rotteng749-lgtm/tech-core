# Performance without sacrificing clarity

Use this route for lag, heavy effects, large data, or explicit adaptive quality. For a small UI prefer a simple measured fix. Never install a benchmarking subsystem just to change one label.

## Diagnose first

Reproduce the slow case. Record API, resolution, scale, data volume, build type, frame cap and vsync. Keep one fixed scenario. Time the same host with the feature off, on, and with effects off. Warm caches first. Collect enough frames to see spikes, e.g. 100 warmup and 1,200 samples in a local UI microbenchmark. Use a monotonic clock and bounded storage. Measure typical and slow frames, such as p50 and p95 in milliseconds. Use p99 when enough samples exist. Nearest-rank p95 is sorted[ceil(.95*N)-1].

Separate host frame intervals, CPU time spent constructing UI, renderer submission, GPU time and waiting for present. A timer around NewFrame through Render excludes the actual renderer, GPU work and present. It cannot establish real frame rate. Use asynchronous GPU timing only when supported. Do not stall for a query. When unavailable report the gap. Track vertices, indices, commands, uploads, allocations and cache growth when relevant. Draw commands are not necessarily hardware draw calls.

| Observation | First intervention | Verify |
| --- | --- | --- |
| Frame CPU scales with row count | Cache filtering/sorting by data revision. Clip uniform rows or index variable extents. Snapshot on changes. | Scroll and keyboard-focus the last row, then reorder. |
| Large GPU cost from transparent layers | Share one reduced-resolution blur, crop effect bounds with sufficient padding, cache static backgrounds, eliminate redundant passes. | Compare at equal size on busy and bright backgrounds. |
| Choppy drag, normal idle | Remove disk, network, compilation, font rebuilds and heavy formatting from the UI path. Debounce saves. Reuse wrapper storage. | Drag continuously, release outside, check commit once. |
| FPS changes make the HUD jump | Sample metrics on a short cadence, reserve numeric width, bound visible rows. Prefer a cached prefiltered list on source revision. | Try 9/10/100/1000, missing samples, long names and rapid updates. |
| High cost while hidden | Early-out disabled blocks. Do not update expensive panels unless visible or needed by the host. Stop decorative repaint when idle. | Restore with correct state, no animation jump. |
| Only present or the host is slow | Compare with UI disabled and inspect pacing. | Do not reduce UI quality when it cannot fix the bottleneck. |

## Optional adaptive quality

Use an existing target when available, budget B = 1000 / targetHz milliseconds for the whole frame. Do not spend that entire budget on UI. If effect cost is available, prefer a component budget. When only frame intervals are known, call the policy a heuristic. Choose Auto, Full and Economy without silently changing a user override.

A starting policy: sample about one second per window, exclude startup, minimized windows, invalid deltas and resume gaps. In Auto reduce one tier after two windows above 1.17 × B. Restore only after four windows below 1.07 × B. Reset counters between transitions. Allow time for the new tier to settle. If there is no measurable improvement investigate the host. Avoid oscillation at fixed refresh, e.g. by backing off repeated upgrades.

Drop ambient particles, broad halos, intermediate blur resolution, secondary reflections and nonessential interpolation first. Keep type rasterization, DPI, text contrast, hit areas, current values, control response, state and focus unchanged. Never disable a requested functional panel as a quality shortcut. If a user chooses reduced motion, keep that preference independent of quality.

For C++17 the independent [frame_budget.hpp](../assets/frame_budget.hpp) implements this policy with up to 360 samples per window. Keep one craft::FrameBudget meter(targetHz) per measured surface. Feed meter.push(elapsedSeconds) once per real frame, skipping inactive windows. The call returns true on a completed window. Use meter.fps and meter.p95 for display and consult meter.low only in Auto. Set a new target via setTarget when the frame cap changes. Reset on significant workload or context change. This estimates whole-frame pressure. A fixed simulation timestep, a hidden test window or intentional waiting for input cannot measure real interactive performance.

## Exit criteria

Rerun the same workload and compare percentiles and geometry. Inspect matching captures at full and lower quality. Verify switches at both thresholds with controlled inputs and report those separately from real measurements. Report workload, measured scope, observed values and uncertainty in a short sentence. No performance guarantee based on a single machine.
