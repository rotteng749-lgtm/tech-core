# Follow links and resume

## Recover first

From the same project root run `python <skill>/scripts/craft.py show` or read the latest supplied checkpoint. Replace `<skill>` with this skill's folder. If unavailable, use the short text format below. Match the task and current instructions before reuse. Verify the next symbol and changed inputs first. Follow a file, symbol or role with `show --at FPS --hops 2 --links-only` after reading the summary. Discard outdated links and dependent checks. Keep unaffected work. A moved project or a fresh chat without file access needs a supplied note.

## Follow one connection at a time

Start with the user's visible label, screenshot landmark, crash location or real frame callback. Find its owner via a local name, translation key or registration. Follow a concrete call, include, binding, event, asset lookup or build dependency across files. Inspect one definition and its affected callers or consumers. Confirm conditional paths in the active build. If the link ends, try the reverse direction or a sibling registration. Deduplicate by path, symbol and role. Stop a branch when it no longer affects the change or its test.

For layout, follow the parent slot and measurement. For behavior, follow the event to the single writer and affected views or storage. For ports, use the file map to find uncovered branches. Record the actual engine, platform, renderer and binding version where relevant. Connect a skill or reference section only when it resolves a concrete question. Reuse an existing project index if useful. Avoid full-tree text dumps and loading the gallery for a local fix.

## Save progress

Use a short factual note for multi-step work at stable milestones, before handoff and when direction changes. Replace obsolete facts. Do not rely on predicting compaction. Skip storage for a trivial one-shot answer or if declined. Keep only the active links and a pointer to a larger port map. Never store private reasoning, transcript, credentials, source bodies or logs.

```text
goal + constraints | engine/binding/renderer + relevant skill section
file#symbol → verified relation → file#symbol
done | tested + result | next action + unknowns
```

With no writable state return that small block at handoff for the next chat. In a project with an existing task note, reuse it. Otherwise the optional local [helper](../scripts/craft.py) works with Python 3.9+ and no dependencies. It records links you verified and checks file contents on resume. Run from the project root. Example names below are illustrative.

```text
python <skill>/scripts/craft.py save --goal "Keep HUD visible" --keep "No new colors" --stack "C++17, DX11, imgui-craft/hud" --edge "src/App.cpp#frame|calls|src/View.cpp#hud" --watch build.txt --done "Located call" --test "Not yet run" --next "Check menu gate"
python <skill>/scripts/craft.py show --at hud
python <skill>/scripts/craft.py step --reviewed --done "Moved HUD" --test "Close and reopen pass" --next "Check resize"
```

Use project-relative files or a section like `@skill/references/hud.md#Watermark`. Repeat `--edge` for links and `--watch` for a file without a symbol. Give the relation a useful label, e.g. “SILT FPS”. `show --all` prints the full note. `--task name` separates tasks, `tasks` lists them.

## Update a changed path

`save` replaces one snapshot. `step` changes only supplied fields and appends new links. For a move add `--rename old.cpp new.cpp` or `--rename "view.cpp#old" "view.cpp#new"`. To remove obsolete links use `--drop "view.cpp#unused"`. These operations affect the note only. After checking changed inputs and updating stale links, include `--reviewed --test "result or not run"`. Check runtime settings separately. The helper hashes only listed files, including uncommitted changes. No automatic chat memory or network calls.
