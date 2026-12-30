use imthemes_rs::{
    camel_to_snake, export_cpp, export_csharp, export_gallery_html, export_json, export_rust,
    export_toml, find_theme, load_feed, STYLE_KEYS,
};
use std::process::Command;

const FEED: &str = include_str!("../themes.toml");

#[test]
fn parses_all_themes() {
    let loaded = load_feed(FEED);
    assert!(loaded.errors.is_empty(), "{:?}", loaded.errors);
    assert_eq!(loaded.themes.len(), 48);

    let classic = find_theme(&loaded.themes, "Classic").expect("Classic theme");
    assert_eq!(classic.author, "ocornut");
    assert_eq!(classic.date, "2017-08-14");
    assert_eq!(classic.description, "Classic Dear ImGui style");
    assert_eq!(classic.tags, vec!["dark", "blue"]);
    assert_eq!(classic.style.props.len(), 30);
    assert_eq!(classic.style.colors.len(), 53);

    assert_eq!(classic.style.vec2("windowPadding"), [8.0, 8.0]);
    assert_eq!(classic.style.f32("alpha"), 1.0);
    assert_eq!(classic.style.f32("windowRounding"), 0.0);

    let text = classic.style.color("Text");
    assert_eq!((text.r, text.g, text.b), (229, 229, 229));
    assert!((text.a - 1.0).abs() < 1e-6);
    let window = classic.style.color("WindowBg");
    assert_eq!((window.r, window.g, window.b), (0, 0, 0));
    assert!((window.a - 0.85).abs() < 1e-5);
    assert_eq!(text.hex_rgb(), "#e5e5e5");
    assert_eq!(window.css_rgba(), "rgba(0, 0, 0, 0.85)");
}

#[test]
fn rust_field_names_match_imgui_012_style() {
    let expected = [
        "alpha",
        "disabled_alpha",
        "window_padding",
        "window_rounding",
        "window_border_size",
        "window_min_size",
        "window_title_align",
        "window_menu_button_position",
        "child_rounding",
        "child_border_size",
        "popup_rounding",
        "popup_border_size",
        "frame_padding",
        "frame_rounding",
        "frame_border_size",
        "item_spacing",
        "item_inner_spacing",
        "cell_padding",
        "indent_spacing",
        "columns_min_spacing",
        "scrollbar_size",
        "scrollbar_rounding",
        "grab_min_size",
        "grab_rounding",
        "tab_rounding",
        "tab_border_size",
        "tab_min_width_for_close_button",
        "color_button_position",
        "button_text_align",
        "selectable_text_align",
    ];
    let actual: Vec<String> = STYLE_KEYS.iter().map(|(k, _)| camel_to_snake(k)).collect();
    assert_eq!(actual, expected);
}

#[test]
fn exports_classic_theme() {
    let loaded = load_feed(FEED);
    let classic = find_theme(&loaded.themes, "Classic").unwrap();

    let rust = export_rust(classic);
    assert!(rust.contains("use imgui::{Direction, Style, StyleColor};"));
    assert!(rust.contains("pub fn apply(style: &mut Style) {"));
    assert!(rust.contains("style.alpha = 1.0;"));
    assert!(!rust.contains("style.user_name = "));
    assert!(rust.contains("style.window_padding = [8.0, 8.0];"));
    assert!(rust.contains("style.window_menu_button_position = Direction::Left;"));
    assert!(rust.contains("style.color_button_position = Direction::Right;"));
    assert!(rust.contains("style[StyleColor::Text] = [0.8980392, 0.8980392, 0.8980392, 1.0];"));
    assert!(rust.contains("style[StyleColor::WindowBg] = [0.0, 0.0, 0.0, 0.85];"));
    assert_eq!(rust.matches("style[StyleColor::").count(), 53);
    assert_eq!(rust.matches("    style.").count(), 30);

    let cpp = export_cpp(classic);
    assert!(cpp.contains("void SetupImGuiStyle()"));
    assert!(cpp.contains("ImGuiStyle& style = ImGui::GetStyle();"));
    assert!(cpp.contains("style.WindowPadding = ImVec2(8.0f, 8.0f);"));
    assert!(cpp.contains("style.WindowMenuButtonPosition = ImGuiDir_Left;"));
    assert!(cpp.contains("style.Colors[ImGuiCol_Text] = ImVec4(0.8980392f, 0.8980392f, 0.8980392f, 1.0f);"));
    assert_eq!(cpp.matches("ImGuiCol_").count(), 53);

    let cs = export_csharp(classic);
    assert!(cs.contains("public static void SetupImGuiStyle()"));
    assert!(cs.contains("var style = ImGuiNET.ImGui.GetStyle();"));
    assert!(cs.contains("style.WindowPadding = new Vector2(8.0f, 8.0f);"));
    assert!(cs.contains("style.WindowMenuButtonPosition = ImGuiDir.Left;"));
    assert!(cs.contains("style.Colors[(int)ImGuiCol.Text] = new Vector4(0.8980392f, 0.8980392f, 0.8980392f, 1.0f);"));

    let json = export_json(classic);
    assert!(json.contains("\"name\": \"Classic\""));
    assert!(json.contains("\"windowPadding\": [8.0, 8.0]"));
    assert!(json.contains("\"Text\": [0.8980392, 0.8980392, 0.8980392, 1.0]"));
}

