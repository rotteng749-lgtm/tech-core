//! imthemes-rs — Rust remake of [Patitotective/ImThemes](https://github.com/Patitotective/ImThemes).
//!
//! Parses the community `themes.toml` feed, validates every field/colour the same
//! way the upstream Nim validator does, and exports themes for:
//!
//! - Rust (`imgui` 0.12 `Style` / `StyleColor` / `Direction`)
//! - C++ (Dear ImGui `ImGuiStyle`)
//! - C# (ImGui.NET `ImGuiStyle`)
//! - TOML (publish-ready `[[themes]]` block) and JSON
//! - HTML gallery (offline browser/preview, the replacement for the Nim GUI)

use std::fmt::Write as _;

/// The 53 `ImGuiCol_*` names, in upstream `ImThemes` / Dear ImGui enum order.
pub const COLOR_NAMES: [&str; 53] = [
    "Text",
    "TextDisabled",
    "WindowBg",
    "ChildBg",
    "PopupBg",
    "Border",
    "BorderShadow",
    "FrameBg",
    "FrameBgHovered",
    "FrameBgActive",
    "TitleBg",
    "TitleBgActive",
    "TitleBgCollapsed",
    "MenuBarBg",
    "ScrollbarBg",
    "ScrollbarGrab",
    "ScrollbarGrabHovered",
    "ScrollbarGrabActive",
    "CheckMark",
    "SliderGrab",
    "SliderGrabActive",
    "Button",
    "ButtonHovered",
    "ButtonActive",
    "Header",
    "HeaderHovered",
    "HeaderActive",
    "Separator",
    "SeparatorHovered",
    "SeparatorActive",
    "ResizeGrip",
    "ResizeGripHovered",
    "ResizeGripActive",
    "Tab",
    "TabHovered",
    "TabActive",
    "TabUnfocused",
    "TabUnfocusedActive",
    "PlotLines",
    "PlotLinesHovered",
    "PlotHistogram",
    "PlotHistogramHovered",
    "TableHeaderBg",
    "TableBorderStrong",
    "TableBorderLight",
    "TableRowBg",
    "TableRowBgAlt",
    "TextSelectedBg",
    "DragDropTarget",
    "NavHighlight",
    "NavWindowingHighlight",
    "NavWindowingDimBg",
    "ModalWindowDimBg",
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    Float,
    Vec2,
    Dir,
}

/// The 30 non-colour `ImGuiStyle` properties used by the ImThemes feed.
pub const STYLE_KEYS: [(&str, Kind); 30] = [
    ("alpha", Kind::Float),
    ("disabledAlpha", Kind::Float),
    ("windowPadding", Kind::Vec2),
    ("windowRounding", Kind::Float),
    ("windowBorderSize", Kind::Float),
    ("windowMinSize", Kind::Vec2),
    ("windowTitleAlign", Kind::Vec2),
    ("windowMenuButtonPosition", Kind::Dir),
    ("childRounding", Kind::Float),
    ("childBorderSize", Kind::Float),
    ("popupRounding", Kind::Float),
    ("popupBorderSize", Kind::Float),
    ("framePadding", Kind::Vec2),
    ("frameRounding", Kind::Float),
    ("frameBorderSize", Kind::Float),
    ("itemSpacing", Kind::Vec2),
    ("itemInnerSpacing", Kind::Vec2),
    ("cellPadding", Kind::Vec2),
    ("indentSpacing", Kind::Float),
    ("columnsMinSpacing", Kind::Float),
    ("scrollbarSize", Kind::Float),
    ("scrollbarRounding", Kind::Float),
    ("grabMinSize", Kind::Float),
    ("grabRounding", Kind::Float),
    ("tabRounding", Kind::Float),
    ("tabBorderSize", Kind::Float),
    ("tabMinWidthForCloseButton", Kind::Float),
    ("colorButtonPosition", Kind::Dir),
    ("buttonTextAlign", Kind::Vec2),
    ("selectableTextAlign", Kind::Vec2),
];

#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Color {
    pub r: u8,
    pub g: u8,
    pub b: u8,
    pub a: f32,
}

impl Color {
    /// Normalised RGBA in the `0.0..=1.0` range Dear ImGui expects.
    pub fn normalized(&self) -> [f32; 4] {
        [
            self.r as f32 / 255.0,
            self.g as f32 / 255.0,
            self.b as f32 / 255.0,
            self.a,
        ]
    }

    pub fn css_rgba(&self) -> String {
        format!(
            "rgba({}, {}, {}, {})",
            self.r,
            self.g,
            self.b,
            f32_lit(self.a)
        )
    }

    pub fn hex_rgb(&self) -> String {
        format!("#{:02x}{:02x}{:02x}", self.r, self.g, self.b)
    }
}

#[derive(Clone, Debug, PartialEq)]
pub enum PropValue {
    Float(f32),
    Vec2([f32; 2]),
    Dir(String),
}

