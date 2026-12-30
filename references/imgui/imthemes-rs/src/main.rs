use std::collections::HashSet;
use std::fs;
use std::path::Path;
use std::process::exit;

use imthemes_rs::{
    export_cpp, export_csharp, export_gallery_html, export_json, export_rust, export_toml,
    find_theme, load_feed, Loaded, PropValue, Theme,
};

const EMBEDDED_THEMES: &str = include_str!("../themes.toml");

const USAGE: &str = "\
imthemes-rs — Rust remake of ImThemes (Dear ImGui theme feed tools)

USAGE:
    imthemes-rs <COMMAND> [OPTIONS]

COMMANDS:
    list [--tag T] [--author A] [--search Q] [--sort name|date]
        List themes in the feed.
    show <name>
        Show metadata, style properties and the 53-colour palette.
    validate
        Validate themes.toml with the upstream ImThemes rules.
    export <name> --format <fmt> [--out FILE]
        Export one theme. Formats: rust (default), cpp, csharp, toml, json.
    export-all --format <fmt> --out DIR
        Export every theme into DIR (one file per theme).
    gallery [--out FILE]
        Render a standalone HTML theme browser (default: imthemes-gallery.html).
    template
        Print a publish-ready starter [[themes]] block.
    stats
        Counts themes, authors and tags.

COMMON OPTIONS:
    --path FILE    Read themes from FILE instead of ./themes.toml
                   (falls back to the feed embedded in the binary).
    -h, --help     Show this help.
    -V, --version  Show version.

ENV:
    IMTHEMES_FILE  Default feed path when --path is not passed.
";

fn take_opt(args: &mut Vec<String>, name: &str) -> Option<String> {
    let pos = args.iter().position(|a| a == name)?;
    if pos + 1 >= args.len() {
        eprintln!("E: {name} needs a value");
        exit(2);
    }
    let value = args.remove(pos + 1);
    args.remove(pos);
    Some(value)
}

fn load_source(path: &Option<String>) -> Loaded {
    if let Some(p) = path {
        return match fs::read_to_string(p) {
            Ok(src) => load_feed(&src),
            Err(e) => {
                eprintln!("E: cannot read {p}: {e}");
                exit(1);
            }
        };
    }
    if let Ok(p) = std::env::var("IMTHEMES_FILE") {
        return match fs::read_to_string(&p) {
            Ok(src) => load_feed(&src),
            Err(e) => {
                eprintln!("E: cannot read IMTHEMES_FILE={p}: {e}");
                exit(1);
            }
        };
    }
    if Path::new("themes.toml").exists() {
        return match fs::read_to_string("themes.toml") {
            Ok(src) => load_feed(&src),
            Err(e) => {
                eprintln!("E: cannot read themes.toml: {e}");
                exit(1);
            }
        };
    }
    load_feed(EMBEDDED_THEMES)
}

fn require_valid(loaded: &Loaded) -> &[Theme] {
    if !loaded.ok() {
        for warning in &loaded.warnings {
            eprintln!("{warning}");
        }
        for error in &loaded.errors {
            eprintln!("{error}");
        }
        eprintln!(
            "E: feed has {} validation error(s); fix them or run `imthemes-rs validate`",
            loaded.errors.len()
        );
        exit(1);
    }
    &loaded.themes
}

fn format_theme(theme: &Theme, format: &str) -> Option<String> {
    Some(match format.to_ascii_lowercase().as_str() {
        "rust" | "rs" => export_rust(theme),
        "cpp" | "c++" => export_cpp(theme),
        "csharp" | "cs" | "c#" => export_csharp(theme),
        "toml" => export_toml(theme),
        "json" => export_json(theme),
        _ => return None,
    })
}

fn extension_for(format: &str) -> &'static str {
    match format.to_ascii_lowercase().as_str() {
        "rust" | "rs" => "rs",
        "cpp" | "c++" => "cpp",
        "csharp" | "cs" | "c#" => "cs",
        "toml" => "toml",
        "json" => "json",
        _ => "txt",
    }
}

