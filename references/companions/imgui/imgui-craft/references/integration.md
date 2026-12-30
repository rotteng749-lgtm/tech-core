# How to integrate a feature

## Find the seam

Start with the exact request. An explanation needs a short walkthrough. An implementation needs working changes plus the handoff. Start with the nearest UI file, its caller and relevant pinned dependency. [Follow the affected links](trace.md) as far as needed. [Full ports](fidelity.md) also require complete file accounting. Identify the binding version, owning thread, frame boundary, source of truth, and settings save path. If no project is available, a small example can illustrate a new feature. For source ports identify missing inputs before claiming coverage. Label assumed symbols and fixture data.

## Connect it

1. Give each new component one owner. Keep saved preferences in the existing settings model. Store transient edit, focus and animation state separately. Accept live readings in a read-only snapshot. Initialize once per context, clean up on shutdown.
2. Connect existing host events and update domain state. Publish a consistent snapshot at the start of a frame, or after UI edits when same-frame feedback matters. No blocking I/O inside drawing. Read only data exposed by the app. If a feed is missing, render an unavailable state or explicitly labeled sample.
3. Insert the feature at the host's UI submission point. For Dear ImGui find NewFrame and Render or the framework callback between them. Place the settings editor inside its parent. Submit always-visible indicators outside the menu branch. When closing would skip the UI frame, keep the full frame and renderer alive while the menu is requested OR still visible during exit OR any HUD or other UI client needs them. Preserve the final clear on retained surfaces. Keep the existing context and renderer. Keep modals above a passive HUD.
4. Bind events to real model changes exactly once. Rebuild the relevant snapshot after a change. Save via the existing action or debounced commit. On removal release subscriptions, resources and obsolete view state.
5. Check the real path. Show, change, hide the menu, change data while hidden, reopen, resize, verify focus, restart if saving is part of the task. Avoid claiming persistence for session-only settings.

## One-frame map, language-neutral

```text
startup: create persistent view model with optional panels OFF
each host UI callback:
    consumeToggleOrDismissOnce()
    view.menu.advance(elapsedSeconds, reduceMotion)
    if view.menu.visible():
        drawSettings(view.preferences, view.menu.opacity(), view.menu.interactive())
    if view.anyPanelEnabled:
        snapshot = model.readCurrentSnapshot()
        drawRequestedPanels(view, snapshot, currentViewport)
    if editCommitted: settings.scheduleSave()
shutdown: release view-owned resources
```

For Java reuse mutable wrappers and avoid per-frame JNI lookups. For tuple-returning bindings unpack the changed flag and the new value separately. For Dear ImGui in C++ see the small call site in the HUD reference. Use the host's own names, not guessed function signatures.

## Explain to the user

Keep the handoff concrete. Name the edited file and function, the trigger or menu path, where each value comes from, and one visible check. Mention the scope of any demo data or unverified hardware. In an existing project use a file link and adjacent real symbol. If only a snippet was requested, show imports, persistent state and the exact call location in that order. Avoid a long general tutorial unless asked.

Here is a handoff for a hypothetical app. “In DrawFrame, DrawHud runs after the settings panel and before ImGui::Render(). The checkbox updates prefs.showFps. FPS comes from the current application. Close the menu to check the counter in the upper right. The setting lasts until you quit.”