#[derive(Clone, Debug, PartialEq)]
pub struct Style {
    /// Always in `STYLE_KEYS` order for a valid theme.
    pub props: Vec<(&'static str, PropValue)>,
    /// Always in `COLOR_NAMES` order for a valid theme.
    pub colors: Vec<(String, Color)>,
}

impl Style {
    pub fn color(&self, name: &str) -> Color {
        self.colors
            .iter()
            .find(|(n, _)| n == name)
            .map(|(_, c)| *c)
            .unwrap_or(Color {
                r: 0,
                g: 0,
                b: 0,
                a: 0.0,
            })
    }

    pub fn f32(&self, key: &str) -> f32 {
        self.props
            .iter()
            .find(|(k, _)| *k == key)
            .and_then(|(_, v)| match v {
                PropValue::Float(f) => Some(*f),
                _ => None,
            })
            .unwrap_or(0.0)
    }

    pub fn vec2(&self, key: &str) -> [f32; 2] {
        self.props
            .iter()
            .find(|(k, _)| *k == key)
            .and_then(|(_, v)| match v {
                PropValue::Vec2(v) => Some(*v),
                _ => None,
            })
            .unwrap_or([0.0, 0.0])
    }
}

#[derive(Clone, Debug, PartialEq)]
pub struct Theme {
    pub name: String,
    pub author: String,
    pub description: String,
    pub tags: Vec<String>,
    pub date: String,
    pub forked_from: Option<String>,
    pub style: Style,
}

#[derive(Clone, Debug, Default)]
pub struct Loaded {
    /// Only themes that passed validation.
    pub themes: Vec<Theme>,
    pub errors: Vec<String>,
    pub warnings: Vec<String>,
}

impl Loaded {
    pub fn ok(&self) -> bool {
        self.errors.is_empty()
    }
}

fn type_name(v: &toml::Value) -> &'static str {
    match v {
        toml::Value::String(_) => "string",
        toml::Value::Integer(_) => "integer",
        toml::Value::Float(_) => "float",
        toml::Value::Boolean(_) => "boolean",
        toml::Value::Datetime(_) => "datetime",
        toml::Value::Array(_) => "array",
        toml::Value::Table(_) => "table",
    }
}

fn as_f32(v: &toml::Value) -> Option<f32> {
    match v {
        toml::Value::Float(f) => Some(*f as f32),
        toml::Value::Integer(i) => Some(*i as f32),
        _ => None,
    }
}

fn req_string(
    tbl: &toml::Table,
    key: &str,
    label: &str,
    errs: &mut Vec<String>,
    warns: &mut Vec<String>,
) -> String {
    match tbl.get(key) {
        None => {
            errs.push(format!("E: {label} has no {key}"));
            String::new()
        }
        Some(toml::Value::String(s)) => {
            if s.is_empty() {
                warns.push(format!("W: {label}'s {key} is empty"));
            }
            s.clone()
        }
        Some(other) => {
            errs.push(format!(
                "E: {label}'s {key} is of type {} expected string",
                type_name(other)
            ));
            String::new()
        }
    }
}

fn opt_string(
    tbl: &toml::Table,
    key: &str,
    label: &str,
    errs: &mut Vec<String>,
) -> Option<String> {
    match tbl.get(key) {
        None => None,
        Some(toml::Value::String(s)) => Some(s.clone()),
        Some(other) => {
            errs.push(format!(
                "E: {label}'s {key} is of type {} expected string",
                type_name(other)
            ));
            None
        }
    }
}

fn req_tags(
    tbl: &toml::Table,
    label: &str,
    errs: &mut Vec<String>,
    warns: &mut Vec<String>,
) -> Vec<String> {
    match tbl.get("tags") {
        None => {
            errs.push(format!("E: {label} has no tags"));
            vec![]
        }
        Some(toml::Value::Array(items)) => {
            if items.is_empty() {
                warns.push(format!("W: {label}'s tags is empty"));
            }
            let mut tags = Vec::with_capacity(items.len());
            for item in items {
                match item {
                    toml::Value::String(s) => tags.push(s.clone()),
                    other => errs.push(format!(
                        "E: {label}'s tags entry is of type {} expected string",
                        type_name(other)
                    )),
                }
            }
            tags
        }
        Some(other) => {
            errs.push(format!(
                "E: {label}'s tags is of type {} expected array",
                type_name(other)
            ));
            vec![]
        }
    }
}

fn req_date(tbl: &toml::Table, label: &str, errs: &mut Vec<String>) -> String {
    match tbl.get("date") {
        Some(toml::Value::Datetime(d)) => d.to_string(),
        Some(other) => {
            errs.push(format!(
                "E: {label}'s date is of type {} expected datetime",
                type_name(other)
            ));
            String::new()
        }
        None => {
            errs.push(format!("E: {label} has no date"));
            String::new()
        }
    }
}