fn slug(name: &str) -> String {
    let mut out = String::new();
    let mut last_dash = false;
    for ch in name.to_ascii_lowercase().chars() {
        if ch.is_ascii_alphanumeric() {
            out.push(ch);
            last_dash = false;
        } else if !last_dash && !out.is_empty() {
            out.push('-');
            last_dash = true;
        }
    }
    while out.ends_with('-') {
        out.pop();
    }
    if out.is_empty() {
        "theme".to_string()
    } else {
        out
    }
}

fn cmd_list(args: &mut Vec<String>) {
    let path = take_opt(args, "--path");
    let tag = take_opt(args, "--tag");
    let author = take_opt(args, "--author");
    let search = take_opt(args, "--search");
    let sort = take_opt(args, "--sort").unwrap_or_else(|| "name".to_string());
    if !args.is_empty() {
        eprintln!("E: unexpected argument(s): {}", args.join(" "));
        exit(2);
    }

    let loaded = load_source(&path);
    let themes = require_valid(&loaded);

    let mut rows: Vec<&Theme> = themes
        .iter()
        .filter(|t| {
            if let Some(tag) = &tag {
                if !t.tags.iter().any(|x| x.eq_ignore_ascii_case(tag)) {
                    return false;
                }
            }
            if let Some(author) = &author {
                if !t.author.to_lowercase().contains(&author.to_lowercase()) {
                    return false;
                }
            }
            if let Some(q) = &search {
                let q = q.to_lowercase();
                let hay = format!(
                    "{} {} {} {}",
                    t.name,
                    t.author,
                    t.description,
                    t.tags.join(" ")
                )
                .to_lowercase();
                if !hay.contains(&q) {
                    return false;
                }
            }
            true
        })
        .collect();

    match sort.as_str() {
        "name" => rows.sort_by_key(|t| t.name.to_lowercase()),
        "date" => rows.sort_by(|a, b| b.date.cmp(&a.date).then(a.name.cmp(&b.name))),
        other => {
            eprintln!("E: unknown --sort {other} (expected name|date)");
            exit(2);
        }
    }

    for (i, t) in rows.iter().enumerate() {
        println!(
            "{:>2}  {:<30} {:<18} {:<10} {}",
            i + 1,
            t.name,
            t.author,
            t.date,
            t.tags.join(",")
        );
    }
    println!("{} theme(s) shown / {} in feed", rows.len(), themes.len());
}

fn cmd_show(args: &mut Vec<String>) {
    let path = take_opt(args, "--path");
    if args.is_empty() {
        eprintln!("E: show needs a theme name");
        exit(2);
    }
    let query = args.remove(0);
    if !args.is_empty() {
        eprintln!("E: unexpected argument(s): {}", args.join(" "));
        exit(2);
    }

    let loaded = load_source(&path);
    let themes = require_valid(&loaded);
    let Some(theme) = find_theme(themes, &query) else {
        eprintln!("E: theme not found: {query}");
        exit(1);
    };

    println!("Name:        {}", theme.name);
    println!("Author:      {}", theme.author);
    println!("Date:        {}", theme.date);
    println!("Description: {}", theme.description);
    println!("Tags:        {}", theme.tags.join(", "));
    if let Some(forked) = &theme.forked_from {
        println!("Forked from: {forked}");
    }
    println!();
    println!("[style]");
    for (key, value) in &theme.style.props {
        match value {
            PropValue::Float(f) => println!("  {key:<28} {}", imthemes_rs::f32_lit(*f)),
            PropValue::Vec2(v) => println!(
                "  {key:<28} [{}, {}]",
                imthemes_rs::f32_lit(v[0]),
                imthemes_rs::f32_lit(v[1])
            ),
            PropValue::Dir(d) => println!("  {key:<28} {d}"),
        }
    }
    println!();
    println!("[colors]");
    for (name, color) in &theme.style.colors {
        println!(
            "  {name:<26} {:<7} rgba({}, {}, {}, {})",
            color.hex_rgb(),
            color.r,
            color.g,
            color.b,
            imthemes_rs::f32_lit(color.a)
        );
    }
}

