# Optional in-app HUD

## Backgroundless overlay

For “a small overlay with no background” inside a game or app you control, use its existing UI callback. After the scene, draw only the requested content in a safe corner before presentation. Skip the demo scene, full-screen tint and menu chrome. For pure text omit the panel fill too. Keep text readable with a local outline. A passive draw list needs no input. When using a Dear ImGui host window, use only the needed size and consider NoBackground, NoDecoration, NoInputs and NoSavedSettings. Never clear the host frame to remove an ImGui background.

For a separate desktop widget, use the platform's supported transparent window or compositor. ImGui window transparency alone does not make the OS window transparent. Clear only the widget's own alpha target, preserve destination alpha and match the compositor's blending convention. Offer a reliable exit or return control. Avoid desktop capture, foreign process integration and global input. Check transparent gaps, input routing, monitor scale and focus. Desktop composition can be hidden by exclusive fullscreen. Describe the path actually implemented. Keep the guidance brief unless asked for code.

## Recognize the request, in context

Treat inflection, misspellings and transliteration as hints. Match the user's intent, including negations. A menu alone adds none of these. In a UI request “show the name and FPS at the top” is enough, even without the word watermark. A standalone photo watermark, global OS shortcut or request to switch cameras is outside this UI route.

| Wording | Deliverable | Avoid assuming |
| --- | --- | --- |
| watermark, name tag, corner logo, app title in the corner | Small branding strip. Add FPS, clock or version only if requested. | Account name, network ping, extra badges |
| keybind list, hotkeys on screen, show my shortcuts | Read-only list of assigned actions and keys. For “active only” filter by effective state. | Recording keystrokes or adding an editor |
| bind, assign a key, change a shortcut, rebind | Focused key assignment field linked to one action. | A permanently visible HUD |
| spectators, viewers, observers, who is watching | Passive count or list from a supplied viewer snapshot. | Entering spectator mode or discovering identities |
| show pressed keys, key display | Show the app's currently pressed controls while focused. Clear on release and focus loss. | A binding list or input history |

For “add keybinds” without further clues inspect the nearby UI. If still ambiguous choose the least intrusive display of existing bindings and state the interpretation. Ask only if the distinction blocks the requested action. A request to turn off a component does not authorize creating it.

## Shared composition

Keep the frame and renderer active for requested panels even if closing the menu normally skips the entire UI frame. Use the project's font, accent, corner geometry and density. Pick one free corner inside the host viewport's work area after insets and existing status UI. Keep away from popups and high-priority controls. Measure the stack first. Align its outside edge. Start with a slim wordmark, optional short divider, stable numeric gutter, then separate binding and observer panels with equal title baselines and an 8–12 px gap. One distinctive detail such as a monogram or live state marker is enough. Never duplicate a brand just to fill space.

A passive HUD owns no focus or input. Draw after the scene in the correct layer. Keep it behind modals. Use a reserved draw region or a noninteractive window if layering requires it. On a constrained viewport drop decorative marks, then optional metadata, fold extra rows into a count, then hide the lowest-priority panel if even its header will not fit. Preserve the requested action and state. For movable panels only capture dragging in layout-edit mode. Store an anchor plus normalized offset, then clamp again after DPI or size changes.

## Watermark

Use only the requested fields. Use real measurements from the host or omit unavailable values. Cache formatted metrics roughly 2–4 times per second, align digits to a stable edge and reserve width for the next order of magnitude. Never invent latency or identity. A clock displayed to the minute does not need updating every frame.

## Keys

Keep one binding source shared by dispatch, settings and HUD. Display localized action and chord, for example “Grid   Ctrl + G”. Separate assigned from active, toggle from hold, and disabled from unbound. Never use raw key-down state as the active flag for a toggle. A nonrepeating press edge toggles once. Hold ends on release or focus loss. Keep the HUD passive when the editor closes.

For capture, follow Idle → Armed → Candidate → Commit or Cancel. Scope it to the focused host window and requested control. Ignore the opening click or key until release. Suspend action dispatch during capture. Respect text editing, modal ownership, IME, input consumption, layout and reserved chords. Escape restores the previous binding, explicit Clear removes it. Reject conflicts by naming the existing action or offer a confirmed swap. On cancellation, focus loss or close clear pending state. Never register system-wide shortcuts or collect keystrokes for a local widget. Use stable action IDs for settings, not localized labels.

## Observers

Read a single immutable list from the application's own permitted participant API, stream session model, or a provided fixture. No external process lookup, network discovery or guesses. Honor display permissions. Publish only display-safe aliases. If no feed exists say so. Use “No data” for unavailable or stale, “None yet” for a valid empty result and “Demo” for fixtures. Deduplicate by stable participant ID before presentation, retain distinct equal names and existing order, avoid flashing the panel on refresh. Clear stale data on disconnect. Bound visible rows and count the omitted ones correctly.

## Optional C++ example

For Dear ImGui 1.91.9b and C++17 copy [craft_hud.hpp](../assets/craft_hud.hpp) into the project only if useful. Include it once per translation unit as needed. This renderer is passive. The app supplies input, state and data. A minimal, watermark-only integration follows.

```cpp
#include "craft_hud.hpp"
struct MyView {
    craft::Options options{};
    MyView() { options.watermark = true; }
    void submit() {
        if (!options.enabled()) return;
        craft::Snapshot data;
        data.title = "Orion";
        auto* vp = ImGui::GetMainViewport();
        const ImVec2 p = vp->WorkPos, s = vp->WorkSize;
        craft::Area safe{{p.x+16, p.y+16}, {p.x+s.x-16, p.y+s.y-16}};
        craft::drawHud(*ImGui::GetBackgroundDrawList(), safe, options, data);
    }
};
```

Create one MyView for the host view. Call submit inside its NewFrame–Render interval, outside the menu-open condition. The background draw list goes behind all ImGui windows. When the scene itself is an opaque ImGui canvas, draw into its window draw list immediately after the canvas content or use a dedicated passive layer. Choose a font that covers the target languages. Set options.showFps with a measured positive data.fps. For keys pass data.bindings and bindingCount, for viewers pass data.names and spectatorCount. Set data.sample for fixture names. Use single-line UTF-8 strings without control characters and valid arrays lasting through the call. Use an opaque accent. Header returns the occupied area. It is not a data provider, editor or persistence layer. On other bindings port the snapshot contract using public calls.

## Fast checks

Menu-only request leaves the HUD off. Watermark alone does not create other panels. Closing settings preserves requested indicators. Check 9→10→100, a long localized name, duplicate display names, a literal % and ##, no data, no entries, overflowing entries, a narrow viewport and a modal. For key changes test repeats, typing, Escape, duplicate chords, reassignment, clearing, focus loss and correct labels after reopening.
