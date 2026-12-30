"""Small local ImGui project checkpoints and file-by-file port accounting. Python 3.9+."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import sys
import tempfile
from collections import Counter

ROOT = Path.cwd().resolve()
FIELDS = ("goal", "keep", "stack", "done", "test", "next")
MAPPED = ("same", "ported", "replaced")
STATES = MAPPED + ("skip", "blocked", "retired")


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def short(s, limit=280):
    require(isinstance(s, str) and s.strip() and len(s) <= limit
            and s.isprintable(), f"Expected a single short line (up to {limit} characters)")
    return s.strip()


def link_entry(p):
    info = p.lstat()
    return stat.S_ISLNK(info.st_mode) or bool(getattr(info, "st_file_attributes", 0) & 0x400)


def local(root, name):
    """Only explicit relative paths. Refuse links, junctions and alternate streams."""
    require(isinstance(name, str) and name and name.isprintable() and
            not any(c in name for c in ("\\", ":", "\0")), "Use relative paths with /")
    p = root
    for part in name.split("/"):
        require(part not in ("", ".", "..") and part.rstrip(". ") == part
                and part.casefold() != ".git", "Invalid path component")
        p = p / part
        try:
            require(not link_entry(p), "Links are outside scope")
        except FileNotFoundError:
            pass
    require(root in p.resolve().parents, "Path outside scope")
    return p


def sensitive(name):
    n = name.casefold()
    return (n == ".env" or n.startswith(".env.") or n in
            (".netrc", ".npmrc", ".pypirc", "id_rsa", "id_ed25519", "credentials.json")
            or n.endswith((".key", ".pem", ".p12", ".pfx")))


def fingerprint(root, name):
    p = local(root, name)
    require(p.is_file() and not sensitive(p.name), "Not a regular UI input")
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(131072), b""):
            h.update(chunk)
    return h.hexdigest()


def stamp(root, name):
    try:
        return fingerprint(root, name)
    except (OSError, ValueError):
        return None


def unique_object(items):
    obj = dict(items)
    require(len(obj) == len(items), "Duplicate key in JSON")
    return obj


def read(path, tag):
    require(path.is_file() and not link_entry(path), "No matching local file")
    data = json.loads(path.read_text(encoding="utf-8-sig"), object_pairs_hook=unique_object)
    require(isinstance(data, dict) and data.get("format") == tag, "Unexpected file format")
    return data


def write(path, data, create=False):
    """Publish a complete file. Never replace an unrelated file on inventory creation."""
    content = json.dumps(data, ensure_ascii=False, indent=2) + "\n"
    if create:
        with path.open("x", encoding="utf-8") as f:
            f.write(content)
        return
    with tempfile.NamedTemporaryFile(dir=path.parent, mode="w", encoding="utf-8",
                                     delete=False) as f:
        tmp = Path(f.name)
        try:
            f.write(content)
        except Exception:
            f.close()
            tmp.unlink(missing_ok=True)
            raise
    try:
        os.replace(tmp, path)
    finally:
        tmp.unlink(missing_ok=True)


def note_home():
    base = os.environ.get("LOCALAPPDATA" if os.name == "nt" else "XDG_STATE_HOME")
    home = Path(base) if base and Path(base).is_absolute() else Path.home() / ".local/state"
    workspace = hashlib.sha256(os.fsencode(os.path.normcase(str(ROOT)))).hexdigest()[:24]
    return home / "imgui-craft" / workspace


def edge(text):
    parts = [short(s, 220) for s in text.split("|")]
    require(len(parts) == 3, "Expected 'file#symbol|relation|file#symbol'")
    for node in parts[::2]:
        path, sep, symbol = node.partition("#")
        require(path and sep and symbol, "Each endpoint needs file#symbol")
    return parts


def dependencies(data):
    files = list(data["watch"])
    for line in data["edges"]:
        files.extend(node.split("#", 1)[0] for node in edge(line)[::2])
    require(len(files) <= 144, "Narrow the checkpoint to active links")
    package = Path(__file__).resolve().parents[1]
    return {n: stamp(package, n[7:]) if n.startswith("@skill/") else stamp(ROOT, n)
            for n in dict.fromkeys(files)}


def nearby(pairs, query, hops):
    """Expand from matching symbols, nearest edges first, without revisiting cycles."""
    require(1 <= hops <= 6, "Use 1 to 6 hops")
    nodes = {node for pair in pairs for node in pair[::2]}
    term = query.casefold()
    start = {node for node in nodes if node.casefold() == term}
    frontier = start or {node for node in nodes if term in node.casefold()}
    seen = set()
    for level in range(hops):
        next_nodes = set()
        for i, pair in enumerate(pairs):
            by_role = level == 0 and not start and term in pair[1].casefold()
            if i not in seen and (by_role or pair[0] in frontier or pair[2] in frontier):
                seen.add(i)
                next_nodes.update(pair[::2])
                yield pair
        frontier = next_nodes - frontier
        if not frontier:
            break


def relink(data, old, new=None):
    """Edit a saved path or exact endpoint. Never rename a project file."""
    old = short(old, 220)
    if new is not None:
        new = short(new, 220)
        require(("#" in old) == ("#" in new) and "|" not in new,
                "Use two paths or two file#symbol endpoints")

    def replace(node):
        if node == old or ("#" not in old and node.startswith(old + "#")):
            return new + node[len(old):] if new is not None else None
        return node

    links = []
    for line in data["edges"]:
        x, role, y = edge(line)
        x, y = replace(x), replace(y)
        if x and y:
            links.append("|".join((x, role, y)))
    watches = [v for v in map(replace, data["watch"]) if v]
    require(data["edges"] != links or data["watch"] != watches, "No matching saved path or symbol")
    data.update(edges=links, watch=watches)


def checkpoint(a):
    home = note_home()
    if a.command == "tasks":
        for path in sorted(home.glob("*.json"))[:32]:
            print(path.stem, short(read(path, "ui-note/1")["goal"]))
        return 0
    require(re.fullmatch(r"[a-z0-9][a-z0-9_-]{0,47}", a.task), "Use a short lowercase task slug")
    path = home / (a.task + ".json")
    if a.command == "show" and not path.exists():
        print("No checkpoint for this root and task. Use tasks or a supplied note.")
        return 0
    fresh = a.command == "save"
    if fresh:
        data = {"format": "ui-note/1", "edges": [], "watch": []}
        stale = []
    else:
        data = read(path, "ui-note/1")
        files = dependencies(data)
        stale = [p for p, h in files.items() if not h or h != data["hash"].get(p)]
    if a.command == "show":
        if stale:
            print("STALE — recheck links and tests for:", ", ".join(stale))
        for k in (() if a.links_only else FIELDS):
            label = "historical test" if stale and k == "test" else k
            print(label + ":", short(data[k]))
        pairs = [edge(line) for line in data["edges"]]
        if a.at:
            pairs = list(nearby(pairs, a.at, a.hops))
            if not pairs:
                print("No matching link. Try its file, symbol or role.")
        if not a.all and len(pairs) > 6:
            print(f"{len(pairs)-6} links omitted. Use --at SYMBOL or --all.")
            pairs = pairs[:6] if a.at else pairs[-6:]
        for x, why, y in pairs:
            mark = "! " if any(n.split("#", 1)[0] in stale for n in (x, y)) else ""
            print(f"{mark}{x} → {why} → {y}")
        if a.all and data["watch"] and not a.links_only:
            print("watch:", ", ".join(data["watch"]))
        return 0

    if stale:
        require(a.reviewed and a.test, "Inputs changed. Inspect show, then save anew or use step --reviewed --test RESULT.")
    for name in FIELDS:
        value = getattr(a, name)
        if value is not None:
            data[name] = short(value)
    if a.command == "step":
        for old, new in a.rename:
            relink(data, old, new)
        for old in a.drop:
            relink(data, old)
        if not a.test and any((a.done, a.goal, a.keep, a.stack, a.edge, a.watch, a.rename, a.drop)):
            data["test"] = "Not rerun since update"
    data["edges"] = list(dict.fromkeys(data["edges"] + ["|".join(edge(e)) for e in a.edge]))
    data["watch"] = list(dict.fromkeys(data["watch"] + a.watch))
    require(data["watch"] or data["edges"], "Pass --watch FILE or --edge LINK")
    data["hash"] = dependencies(data)
    bad = [p for p, h in data["hash"].items() if not h]
    require(not bad, "Missing, linked or excluded inputs: " + ", ".join(bad))
    home.mkdir(parents=True, exist_ok=True)
    write(path, data)
    print(f"Saved {a.task} (links={len(data['edges'])}, files={len(data['hash'])})")
    return 0


def sources(root):
    """Enumerate all UI paths once, including hidden files. Never follow links."""
    def walk(folder):
        for p in sorted(folder.iterdir(), key=lambda f: f.name):
            if p.name.casefold() == ".git":
                continue
            name = p.relative_to(root).as_posix()
            if link_entry(p):
                yield name, None
            elif p.is_dir():
                yield from walk(p)
            else:
                yield name, stamp(root, name)
    return dict(walk(root))


def classify(dst, name, digest):
    if digest is None:
        return {"sha": None, "status": "blocked", "to": {}, "why": "Excluded input or link"}
    if stamp(dst, name) == digest:
        return {"sha": digest, "status": "same", "to": {name: digest}, "why": "Identical bytes"}
    return {"sha": digest, "status": "todo", "to": {}, "why": ""}


def issue(row, digest, dst, cache):
    status = row["status"]
    if status == "retired":
        return "source returned"
    if row["sha"] != digest:
        return "source changed"
    if status in ("blocked", "todo"):
        return status
    if status not in STATES or not short(row["why"]):
        return "disposition"
    targets = row["to"]
    if status == "skip":
        return "unexpected target" if targets else None
    if not digest or not targets:
        return "mapping missing"
    for name, old in targets.items():
        if name not in cache:
            cache[name] = stamp(dst, name)
        if not old or cache[name] != old:
            return "target missing or changed"
        if status == "same" and old != digest:
            return "content differs"
    return None


def audit(rows, current, dst, limit):
    counts, problems, cache = Counter(), [], {}
    for name in sorted(set(rows) | set(current)):
        if name not in current:
            if rows[name]["status"] == "retired" and short(rows[name]["why"]):
                counts["retired"] += 1
                continue
            reason = "source removed"
        elif name not in rows:
            reason = "source added"
        else:
            reason = issue(rows[name], current[name], dst, cache)
        if reason:
            problems.append((reason, name))
        else:
            counts[rows[name]["status"]] += 1
    print(f"Mapped {sum(counts[k] for k in MAPPED)}/{len(current)}",
          *(f"{k}={counts[k]}" for k in MAPPED), f"skip={counts['skip']} open={len(problems)}")
    if counts["retired"]:
        print("Previously removed and reviewed:", counts["retired"])
    for result, name in problems[:limit]:
        print(result, repr(name))
    if len(problems) > limit:
        print(f"+{len(problems)-limit} more")
    if not current:
        print("Empty source tree")
    return int(bool(problems) or not current)


def port(a):
    path = local(ROOT, a.map)
    require(path.suffix == ".json" and path.parent.is_dir(), "Use a new .json map in an existing folder")
    create = a.command == "inventory"
    if create:
        data = {"format": "ui-port/1", "source": a.source, "target": a.target, "rows": {}}
    else:
        data = read(path, "ui-port/1")
    src, dst = (local(ROOT, data[k]) for k in ("source", "target"))
    require(src.is_dir() and dst.is_dir() and src != dst and src not in dst.parents
            and dst not in src.parents, "Choose two separate existing directories")
    require(src not in path.parents and dst not in path.parents, "Keep the map outside both trees")
    rows = data["rows"]
    if create:
        require(not path.exists(), "Use a new map name")
        current = sources(src)
        require(current, "Empty source tree")
        rows.update((n, classify(dst, n, h)) for n, h in current.items())
        write(path, data, create=True)
        audit(rows, current, dst, 6)
        return 0
    if a.command == "mark":
        require(bool(a.to) == (a.status in MAPPED), "Pass --to only for a mapped status")
        targets = {n: fingerprint(dst, n) for n in a.to}
        for name in dict.fromkeys(a.files):
            if a.status == "retired":
                require(name in rows, "Only a known missing path may be retired")
                try:
                    local(src, name).lstat()
                except FileNotFoundError:
                    rows[name].update(status="retired", why=short(a.why))
                    continue
                raise ValueError("Source still exists. Review it instead.")
            digest = stamp(src, name)
            require(digest or (a.status in ("skip", "blocked") and name in rows and rows[name]["sha"] is None),
                    "Missing or excluded source")
            if a.status == "same":
                require(all(h == digest for h in targets.values()), "Bytes differ")
            rows[name] = {"sha": digest, "status": a.status, "to": targets, "why": short(a.why)}
        write(path, data)
        print(f"{len(set(a.files))} → {a.status}")
        return 0
    require(1 <= a.limit <= 1000, "Use a limit from 1 to 1000")
    current = sources(src)
    if a.sync:
        # New files and pending byte-for-byte copies only. Never renew a prior review.
        changed = 0
        for name, digest in current.items():
            saved = rows.get(name)
            if saved is not None and (saved["status"] != "todo" or saved["sha"] != digest):
                continue
            row = classify(dst, name, digest)
            if row != saved:
                rows[name] = row
                changed += 1
        if changed:
            write(path, data)
        print("Updated inventory rows:", changed)
    return audit(rows, current, dst, a.limit)


def guide(key, query):
    """Print a heading index or just the matching section of a bundled guide."""
    require(re.fullmatch(r"[a-z][a-z0-9-]*", key), "Use a guide name such as hud")
    file = local(Path(__file__).resolve().parents[1], f"references/{key}.md")
    parts = re.split(r"(?m)(?=^#{1,2} )", file.read_text(encoding="utf-8").strip())
    sections = [(s.splitlines()[0].lstrip("# "), s.strip()) for s in parts if s.strip()]
    if query:
        term = " ".join(query).casefold()
        matches = [(h, s) for h, s in sections if h.casefold() == term]
        if not matches:
            matches = [(h, s) for h, s in sections if term in h.casefold()]
        if len(matches) == 1:
            print(matches[0][1])
            return 0
        print("Choose a more specific heading." if matches else "No matching heading.")
        sections = matches or sections
    print(" | ".join(h for h, _ in sections))
    return int(bool(query))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command")
    p = sub.add_parser("guide", help="list headings or read one matching reference section")
    p.add_argument("key", help="file name without .md, e.g. hud")
    p.add_argument("query", nargs="*", help="heading or unique part of it")
    sub.add_parser("tasks", help="list saved tasks under the current project root")
    for action, description in (("show", "resume and check linked files"),
                                ("save", "replace a task checkpoint"),
                                ("step", "update a checkpoint and append edges")):
        p = sub.add_parser(action, help=description)
        p.add_argument("--task", default="default", help="project-local task slug")
        if action == "show":
            p.add_argument("--at", help="filter by file, symbol or relation")
            p.add_argument("--links-only", action="store_true", help="omit repeated task facts")
            p.add_argument("--hops", type=int, default=1, help="steps from --at, 1..6")
            p.add_argument("--all", action="store_true", help="include all matching links and watches")
        else:
            for field in FIELDS:
                p.add_argument("--" + field, required=action == "save")
            p.add_argument("--watch", action="append", default=[], metavar="PATH")
            p.add_argument("--edge", action="append", default=[], metavar="PATH#SYM|ROLE|PATH#SYM")
            if action == "step":
                p.add_argument("--reviewed", action="store_true", help="confirm revalidated links")
                p.add_argument("--rename", nargs=2, action="append", default=[], metavar=("OLD", "NEW"),
                               help="update one path or file#symbol in the note only")
                p.add_argument("--drop", action="append", default=[], metavar="NODE",
                               help="remove links to a path or file#symbol in the note only")
    p = sub.add_parser("inventory", help="create a UI file map in the common workspace")
    p.add_argument("source")
    p.add_argument("target")
    p.add_argument("map")
    p = sub.add_parser("mark", help="record one reviewed mapping or an explained gap")
    p.add_argument("map")
    p.add_argument("files", nargs="+", help="paths inside the source root")
    p.add_argument("--as", dest="status", required=True, choices=STATES)
    p.add_argument("--to", action="append", default=[], help="path inside target root, repeat for a split")
    p.add_argument("--why", required=True, help="evidence, differing symbols or reason")
    p = sub.add_parser("audit", help="recheck all paths, exit 1 if unresolved")
    p.add_argument("map")
    p.add_argument("--limit", type=int, default=8)
    p.add_argument("--sync", action="store_true", help="record new inputs and pending identical copies")
    args = parser.parse_args(sys.argv[1:] or ["show"])
    if args.command == "guide":
        return guide(args.key, args.query)
    if args.command in ("inventory", "audit", "mark"):
        return port(args)
    return checkpoint(args)


if __name__ == "__main__":
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="backslashreplace")
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, TypeError, AttributeError, RuntimeError) as error:
        print("craft:", error, file=sys.stderr)
        sys.exit(2)