fn cmd_validate(args: &mut Vec<String>) {
    let path = take_opt(args, "--path");
    if !args.is_empty() {
        eprintln!("E: unexpected argument(s): {}", args.join(" "));
        exit(2);
    }
    let loaded = load_source(&path);
    for warning in &loaded.warnings {
        println!("{warning}");
    }
    for error in &loaded.errors {
        println!("{error}");
    }
    if loaded.ok() {
        println!(
            "All themes are valid :] ({} themes)",
            loaded.themes.len()
        );
    } else {
        println!(
            "Check failed. {} validation error(s)",
            loaded.errors.len()
        );
        exit(1);
    }
}

fn cmd_export(args: &mut Vec<String>) {
    let path = take_opt(args, "--path");
    let format = take_opt(args, "--format").unwrap_or_else(|| "rust".to_string());
    let out = take_opt(args, "--out");
    if args.is_empty() {
        eprintln!("E: export needs a theme name");
        exit(2);
    }
    let query = args.remove(0);
    if !args.is_empty() {
        eprintln!("E: unexpected argument(s): {}", args.join(" "));
        exit(2);
    }
    if !matches!(
        format.to_ascii_lowercase().as_str(),
        "rust" | "rs" | "cpp" | "c++" | "csharp" | "cs" | "c#" | "toml" | "json"
    ) {
        eprintln!("E: unknown format {format} (rust|cpp|csharp|toml|json)");
        exit(2);
    }

    let loaded = load_source(&path);
    let themes = require_valid(&loaded);
    let Some(theme) = find_theme(themes, &query) else {
        eprintln!("E: theme not found: {query}");
        exit(1);
    };
    let text = format_theme(theme, &format).expect("format checked above");
    match out {
        Some(file) if file != "-" => {
            if let Err(e) = fs::write(&file, &text) {
                eprintln!("E: cannot write {file}: {e}");
                exit(1);
            }
            eprintln!("wrote {file} ({} bytes)", text.len());
        }
        _ => print!("{text}"),
    }
}

fn cmd_export_all(args: &mut Vec<String>) {
    let path = take_opt(args, "--path");
    let format = take_opt(args, "--format").unwrap_or_else(|| "rust".to_string());
    let out_dir = take_opt(args, "--out").unwrap_or_else(|| format!("imthemes-export-{format}"));
    if !args.is_empty() {
        eprintln!("E: unexpected argument(s): {}", args.join(" "));
        exit(2);
    }
    if !matches!(
        format.to_ascii_lowercase().as_str(),
        "rust" | "rs" | "cpp" | "c++" | "csharp" | "cs" | "c#" | "toml" | "json"
    ) {
        eprintln!("E: unknown format {format} (rust|cpp|csharp|toml|json)");
        exit(2);
    }

    let loaded = load_source(&path);
    let themes = require_valid(&loaded);
    if let Err(e) = fs::create_dir_all(&out_dir) {
        eprintln!("E: cannot create {out_dir}: {e}");
        exit(1);
    }

    let ext = extension_for(&format);
    let mut used: HashSet<String> = HashSet::new();
    let mut written = 0usize;
    for theme in themes {
        let base = slug(&theme.name);
        let mut name = base.clone();
        let mut n = 2;
        while !used.insert(name.clone()) {
            name = format!("{base}-{n}");
            n += 1;
        }
        let file = Path::new(&out_dir).join(format!("{name}.{ext}"));
        let text = format_theme(theme, &format).expect("format checked above");
        if let Err(e) = fs::write(&file, text) {
            eprintln!("E: cannot write {}: {e}", file.display());
            exit(1);
        }
        written += 1;
    }
    println!("exported {written} theme(s) as {format} into {out_dir}");
}

