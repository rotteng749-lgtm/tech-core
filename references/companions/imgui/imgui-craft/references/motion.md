# Opening, closing and reversal

Track the user's target and current visibility separately. Reproduce known timings for exact work. The figures below are defaults for open choices. Keep one controller per stable menu ID across frames, including frames after the close request. Translate this behavior to the user's toolkit. A static design, explicit opt-out or OS reduced-motion preference wins.

## Choose movement for the task

- For a small floating inspector try a 6–12 logical pixel lift and fade in 170–230 ms. Exit in 120–180 ms along the same path. A dense panel may work better with just a fade. Keep a frequently toggled HUD responsive.
- For an edge drawer move toward its own anchor, not the center. For a modal coordinate backdrop and focus. Preserve modal input blocking through dismissal. Never animate unrelated content because a menu opens.
- Fit the motion to the available area. Do not shift controls independently or deform text. Avoid motion on startup if the user expects an already open workspace.

## Reversible timing

Initialize phase p from the actual initial state. On an input edge change only the target. For elapsed seconds dt advance p toward 1 by dt / enterSeconds, or toward 0 by dt / exitSeconds. Clamp it to [0,1]. For reduced motion or zero duration jump to the target. Use a = p × p × (3 − 2p), then opacity = a and offset = travel × (1 − a). Reversal reuses p. Never reset a clock to replay from either endpoint.

Measure time since the opening event. If the first renderer delta includes texture creation, time asleep or an interval spent hidden, discard that old interval or bound the first step. Otherwise a 210 ms transition can finish before the first visible frame. Resume an already running transition according to the host's motion policy.

1. Process toggle and dismiss commands outside the conditional panel. Give a focused editor or binding capture first refusal on Escape. Ignore held-key repeats. If closing, cancel unfinished captures and handle unsaved edits as specified by the host.
2. Keep the host frame alive while opening, open, closing or any independent HUD is visible. Request the next frame until motion settles, even in an event-driven host. After the final fade, present the cleared result once if the host retains the last image.
3. Submit the same layout at its current position with the same IDs. Avoid interaction with invisible or moving targets. Disable activation while sliding or map input accurately to the transformed geometry. Release active grabs on dismissal. Restore focus once to the invoking control, if it still exists.
4. Compose surface, text, icons, shadows and clipping in the same space. In Dear ImGui style alpha affects standard widgets but raw draw-list colors need explicit alpha. Apply it once. For many overlapping translucent layers fade a single composited layer if available. Avoid multiplying the HUD or an unrelated draw list. Align mouse, clip and viewport coordinates. Postpone actual destruction until exit completes.
5. The fully closed menu issues no widgets, owns no input, and keeps only needed state. A separate always-visible HUD stays independent.

## Optional C++17 controller

Copy [reveal.hpp](../assets/reveal.hpp) if useful. No renderer dependency. Store craft::Reveal as a view member. An abbreviated frame callback follows. The host supplies the booleans and drawPanel.

```cpp
// Member, initialized once. Use {true} to start fully open.
craft::Reveal menu;

// Inside the host's UI callback, after input routing:
if (togglePressed) menu.toggle();
if (dismissRequested) menu.request(false);
menu.advance(secondsSinceLastFrame, reduceMotion);
if (menu.visible()) {
    float a = menu.opacity();
    drawPanel(a, 10.f * (1.f - a), menu.interactive());
}
```

Use menu.needsFrame() for the panel's host-frame guard plus a way to receive the opening event while closed. Use menu.moving() for repaint scheduling. For Java or other bindings keep p as a persistent numeric field. If the framework already has reversible easing, reuse it. Do not copy C++ calls into another language.

## Verify

Observe the first, middle and settled frames at 30, 60 and 144 Hz. Close at 40% then reopen before exit completes. No discontinuity, duplicated clicks or one-frame flash. Test a held key, Escape during rebinding, pointer release during exit, restore after a long pause, instant reduced-motion changes, and a HUD left visible after menu close. Distinguish the motion of the panel from the operating system's own window transition.