fn parse_rgba(s: &str) -> Option<Color> {
    let inner = s.trim().strip_prefix("rgba(")?.strip_suffix(')')?;
    let parts: Vec<&str> = inner.split(',').collect();
    if parts.len() != 4 {
        return None;
    }
    let r = parts[0].trim().parse::<f32>().ok()?;
    let g = parts[1].trim().parse::<f32>().ok()?;
    let b = parts[2].trim().parse::<f32>().ok()?;
    let a = parts[3].trim().parse::<f32>().ok()?;
    if !(0.0..=255.0).contains(&r)
        || !(0.0..=255.0).contains(&g)
        || !(0.0..=255.0).contains(&b)
        || !(0.0..=1.0).contains(&a)
    {
        return None;
    }
    Some(Color {
        r: r.round() as u8,
        g: g.round() as u8,
        b: b.round() as u8,
        a,
    })
}

fn parse_style(
    style: &toml::Table,
    label: &str,
    errs: &mut Vec<String>,
    warns: &mut Vec<String>,
) -> Style {
    let mut props = Vec::with_capacity(STYLE_KEYS.len());

    for (key, kind) in STYLE_KEYS {
        let Some(value) = style.get(key) else {
            errs.push(format!("E: {label}'s style misses {key} property"));
            continue;
        };
        match kind {
            Kind::Float => match as_f32(value) {
                Some(f) => props.push((key, PropValue::Float(f))),
                None => errs.push(format!(
                    "E: {label}'s style {key} is of type {} expected float",
                    type_name(value)
                )),
            },
            Kind::Vec2 => {
                let parsed = value.as_array().and_then(|arr| {
                    if arr.len() != 2 {
                        return None;
                    }
                    Some([as_f32(&arr[0])?, as_f32(&arr[1])?])
                });
                match parsed {
                    Some(v) => props.push((key, PropValue::Vec2(v))),
                    None => errs.push(format!(
                        "E: {label}'s style {key} must be [float, float]"
                    )),
                }
            }
            Kind::Dir => match value.as_str() {
                Some(d) if matches!(d, "Left" | "Right" | "None") => {
                    props.push((key, PropValue::Dir(d.to_string())))
                }
                Some(d) => errs.push(format!(
                    "E: {label}'s style {key} has invalid direction '{d}' (Left|Right|None)"
                )),
                None => errs.push(format!(
                    "E: {label}'s style {key} is of type {} expected string direction",
                    type_name(value)
                )),
            },
        }
    }

    for key in style.keys() {
        if key != "colors" && !STYLE_KEYS.iter().any(|(k, _)| k == key) {
            warns.push(format!("W: {label}'s style has unknown property {key}"));
        }
    }

    let mut colors = Vec::with_capacity(COLOR_NAMES.len());
    match style.get("colors") {
        None => errs.push(format!("E: {label}'s style misses colors table")),
        Some(toml::Value::Table(ctbl)) => {
            for name in COLOR_NAMES {
                match ctbl.get(name) {
                    None => errs.push(format!(
                        "E: {label}'s style colors misses {name} color"
                    )),
                    Some(toml::Value::String(s)) => match parse_rgba(s) {
                        Some(c) => colors.push((name.to_string(), c)),
                        None => errs.push(format!(
                            "E: {label}'s style colors {name} is not a valid rgba(r, g, b, a): {s}"
                        )),
                    },
                    Some(other) => errs.push(format!(
                        "E: {label}'s style colors {name} is of type {} expected string",
                        type_name(other)
                    )),
                }
            }
            for key in ctbl.keys() {
                if !COLOR_NAMES.contains(&key.as_str()) {
                    warns.push(format!(
                        "W: {label}'s style colors has unknown color {key}"
                    ));
                }
            }
        }
        Some(other) => errs.push(format!(
            "E: {label}'s style colors is of type {} expected table",
            type_name(other)
        )),
    }

    Style { props, colors }
}

