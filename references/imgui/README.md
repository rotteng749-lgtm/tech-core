# Dear ImGui design references

Local snapshots of four upstream repos plus a Rust remake of ImThemes, indexed for
`imgui 0.12` + `imgui-glow-renderer 0.13` on Android (EGL/GLES3) and host builds.
Load only the folder/file needed for the task.

| Directory | Upstream | License | Use for |
|---|---|---|---|
| `dear-imgui-styles/` | [GraphicsProgramming/dear-imgui-styles](https://github.com/GraphicsProgramming/dear-imgui-styles) | MIT | 21 ready-made ImGui colour/style snippets + preview PNGs |
| `GlassUI/` | [Disyamee/GlassUI](https://github.com/Disyamee/GlassUI) | none in repo (local design reference only) | Liquid-glass design tokens, custom widgets, Kawase blur + edge refraction reference (D3D11) |
| `android-blur-imgui/` | [WeekAhrin/android-blur-imgui](https://github.com/WeekAhrin/android-blur-imgui) | none in repo (local reference only) | GLES3/GL3.3 blur+Fx library with 9 algorithms, GPU ping-pong + CPU fallback, ImGui overloads |
| `ImThemes-upstream/` | [Patitotective/ImThemes](https://github.com/Patitotective/ImThemes) | MIT | Original Nim editor/browser, `themes.toml` feed (48 themes), `validate_themes.nim` |
| `imthemes-rs/` | local Rust remake of ImThemes | MIT | CLI + exporters (Rust imgui 0.12, C++, C#, TOML, JSON) + offline HTML gallery |

`GlassUI` and `android-blur-imgui` ship no LICENSE file upstream: keep them as
internal design/reference material, do not redistribute their source in a product.

## 1. dear-imgui-styles (21 themes)

Each `*.c` is plain ImGui C++ assignments (`ImGuiStyle& style = ImGui::GetStyle();`
`ImVec4* colors = style.Colors;`) and each preview image shows the result. Themes:
`adobe-imgui-spectrum`, 16 `deccer-*` (bloody-rose, borland, choral-ivory,
deep-ocean, forest-terminal, fortnite, half-life, nord-mist, rose-paper,
solarized-light, some-grey-and-orange, windows-31, windows-31-hot-dog,
windows-31-teal, windows-terminal-green, windows-xp), `dougbinks` (dark/light ×
opaque/transparent/clear), `enemymouse`, `olekristensen-ledsynthmaster`,
`simongeilfus-cinder-imgui`.

Port to Rust (`imgui 0.12`) using the same shape as `imthemes-rs` generated code:

| C++ snippet | Rust imgui 0.12 |
|---|---|
| `style.WindowPadding = ImVec2(x, y);` | `style.window_padding = [x, y];` |
| `style.WindowMenuButtonPosition = ImGuiDir_Left;` | `style.window_menu_button_position = Direction::Left;` |
| `colors[ImGuiCol_Text] = ImVec4(r,g,b,a);` | `style[StyleColor::Text] = [r, g, b, a];` |

Conversions are mechanical: PascalCase -> snake_case (see `camel_to_snake` in
`imthemes-rs/src/lib.rs`), `ImGuiCol_X` -> `StyleColor::X`, `ImVec2` -> `[f32; 2]`,
`ImGuiDir_X` -> `Direction::X`. Apply via `apply(ctx.style_mut())` after
`Context::create()` (imgui 0.12 `style_mut` returns `&mut Style`; no closure).

## 2. GlassUI (Liquid Glass design system)

Sources are in `GlassUI/GlassUI/`:

- `ui_theme.h` — every design token + perf knob.
- `ui_style.h` — base `UIStyle::Apply()` (transparent WindowBg/ChildBg, accent
  orange, rounded frames/tabs).
- `glass_widgets.{h,cpp}` — custom-drawn button, toggle, checkbox, radio, slider,
  progress bar, tab bar + glass wrappers; spring physics, specular highlight.
- `gui.{h,cpp}` / `GlassUI.cpp` — showcase app (Win32 + D3D11), idle throttling.
- `glass_effect.h` — D3D11 HLSL: fullscreen triangle, Kawase down/up, edge
  refraction displacement, ping/pong render targets.

Extracted tokens (`ui_theme.h`):

| Token | Value |
|---|---|
| `g_glassRounding` | 18 px |
| `g_glassAlpha` (blur show-through) | 0.30 |
| `g_glassBg` / `g_glassBorder` / `g_glassText` | white 6% / white 12% / white 93% |
| `g_glassHighlight` (+ `g_highlightIntensity`) | white 35%, drawn at 0.18 |
| `g_glassShadow` (depth/alpha) | black 35%, 4 layers × 0.12 |
| Button bg / hover / active / border | white 10% / 18% / 8% / 20% |
| Toggle track / active / knob | white 10% / `rgba(51,199,89,.50)` / white 90% |
| Accent (`UIStyle::g_accent`) | `rgba(250,140,13,1)` |
| Frame bg / hover / active / border | white 6% / 10% / 8% / 14% |
| Motion speeds | hover 8, press 12, toggle 10, tab 10, materialize 6 (1/s) |
| Spring | stiffness 180, damping 16 |
| Hover / press scale | 1.02 / 0.97 |
| Blur | 4 iterations, offset 1.5, optional edge refraction scale 6.0 |
| Perf | `g_targetFPS` (0 = vsync), `g_idleFPS=10`, `g_idleTimeout=1.5s`, `g_lowPowerMode` (drops to 20 fps, disables blur) |

Port notes:

- Tokens translate 1:1 to Rust constants (`[f32; 4]` RGBA or `[u8; 3]` + alpha) and
  `StyleColor` overrides. The overlay base menu already uses a flat token set; use
  GlassUI only for glass-style cards/toggles/tabs (or a dedicated theme mode).
- The `glass_effect.h` shaders are HLSL/D3D11 — do not port the D3D API surface.
  Port the two Kawase shaders (4 texels + center, down/up) and the edge
  displacement pass into GLES3 with `glow`; `android-blur-imgui` already has GLES3
  shader/FBO plumbing to copy. `imgui-glow-renderer` renders to its own GL context,
  so blur passes run on that context before/after `renderer.render(...)`.
- Keep the idle-throttle idea: `g_idleFPS=10`, `g_idleTimeout=1.5s`, low-power mode
  at 20 fps without blur. This matches the overlay's `PANXCZ_BENCH=1` plan
  (perf mode / FPS cap 30..120, default 60, idle redraw skip).

## 3. android-blur-imgui (GLES3 blur library)

C++ files:

- `blur.hpp` / `blur.cpp` — `Blur` class (`Hardware::GPU|CPU`,
  `Type::{Default,Gaussian,Box,Frosted,Kawase,Bokeh,Motion,Zoom,Pixelate}`,
  `process(x, y, w, h, radius, downscale)`, ImGui overloads for `ImDrawList*`,
  `ImRect`, `ImVec2`; `tex` result texture).
- `blur/gpu/gpu.cpp` — ping/pong textures + FBO, VAO/VBO, per-type program
  selection, Kawase/Motion/Pixelate multi-pass logic.
- `blur/gpu/shaders/shaders.hpp` — `#version 300 es` (Android, `mediump`) and
  `#version 330 core` (desktop) shader sources for all passes.
- `blur/cpu/cpu.cpp` — software fallback, useful parity oracle for a Rust port.
- `blur/platform.hpp`, `blur/math.hpp` — GL includes/macros, helpers.
- `demo/` — raw GL and ImGui examples (`demo_preview.gif`).

Rust/GLES3 port plan (no C++ dependency needed):

1. Compile the `shaders.hpp` fragment sources with `glow` (`gl.create_shader`,
   `shader_source`, `compile_shader`, link with fullscreen-triangle VS).
2. Reproduce `Blur` as a Rust struct holding `program: glow::Program`, ping/pong
   `Texture` + `Framebuffer`, cached sizes; expose
   `process(&mut self, gl: &glow::Context, x, y, w, h, radius, downscale, kind)`.
3. Source pixels: in an overlay we only have our own EGL surface, so copy the
   region of our offscreen color/draw buffer (`glCopyTexSubImage2D` or render UI
   into an FBO first), blur through ping/pong, then draw the result texture in
   ImGui (`Image`/`add_image`) or via a textured quad. Blurring the game behind an
   external overlay is NOT possible from its own EGL context — SurfaceFlinger
   composites the game after the overlay. Simulate frosted glass with translucent
   fills + gradients/noise, or blur the overlay's own background layer.
4. Keep it cheap on phone: blur only the panel rect (not 2460×1080), default
   `downscale=4`, `radius≈12`, run only while the panel is interactive, skip on
   idle/perf-low mode.

## 4. ImThemes feed + `imthemes-rs` remake

- `ImThemes-upstream/` — original Nim source (`main.nim`, `src/*.nim`),
  `validate_themes.nim`, `themes.toml` (48 themes), assets. Kept for reference and
  feed updates.
- `imthemes-rs/` — Rust remake. See `imthemes-rs/README.md` for full docs.

```bash
cd references/imgui/imthemes-rs
./imthemes-rs validate                  # All themes are valid :] (48 themes)
./imthemes-rs list --tag dark --sort date
./imthemes-rs show Dark
./imthemes-rs export Classic --format rust --out classic.rs
./imthemes-rs export-all --format cpp --out exported-cpp
./imthemes-rs gallery --out imthemes-gallery.html
```

- Rust export emits `pub fn apply(style: &mut imgui::Style)` using exactly the
  imgui 0.12 field names and `StyleColor` variants; **verified by compiling with
  `imgui 0.12` on the host** and asserting values.
- `imthemes-gallery.html` is the browser replacement: offline search, tag filter,
  simulated ImGui window per theme, all 53 colour swatches, escaped HTML.
- Tests: `cd references/imgui/imthemes-rs && cargo test --release` →
  1 unit + 7 integration tests green (`themes.toml` roundtrips all 48 themes).
- Upstream validator parity documented in `imthemes-rs/README.md`.

## Wiring it into `panxcz-mlbb-dist` overlay

- Theme switch: generate a Rust file with `imthemes-rs export <name> --format rust`
  and call `apply(ctx.style_mut())` at context setup (before fonts are built is
  safest, mirrors `refresh_accent_colors` in `rust/src/ui/widgets.rs`). The flat
  `UiGlass` widgets still drive most custom drawing; style colours only affect
  stock widgets (tables, selected text, scrollbars, inputs).
- Glass look: take GlassUI tokens (glass card fills, borders, rounding 18,
  spring/toggle speeds) into the overlay theme and draw highlights/shadows with
  `ImDrawList`; use the GLES3 blur path only if blurring the overlay's own
  background layer, with the external-overlay caveat above.
- Performance: obey the same rules as the overlay bench — FPS cap 60 default,
  idle redraw skip (~1.5 s), low-power fallback, no per-frame heap allocations,
  blur limited to small rects with downscale, `eglSwapInterval(1)`.