#[test]
fn toml_roundtrips_every_theme() {
    let loaded = load_feed(FEED);
    for theme in &loaded.themes {
        let block = export_toml(theme);
        let reparsed = load_feed(&block);
        assert!(
            reparsed.errors.is_empty(),
            "{}: {:?}",
            theme.name,
            reparsed.errors
        );
        assert_eq!(reparsed.themes.len(), 1);
        assert_eq!(&reparsed.themes[0], theme, "roundtrip failed for {}", theme.name);
    }
}

#[test]
fn validation_matches_upstream_rules() {
    let duplicate = FEED.to_string() + "\n" + &export_toml(find_theme(&load_feed(FEED).themes, "Classic").unwrap());
    let loaded = load_feed(&duplicate);
    assert!(loaded
        .errors
        .iter()
        .any(|e| e.contains("repeated name Classic")));

    let broken = "[[themes]]\nname = \"Broken\"\nauthor = \"x\"\ndescription = \"d\"\ntags = [\"dark\"]\n\
        date = 2024-01-01\n[themes.style]\nalpha = 1.0\n[themes.style.colors]\nText = \"rgba(1, 2, 3, 1.0)\"\n";
    let loaded = load_feed(broken);
    assert!(!loaded.ok());
    assert!(loaded.errors.iter().any(|e| e.contains("misses disabledAlpha")));
    assert!(loaded
        .errors
        .iter()
        .any(|e| e.contains("colors misses WindowBg")));
    assert!(loaded.themes.is_empty());
}

#[test]
fn gallery_renders_every_theme() {
    let loaded = load_feed(FEED);
    let html = export_gallery_html(&loaded.themes);
    assert!(html.contains("<!doctype html>"));
    assert!(html.contains("ImThemes.rs gallery"));
    assert_eq!(html.matches("<article class=\"card\"").count(), 48);
    assert!(html.contains("<h2>Classic</h2>"));
    assert!(html.contains("<option value=\"dark\">dark</option>"));
    // HTML must remain balanced after escaping hostile text.
    let mut evil = loaded.themes[0].clone();
    evil.name = "<script>alert(1)</script>".to_string();
    let html = export_gallery_html(&[evil]);
    assert!(!html.contains("<script>alert(1)</script>"));
    assert!(html.contains("&lt;script&gt;alert(1)&lt;/script&gt;"));
}

#[test]
fn cli_smoke() {
    let bin = env!("CARGO_BIN_EXE_imthemes-rs");
    let feed = concat!(env!("CARGO_MANIFEST_DIR"), "/themes.toml");

    let out = Command::new(bin)
        .args(["validate", "--path", feed])
        .output()
        .unwrap();
    assert!(out.status.success());
    assert!(String::from_utf8_lossy(&out.stdout).contains("All themes are valid :]"));

    let out = Command::new(bin).args(["list", "--sort", "date", "--path", feed]).output().unwrap();
    assert!(out.status.success());
    let stdout = String::from_utf8_lossy(&out.stdout);
    assert!(stdout.contains("48 theme(s) shown / 48 in feed"));

    let out = Command::new(bin)
        .args(["export", "Classic", "--format", "rust", "--path", feed])
        .output()
        .unwrap();
    assert!(out.status.success());
    assert!(String::from_utf8_lossy(&out.stdout).contains("pub fn apply(style: &mut Style)"));

    let out = Command::new(bin)
        .args(["show", "Dark", "--path", feed])
        .output()
        .unwrap();
    assert!(out.status.success());
    assert!(String::from_utf8_lossy(&out.stdout).contains("[colors]"));
}