/// Parse and validate a `themes.toml` feed. Errors are collected rather than
/// short-circuiting, matching the upstream Nim validator.
pub fn load_feed(src: &str) -> Loaded {
    let mut out = Loaded::default();

    let root: toml::Value = match toml::from_str(src) {
        Ok(v) => v,
        Err(e) => {
            out.errors
                .push(format!("E: Could not parse themes.toml: {e}"));
            return out;
        }
    };

    let Some(themes_val) = root.get("themes") else {
        out.errors
            .push("E: Could not find the themes key in themes.toml".to_string());
        return out;
    };
    let Some(arr) = themes_val.as_array() else {
        out.errors
            .push("E: The themes key is not an array of tables".to_string());
        return out;
    };

    let mut seen: Vec<String> = Vec::new();
    for (idx, item) in arr.iter().enumerate() {
        let Some(tbl) = item.as_table() else {
            out.errors
                .push(format!("E: theme at index {idx} is not a table"));
            continue;
        };

        let raw_name = tbl
            .get("name")
            .and_then(|v| v.as_str())
            .unwrap_or_default()
            .to_string();
        let label = if raw_name.is_empty() {
            format!("theme at index {idx}")
        } else {
            format!("{raw_name} theme at index {idx}")
        };

        let errs_before = out.errors.len();

        if !raw_name.is_empty() {
            if raw_name.trim() != raw_name {
                out.warnings.push(format!(
                    "W: {label}'s name has trailing or leading whitespaces"
                ));
            }
            if seen.iter().any(|n| n == &raw_name) {
                out.errors
                    .push(format!("E: repeated name {raw_name}"));
            } else {
                seen.push(raw_name.clone());
            }
        }

        let name = req_string(tbl, "name", &label, &mut out.errors, &mut out.warnings);
        let author = req_string(tbl, "author", &label, &mut out.errors, &mut out.warnings);
        let description = req_string(
            tbl,
            "description",
            &label,
            &mut out.errors,
            &mut out.warnings,
        );
        let tags = req_tags(tbl, &label, &mut out.errors, &mut out.warnings);
        let date = req_date(tbl, &label, &mut out.errors);
        let forked_from = opt_string(tbl, "forkedFrom", &label, &mut out.errors);

        let style = match tbl.get("style") {
            Some(toml::Value::Table(st)) => {
                parse_style(st, &label, &mut out.errors, &mut out.warnings)
            }
            Some(other) => {
                out.errors.push(format!(
                    "E: {label}'s style is of type {} expected table",
                    type_name(other)
                ));
                Style {
                    props: vec![],
                    colors: vec![],
                }
            }
            None => {
                out.errors.push(format!("E: {label} has no style"));
                Style {
                    props: vec![],
                    colors: vec![],
                }
            }
        };

        if out.errors.len() == errs_before {
            out.themes.push(Theme {
                name,
                author,
                description,
                tags,
                date,
                forked_from,
                style,
            });
        }
    }

    out
}

pub fn find_theme<'a>(themes: &'a [Theme], query: &str) -> Option<&'a Theme> {
    themes
        .iter()
        .find(|t| t.name == query)
        .or_else(|| themes.iter().find(|t| t.name.eq_ignore_ascii_case(query)))
}

// ---------------------------------------------------------------------------
// Export helpers
// ---------------------------------------------------------------------------

pub fn camel_to_snake(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 4);
    for (i, ch) in s.chars().enumerate() {
        if ch.is_ascii_uppercase() {
            if i > 0 {
                out.push('_');
            }
            out.push(ch.to_ascii_lowercase());
        } else {
            out.push(ch);
        }
    }
    out
}

pub fn pascal_case(s: &str) -> String {
    let mut chars = s.chars();
    match chars.next() {
        Some(first) => first.to_ascii_uppercase().to_string() + chars.as_str(),
        None => String::new(),
    }
}

/// Shortest `f32` literal that always contains a decimal point (`1` -> `1.0`).
pub fn f32_lit(v: f32) -> String {
    let s = format!("{v}");
    if s.contains('.') || s.contains('e') || s.contains('E') || s.contains("inf") || s.contains("NaN") {
        s
    } else {
        format!("{s}.0")
    }
}

fn cpp_f32(v: f32) -> String {
    format!("{}f", f32_lit(v))
}

fn toml_string(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 2);
    out.push('"');
    for ch in s.chars() {
        match ch {
            '\\' => out.push_str("\\\\"),
            '"' => out.push_str("\\\""),
            '\n' => out.push_str("\\n"),
            '\r' => out.push_str("\\r"),
            '\t' => out.push_str("\\t"),
            c if (c as u32) < 0x20 => {
                let _ = write!(out, "\\u{:04x}", c as u32);
            }
            c => out.push(c),
        }
    }
    out.push('"');
    out
}

fn json_string(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 2);
    out.push('"');
    for ch in s.chars() {
        match ch {
            '\\' => out.push_str("\\\\"),
            '"' => out.push_str("\\\""),
            '\n' => out.push_str("\\n"),
            '\r' => out.push_str("\\r"),
            '\t' => out.push_str("\\t"),
            c if (c as u32) < 0x20 => {
                let _ = write!(out, "\\u{:04x}", c as u32);
            }
            c => out.push(c),
        }
    }
    out.push('"');
    out
}

fn comment_safe(s: &str) -> String {
    s.replace(['\n', '\r'], " ")
}