fn cmd_gallery(args: &mut Vec<String>) {
    let path = take_opt(args, "--path");
    let out = take_opt(args, "--out").unwrap_or_else(|| "imthemes-gallery.html".to_string());
    if !args.is_empty() {
        eprintln!("E: unexpected argument(s): {}", args.join(" "));
        exit(2);
    }
    let loaded = load_source(&path);
    let themes = require_valid(&loaded);
    let html = export_gallery_html(themes);
    if let Err(e) = fs::write(&out, &html) {
        eprintln!("E: cannot write {out}: {e}");
        exit(1);
    }
    println!("wrote {out} ({} themes, {} bytes)", themes.len(), html.len());
}

fn cmd_template(args: &mut Vec<String>) {
    let path = take_opt(args, "--path");
    if !args.is_empty() {
        eprintln!("E: unexpected argument(s): {}", args.join(" "));
        exit(2);
    }
    let loaded = load_source(&path);
    let themes = require_valid(&loaded);
    let Some(base) = themes.first() else {
        eprintln!("E: feed has no themes to use as a template");
        exit(1);
    };
    let mut template: Theme = base.clone();
    template.name = "My theme".to_string();
    template.author = "github-username".to_string();
    template.description = "Short description of my theme".to_string();
    template.tags = vec!["dark".to_string()];
    template.date = "2026-01-01".to_string();
    template.forked_from = Some(base.name.clone());
    print!("{}", export_toml(&template));
}

fn cmd_stats(args: &mut Vec<String>) {
    let path = take_opt(args, "--path");
    if !args.is_empty() {
        eprintln!("E: unexpected argument(s): {}", args.join(" "));
        exit(2);
    }
    let loaded = load_source(&path);
    let themes = require_valid(&loaded);

    let mut authors: Vec<(String, usize)> = Vec::new();
    let mut tags: Vec<(String, usize)> = Vec::new();
    for t in themes {
        match authors.iter_mut().find(|(a, _)| a == &t.author) {
            Some((_, n)) => *n += 1,
            None => authors.push((t.author.clone(), 1)),
        }
        for tag in &t.tags {
            match tags.iter_mut().find(|(x, _)| x == tag) {
                Some((_, n)) => *n += 1,
                None => tags.push((tag.clone(), 1)),
            }
        }
    }
    authors.sort_by(|a, b| b.1.cmp(&a.1).then(a.0.cmp(&b.0)));
    tags.sort_by(|a, b| b.1.cmp(&a.1).then(a.0.cmp(&b.0)));

    println!("themes:  {}", themes.len());
    println!("authors: {}", authors.len());
    println!("tags:    {}", tags.len());
    println!("top authors: {}", authors.iter().take(5).map(|(a, n)| format!("{a} ({n})")).collect::<Vec<_>>().join(", "));
    println!("top tags:    {}", tags.iter().take(10).map(|(t, n)| format!("{t} ({n})")).collect::<Vec<_>>().join(", "));
}

fn print_help() {
    print!("{USAGE}");
}

fn main() {
    let mut args: Vec<String> = std::env::args().skip(1).collect();
    if args.is_empty() {
        print_help();
        exit(2);
    }
    match args.remove(0).as_str() {
        "-h" | "--help" | "help" => print_help(),
        "-V" | "--version" | "version" => {
            println!("imthemes-rs {}", env!("CARGO_PKG_VERSION"));
        }
        "list" | "ls" => cmd_list(&mut args),
        "show" | "get" => cmd_show(&mut args),
        "validate" | "check" => cmd_validate(&mut args),
        "export" => cmd_export(&mut args),
        "export-all" => cmd_export_all(&mut args),
        "gallery" | "browse" => cmd_gallery(&mut args),
        "template" | "new" => cmd_template(&mut args),
        "stats" => cmd_stats(&mut args),
        other => {
            eprintln!("E: unknown command {other}\n");
            print_help();
            exit(2);
        }
    }
}