/// Export a theme as a Rust function for `imgui` 0.12 (`imgui-rs`).
pub fn export_rust(theme: &Theme) -> String {
    let mut s = String::new();
    let _ = writeln!(
        s,
        "// Generated by imthemes-rs — \"{}\" by {}",
        comment_safe(&theme.name),
        comment_safe(&theme.author)
    );
    s.push_str("// Usage: apply(ctx.style_mut());  // imgui 0.12 Context::style_mut()\n");
    s.push_str("use imgui::{Direction, Style, StyleColor};\n\n");
    s.push_str("pub fn apply(style: &mut Style) {\n");

    for (key, value) in &theme.style.props {
        let key: &str = key;
        let field = camel_to_snake(key);
        match value {
            PropValue::Float(f) => {
                let _ = writeln!(s, "    style.{field} = {};", f32_lit(*f));
            }
            PropValue::Vec2(v) => {
                let _ = writeln!(
                    s,
                    "    style.{field} = [{}, {}];",
                    f32_lit(v[0]),
                    f32_lit(v[1])
                );
            }
            PropValue::Dir(d) => {
                let _ = writeln!(s, "    style.{field} = Direction::{d};");
            }
        }
    }

    for (name, color) in &theme.style.colors {
        let c = color.normalized();
        let _ = writeln!(
            s,
            "    style[StyleColor::{name}] = [{}, {}, {}, {}];",
            f32_lit(c[0]),
            f32_lit(c[1]),
            f32_lit(c[2]),
            f32_lit(c[3])
        );
    }

    s.push_str("}\n");
    s
}

/// Export a theme as a Dear ImGui C++ `SetupImGuiStyle()` function.
pub fn export_cpp(theme: &Theme) -> String {
    let mut s = String::new();
    let _ = writeln!(
        s,
        "// Generated by imthemes-rs — \"{}\" by {}",
        comment_safe(&theme.name),
        comment_safe(&theme.author)
    );
    s.push_str("// Call SetupImGuiStyle() after ImGui::CreateContext().\n");
    s.push_str("void SetupImGuiStyle()\n{\n");
    s.push_str("    ImGuiStyle& style = ImGui::GetStyle();\n\n");

    for (key, value) in &theme.style.props {
        let field = pascal_case(key);
        match value {
            PropValue::Float(f) => {
                let _ = writeln!(s, "    style.{field} = {};", cpp_f32(*f));
            }
            PropValue::Vec2(v) => {
                let _ = writeln!(
                    s,
                    "    style.{field} = ImVec2({}, {});",
                    cpp_f32(v[0]),
                    cpp_f32(v[1])
                );
            }
            PropValue::Dir(d) => {
                let _ = writeln!(s, "    style.{field} = ImGuiDir_{d};");
            }
        }
    }

    s.push('\n');
    for (name, color) in &theme.style.colors {
        let c = color.normalized();
        let _ = writeln!(
            s,
            "    style.Colors[ImGuiCol_{name}] = ImVec4({}, {}, {}, {});",
            cpp_f32(c[0]),
            cpp_f32(c[1]),
            cpp_f32(c[2]),
            cpp_f32(c[3])
        );
    }
    s.push_str("}\n");
    s
}

/// Export a theme as an ImGui.NET (C#) `SetupImGuiStyle()` function.
pub fn export_csharp(theme: &Theme) -> String {
    let mut s = String::new();
    let _ = writeln!(
        s,
        "// Generated by imthemes-rs — \"{}\" by {}",
        comment_safe(&theme.name),
        comment_safe(&theme.author)
    );
    s.push_str("public static void SetupImGuiStyle()\n{\n");
    s.push_str("    var style = ImGuiNET.ImGui.GetStyle();\n\n");

    for (key, value) in &theme.style.props {
        let field = pascal_case(key);
        match value {
            PropValue::Float(f) => {
                let _ = writeln!(s, "    style.{field} = {};", cpp_f32(*f));
            }
            PropValue::Vec2(v) => {
                let _ = writeln!(
                    s,
                    "    style.{field} = new Vector2({}, {});",
                    cpp_f32(v[0]),
                    cpp_f32(v[1])
                );
            }
            PropValue::Dir(d) => {
                let _ = writeln!(s, "    style.{field} = ImGuiDir.{d};");
            }
        }
    }

    s.push('\n');
    for (name, color) in &theme.style.colors {
        let c = color.normalized();
        let _ = writeln!(
            s,
            "    style.Colors[(int)ImGuiCol.{name}] = new Vector4({}, {}, {}, {});",
            cpp_f32(c[0]),
            cpp_f32(c[1]),
            cpp_f32(c[2]),
            cpp_f32(c[3])
        );
    }
    s.push_str("}\n");
    s
}

/// Export a theme as a publish-ready `[[themes]]` TOML block.
pub fn export_toml(theme: &Theme) -> String {
    let mut s = String::new();
    s.push_str("[[themes]]\n");
    let _ = writeln!(s, "name = {}", toml_string(&theme.name));
    let _ = writeln!(s, "author = {}", toml_string(&theme.author));
    let _ = writeln!(s, "description = {}", toml_string(&theme.description));
    let tags = theme
        .tags
        .iter()
        .map(|t| toml_string(t))
        .collect::<Vec<_>>()
        .join(", ");
    let _ = writeln!(s, "tags = [{tags}]");
    let _ = writeln!(s, "date = {}", theme.date);
    if let Some(forked) = &theme.forked_from {
        let _ = writeln!(s, "forkedFrom = {}", toml_string(forked));
    }
    s.push_str("\n[themes.style]\n");
    for (key, value) in &theme.style.props {
        match value {
            PropValue::Float(f) => {
                let _ = writeln!(s, "{key} = {}", f32_lit(*f));
            }
            PropValue::Vec2(v) => {
                let _ = writeln!(s, "{key} = [{}, {}]", f32_lit(v[0]), f32_lit(v[1]));
            }
            PropValue::Dir(d) => {
                let _ = writeln!(s, "{key} = {}", toml_string(d));
            }
        }
    }
    s.push_str("\n[themes.style.colors]\n");
    for (name, color) in &theme.style.colors {
        let _ = writeln!(
            s,
            "{name} = \"rgba({}, {}, {}, {})\"",
            color.r,
            color.g,
            color.b,
            f32_lit(color.a)
        );
    }
    s
}

/// Export a theme as pretty JSON (normalised 0..1 colours).
pub fn export_json(theme: &Theme) -> String {
    let mut s = String::new();
    s.push_str("{\n");
    let _ = writeln!(s, "  \"name\": {},", json_string(&theme.name));
    let _ = writeln!(s, "  \"author\": {},", json_string(&theme.author));
    let _ = writeln!(s, "  \"description\": {},", json_string(&theme.description));
    let tags = theme
        .tags
        .iter()
        .map(|t| json_string(t))
        .collect::<Vec<_>>()
        .join(", ");
    let _ = writeln!(s, "  \"tags\": [{tags}],");
    let _ = writeln!(s, "  \"date\": {},", json_string(&theme.date));
    if let Some(forked) = &theme.forked_from {
        let _ = writeln!(s, "  \"forkedFrom\": {},", json_string(forked));
    }
    s.push_str("  \"style\": {\n");
    for (key, value) in &theme.style.props {
        let k = json_string(key);
        match value {
            PropValue::Float(f) => {
                let _ = writeln!(s, "    {k}: {},", f32_lit(*f));
            }
            PropValue::Vec2(v) => {
                let _ = writeln!(s, "    {k}: [{}, {}],", f32_lit(v[0]), f32_lit(v[1]));
            }
            PropValue::Dir(d) => {
                let _ = writeln!(s, "    {k}: {},", json_string(d));
            }
        }
    }
    s.push_str("    \"colors\": {\n");
    for (i, (name, color)) in theme.style.colors.iter().enumerate() {
        let c = color.normalized();
        let comma = if i + 1 == theme.style.colors.len() {
            ""
        } else {
            ","
        };
        let _ = writeln!(
            s,
            "      {}: [{}, {}, {}, {}]{}",
            json_string(name),
            f32_lit(c[0]),
            f32_lit(c[1]),
            f32_lit(c[2]),
            f32_lit(c[3]),
            comma
        );
    }
    s.push_str("    }\n  }\n}\n");
    s
}

// ---------------------------------------------------------------------------
// HTML gallery (remake of the ImThemes browse view)
// ---------------------------------------------------------------------------

fn html_escape(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 8);
    for ch in s.chars() {
        match ch {
            '&' => out.push_str("&amp;"),
            '<' => out.push_str("&lt;"),
            '>' => out.push_str("&gt;"),
            '"' => out.push_str("&quot;"),
            '\'' => out.push_str("&#39;"),
            c => out.push(c),
        }
    }
    out
}

const GALLERY_HEAD: &str = r##"<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ImThemes.rs gallery</title>
<style>
  :root { color-scheme: dark; }
  * { box-sizing: border-box; }
  body { margin: 0; font-family: system-ui, -apple-system, "Segoe UI", sans-serif; background: #0f1116; color: #e6e8ee; }
  header.top { position: sticky; top: 0; z-index: 10; display: flex; flex-wrap: wrap; gap: 10px; align-items: center; padding: 14px 20px; background: rgba(15,17,22,.94); border-bottom: 1px solid #262a35; backdrop-filter: blur(8px); }
  header.top h1 { margin: 0; font-size: 17px; letter-spacing: .02em; }
  header.top input, header.top select { background: #1a1e27; color: #e6e8ee; border: 1px solid #313746; border-radius: 7px; padding: 7px 10px; font: inherit; font-size: 13px; }
  header.top input { min-width: 240px; }
  #count { margin-left: auto; font-size: 12px; color: #8d96a8; }
  main { display: grid; grid-template-columns: repeat(auto-fill, minmax(360px, 1fr)); gap: 16px; padding: 18px 20px 60px; }
  .card { background: #151922; border: 1px solid #262b37; border-radius: 12px; padding: 14px; display: flex; flex-direction: column; gap: 10px; }
  .card header { display: flex; justify-content: space-between; gap: 8px; align-items: baseline; }
  .card h2 { margin: 0; font-size: 15px; }
  .card .by { color: #8d96a8; font-size: 12px; margin-left: 6px; }
  .card .date { color: #6f788a; font-size: 11px; white-space: nowrap; }
  .card .desc { margin: 0; color: #aab2c2; font-size: 12px; min-height: 15px; }
  .tags { display: flex; flex-wrap: wrap; gap: 5px; }
  .tag { font-size: 10px; padding: 2px 7px; border-radius: 999px; background: #222836; color: #9fb0cc; border: 1px solid #2e3648; }
  .stage { border-radius: 9px; padding: 18px; background: repeating-conic-gradient(#1d2230 0% 25%, #252b3b 0% 50%) 50% / 22px 22px; }
  .window { overflow: hidden; border-style: solid; }
  .titlebar { font-size: 12px; font-weight: 600; padding: 6px 9px; }
  .body { padding: 10px; display: flex; flex-direction: column; gap: 8px; font-size: 12px; }
  .slider-row { display: flex; align-items: center; gap: 8px; }
  .slider-track { flex: 1; height: 10px; overflow: hidden; }
  .slider-fill { height: 100%; width: 58%; }
  .btn-row { display: flex; gap: 6px; }
  .btn-row button { font: inherit; font-size: 11px; border: 0; padding: 4px 10px; cursor: default; }
  .check { display: flex; align-items: center; gap: 6px; }
  .check .box { width: 11px; height: 11px; display: inline-block; }
  .swatches { display: grid; grid-template-columns: repeat(12, 1fr); gap: 4px; }
  .sw { height: 16px; border-radius: 4px; border: 1px solid rgba(255,255,255,.12); }
  details { font-size: 12px; color: #9aa4b6; }
  details summary { cursor: pointer; }
  .palette { display: grid; grid-template-columns: repeat(auto-fill, minmax(140px, 1fr)); gap: 4px; margin-top: 8px; }
  .pal { display: flex; align-items: center; gap: 6px; font-size: 10px; color: #9aa4b6; }
  .pal i { width: 14px; height: 14px; border-radius: 3px; border: 1px solid rgba(255,255,255,.14); flex: none; }
  pre { background: #10141c; border: 1px solid #232936; border-radius: 6px; padding: 8px; overflow: auto; font-size: 11px; color: #93a1b8; margin: 8px 0 0; }
</style>
</head>
<body>
<header class="top">
  <h1>ImThemes.rs gallery</h1>
  <input id="q" type="search" placeholder="Search name / author / tag / description…">
  <select id="tag">__OPTIONS__</select>
  <span id="count">__COUNT__ themes</span>
</header>
<main id="grid">
"##;

const GALLERY_FOOT: &str = r##"</main>
<script>
const q = document.getElementById('q');
const tagSel = document.getElementById('tag');
const cards = [...document.querySelectorAll('.card')];
const countEl = document.getElementById('count');
function apply() {
  const query = q.value.trim().toLowerCase();
  const tag = tagSel.value;
  let shown = 0;
  for (const card of cards) {
    const okQuery = !query || card.dataset.search.includes(query);
    const tags = (card.dataset.tags || '').split(' ').filter(Boolean);
    const okTag = !tag || tags.includes(tag);
    const on = okQuery && okTag;
    card.style.display = on ? '' : 'none';
    if (on) shown++;
  }
  countEl.textContent = shown + ' / ' + cards.length + ' themes';
}
q.addEventListener('input', apply);
tagSel.addEventListener('change', apply);
apply();
</script>
</body>
</html>
"##;

const GALLERY_SWATCHES: [&str; 12] = [
    "Text",
    "WindowBg",
    "TitleBgActive",
    "FrameBg",
    "Button",
    "ButtonHovered",
    "ButtonActive",
    "Header",
    "Tab",
    "SliderGrab",
    "CheckMark",
    "PlotLines",
];

fn palette_card(theme: &Theme) -> String {
    let st = &theme.style;
    let col = |name: &str| st.color(name);

    let tags_attr = html_escape(&theme.tags.join(" "));
    let search = html_escape(
        &format!(
            "{} {} {} {} {}",
            theme.name,
            theme.author,
            theme.description,
            theme.tags.join(" "),
            theme.date
        )
        .to_lowercase(),
    );

    let mut s = String::new();
    let _ = writeln!(
        s,
        r#"<article class="card" data-tags="{}" data-search="{}">
  <header>
    <div><h2>{}</h2><span class="by">{}</span></div>
    <span class="date">{}</span>
  </header>
  <p class="desc">{}</p>
  <div class="tags">{}</div>"#,
        tags_attr,
        search,
        html_escape(&theme.name),
        html_escape(&theme.author),
        html_escape(&theme.date),
        html_escape(&theme.description),
        theme
            .tags
            .iter()
            .map(|t| format!("<span class=\"tag\">{}</span>", html_escape(t)))
            .collect::<Vec<_>>()
            .join("")
    );

    let win_round = f32_lit(st.f32("windowRounding"));
    let frame_round = f32_lit(st.f32("frameRounding"));
    let pad = st.vec2("windowPadding");

    let _ = writeln!(
        s,
        r#"  <div class="stage">
    <div class="window" style="background:{};border-color:{};border-width:{}px;border-radius:{}px;color:{};">
      <div class="titlebar" style="background:{};border-radius:{}px;">Dear ImGui</div>
      <div class="body" style="padding:{}px {}px;background:{};">
        <div class="slider-row">
          <span>Slider</span>
          <div class="slider-track" style="background:{};border-radius:{}px;"><div class="slider-fill" style="background:{};border-radius:{}px;"></div></div>
        </div>
        <div class="btn-row">
          <button style="background:{};color:{};border-radius:{}px;">Button</button>
          <button style="background:{};color:{};border-radius:{}px;">Hovered</button>
        </div>
        <label class="check"><span class="box" style="background:{};border-radius:{}px;"></span>Checkbox</label>
      </div>
    </div>
  </div>"#,
        col("WindowBg").css_rgba(),
        col("Border").css_rgba(),
        f32_lit(st.f32("windowBorderSize")),
        win_round,
        col("Text").css_rgba(),
        col("TitleBgActive").css_rgba(),
        win_round,
        f32_lit(pad[0]),
        f32_lit(pad[1]),
        col("ChildBg").css_rgba(),
        col("FrameBg").css_rgba(),
        frame_round,
        col("SliderGrab").css_rgba(),
        frame_round,
        col("Button").css_rgba(),
        col("Text").css_rgba(),
        frame_round,
        col("ButtonHovered").css_rgba(),
        col("Text").css_rgba(),
        frame_round,
        col("CheckMark").css_rgba(),
        frame_round
    );

    s.push_str("  <div class=\"swatches\">");
    for name in GALLERY_SWATCHES {
        let c = col(name);
        let _ = write!(
            s,
            "<span class=\"sw\" title=\"{} {}\" style=\"background:{}\"></span>",
            name,
            c.css_rgba(),
            c.css_rgba()
        );
    }
    s.push_str("</div>\n");

    s.push_str("  <details><summary>All 53 colors + style</summary><div class=\"palette\">");
    for (name, c) in &st.colors {
        let _ = write!(
            s,
            "<span class=\"pal\" title=\"{} {} {}\"><i style=\"background:{}\"></i>{}</span>",
            name,
            c.hex_rgb(),
            c.css_rgba(),
            c.css_rgba(),
            name
        );
    }
    s.push_str("</div><pre>");
    for (key, value) in &st.props {
        let line = match value {
            PropValue::Float(f) => format!("{key} = {}\n", f32_lit(*f)),
            PropValue::Vec2(v) => format!("{key} = [{}, {}]\n", f32_lit(v[0]), f32_lit(v[1])),
            PropValue::Dir(d) => format!("{key} = {d}\n"),
        };
        s.push_str(&html_escape(&line));
    }
    s.push_str("</pre></details>\n</article>\n");
    s
}

/// Render a standalone HTML gallery of every theme (search + tag filter,
/// simulated ImGui window preview, full 53-colour palette).
pub fn export_gallery_html(themes: &[Theme]) -> String {
    let mut tag_set: Vec<String> = themes
        .iter()
        .flat_map(|t| t.tags.iter().cloned())
        .collect();
    tag_set.sort();
    tag_set.dedup();

    let mut options = String::from("<option value=\"\">All tags</option>");
    for tag in &tag_set {
        let esc = html_escape(tag);
        let _ = write!(options, "<option value=\"{esc}\">{esc}</option>");
    }

    let mut out = GALLERY_HEAD
        .replace("__OPTIONS__", &options)
        .replace("__COUNT__", &themes.len().to_string());
    for theme in themes {
        out.push_str(&palette_card(theme));
    }
    out.push_str(GALLERY_FOOT);
    out
}

#[cfg(test)]
mod tests {
    use super::*;

    const EMBEDDED: &str = include_str!("../themes.toml");

    #[test]
    fn embedded_feed_is_valid() {
        let loaded = load_feed(EMBEDDED);
        assert!(
            loaded.errors.is_empty(),
            "unexpected errors: {:?}",
            loaded.errors
        );
        assert_eq!(loaded.themes.len(), 48);
        assert_eq!(COLOR_NAMES.len(), 53);
        assert_eq!(STYLE_KEYS.len(), 30);
    }
}
