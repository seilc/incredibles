#!/usr/bin/env python3
"""Print a Discord message (JSON payload) with the game's progress, from objdiff reports.
This file is the same in every game's repo. The game's own facts are in progress.json beside it.

Usage:
    progress.py CUR_DIR [PREV_DIR]
    progress.py --badges OUT_DIR CUR_DIR

Each directory holds <VERSION>_report/report.json, as downloaded from the Build workflow's artifacts.
progress.json gives the game's name, its versions in order, the Discord username and, optionally, short names for
versions in a changed file's line ("abbrevs").
The Game files are the units in objdiff's CATEGORY progress category.
The SDK files are the units of the libraries in LIBRARIES, which are the ones being decompiled.
A library is counted in the versions whose units name its files.
Where wadmap.json lists a unity Wad's files, the Wad counts as those files, each measured from its functions.

The message starts with one line for all versions together. It shows:
- the code matched, as every version's fuzzy-matched code over every version's code
- the Game files complete, over the Game files, each version's copy of a file counted, as its code is
- the change in each since PREV_DIR, when it moved and every version has a PREV_DIR report
- a 🎉 when the percentage passed a multiple of 10% since PREV_DIR
A complete file counts as fully matched, and a percentage reads 100.00% only when all of its code is matched.
The second line lists each platform's percentage, the names in bold.
Its change since PREV_DIR follows when it moved and every version of the platform has a PREV_DIR report.
A platform is the part of a version's name before the "_", its versions summed (PS2_AUG10 and PS2_AUG05 are PS2).
A version without a "_" gets its own percentage.
A platform takes a 🎉 only when it reached 100% since PREV_DIR.
The third line lists each library's percentage, every version summed, with its change and the first line's 🎉.
It reads like `SDK: **RenderWare** 14.31% (+14.31%) 🎉 · **Dolphin** 99.99%`.
treemap.py shows each version's own percentages and the game's change.

With PREV_DIR, the Game and SDK files whose match changed come next.
A file not yet complete also lists its changed functions.
A file's line shows its change in the first version that has one, and names the versions when not all of them changed.
A platform whose versions all changed is named instead of them.
Newly matched files come first, then rising ones, then falling ones, each group sorted by bytes changed, biggest first.
More than COLLAPSE functions of one file now at 100.00% become one count line.

The message stops after the last whole file that fits in MAX_CONTENT, with a count of the files left out.
Nothing is printed when nothing changed since PREV_DIR, or when no version has a PREV_DIR report to compare with.
That keeps a repo's first push and a push renaming its versions silent.

The line naming who pushed what reads these optional environment variables:
- PUSHER, the GitHub login
- REPO, as owner/name
- HEAD_SHA and PREV_SHA
- COMMITS, the number of commits pushed

With --badges, it writes a shields.io endpoint badge for each version and library instead.
They are OUT_DIR/<VERSION>.json and OUT_DIR/<library>.json.
They are published to GitHub Pages with treemap.py's image, for the README.
"""
import json
import os
import re
import sys
from pathlib import Path

CONFIG = json.loads((Path(__file__).resolve().parent / "progress.json").read_text())
GAME = CONFIG["game"]
VERSIONS = CONFIG["versions"]
USERNAME = CONFIG["username"]
ABBREVS = CONFIG.get("abbrevs", {})
CATEGORY = "game"
LIBRARIES = {"rwsdk": "RenderWare", "dolphin": "Dolphin"}  # the SDK libraries counted, by the folder of their units
MAX_CONTENT = 1000  # kept short (Discord's own limit is 2000)
COLLAPSE = 3  # more functions of one file now at 100.00% than this become one count line
MEASURES = ("fuzzy_code", "matched_code", "total_code", "matched_files", "total_files")
BADGE_COLORS = ("3987e5", "1fa84f")  # treemap.py's PARTIAL and MATCHED
LIBRARY_LABEL = "6a4fa3"  # the label's background on a library's badge
WADMAP = Path(__file__).resolve().parent / "wadmap.json"  # which file each Wad function comes from


def split_wads(units):
    """The report's units with each unity Wad replaced by the files it holds, as wadmap.json lists their functions.
    A file's measures come from its functions, so they count code only.
    The report gives data per section, not per symbol.
    A file is complete when every function is. Functions the map doesn't name stay with the Wad's own file."""
    if not WADMAP.exists():
        return units
    wads = json.loads(WADMAP.read_text())["wads"]
    out, split = [], {}  # split: unit name -> (metadata, functions), merged when two pieces share a name
    taken = {u["name"] for u in units if u.get("metadata", {}).get("source_path") not in wads}
    for u in units:
        meta = u.get("metadata", {})
        files = wads.get(meta.get("source_path"))
        if files is None:
            out.append(u)
            continue
        folder, own = meta["source_path"].rsplit("/", 1)
        where = {f: name for name, funcs in files.items() for f in funcs}
        prefix = u["name"].rsplit("/", 1)[0]
        for f in u.get("functions", []):
            file = where.get(f["name"], own)
            name = f"{prefix}/{file.rsplit('.', 1)[0]}"
            if name in taken:  # a standalone object of that name: keep both apart
                name += f" ({own})"
            split.setdefault(name, ({**meta, "source_path": f"{folder}/{file}"}, []))[1].append(f)
    for name, (meta, funcs) in split.items():
        size = sum(int(f["size"]) for f in funcs)
        done = [f for f in funcs if float(f.get("fuzzy_match_percent", 0.0)) == 100.0]
        fuzzy = sum(int(f["size"]) * float(f.get("fuzzy_match_percent", 0.0)) for f in funcs) / size if size else 0.0
        out.append({"name": name, "functions": funcs, "metadata": {**meta, "complete": len(done) == len(funcs)},
                    "measures": {"fuzzy_match_percent": fuzzy, "total_code": str(size),
                                 "matched_code": str(sum(int(f["size"]) for f in done)),
                                 "total_functions": len(funcs), "matched_functions": len(done)}})
    return out


def func_name(name):
    """A demangled name without its argument list (and without an anonymous namespace, `@unnamed@xWad2_cpp@::`)."""
    name = re.sub(r"@unnamed@\w+@::", "", name)
    if name.endswith(" const"):
        name = name[:-len(" const")]
    if not name.endswith(")"):
        return name
    depth = 0
    for i in range(len(name) - 1, -1, -1):
        depth += {")": 1, "(": -1}.get(name[i], 0)
        if depth == 0:
            return name[:i]
    return name


def part_of(unit):
    """CATEGORY for a Game unit, the library's name for a unit of one in LIBRARIES, else None."""
    if CATEGORY in unit.get("metadata", {}).get("progress_categories", []):
        return CATEGORY
    return LIBRARIES.get(unit["name"].split("/")[1]) if "/" in unit["name"] else None


def load(d, ver):
    """({part: its code and files}, {unit path: unit}) of a version, or None without a report or Game units.
    The parts are part_of()'s, and only those the version has."""
    p = Path(d) / f"{ver}_report" / "report.json"
    if not p.exists():
        return None
    units, measures = {}, {}
    for u in split_wads(json.loads(p.read_text()).get("units", [])):
        part = part_of(u)
        if part is None:
            continue
        meta, um = u.get("metadata", {}), u.get("measures", {})
        key = u["name"].split("/", 1)[-1]  # without the build's prefix (main/)
        complete, size = bool(meta.get("complete")), int(um.get("total_code", 0))
        # objdiff can put a complete file a little under 100%
        fuzzy = 100.0 if complete else float(um.get("fuzzy_match_percent", 0.0))
        units[key] = {"name": Path(meta.get("source_path") or key).name, "complete": complete,
                      "fuzzy": fuzzy, "size": size, "functions": int(um.get("total_functions", 0)),
                      "funcs": {f["name"]: (f.get("metadata", {}).get("demangled_name") or f["name"],
                                            float(f.get("fuzzy_match_percent", 0.0)), int(f["size"]))
                                for f in u.get("functions", [])}}
        # summed per file, as the category's float percentage can put a complete game a few bytes over its total
        m = measures.setdefault(part, dict.fromkeys(MEASURES, 0))
        m["fuzzy_code"] += size * fuzzy / 100
        m["matched_code"] += size if complete else int(um.get("matched_code", 0))
        m["total_code"] += size
        m["matched_files"] += complete
        m["total_files"] += 1
    if CATEGORY not in measures:
        return None
    for m in measures.values():
        m["fuzzy_code"] = round(m["fuzzy_code"])
    return measures, units


def pct(m):
    """The fuzzy-matched share of the code, never rounded up to 100.00% while some of it isn't matched."""
    if not m["total_code"]:
        return 0.0
    percent = 100.0 * m["fuzzy_code"] / m["total_code"]
    return percent if m["matched_code"] == m["total_code"] else min(percent, 99.99)


def summed(loaded, part):
    """A part's code and files in load()'s results summed, each version's copy of a file counted as its bytes are."""
    return {key: sum(measures[part][key] for measures, _ in loaded if part in measures) for key in MEASURES}


def summed_rows(rows, part=CATEGORY):
    """summed() of main()'s rows, now and in PREV_DIR, the latter None unless every row has a PREV_DIR report."""
    prev = summed([prev for _, _, prev in rows], part) if all(prev for _, _, prev in rows) else None
    return summed([cur for _, cur, _ in rows], part), prev


def pct_change(cur, prev):
    """(percentage, its change since prev, the fuzzy-matched bytes gained, " 🎉" when it passed a multiple of 10%).
    Without prev, or when the fuzzy-matched code didn't move, the change is None and the 🎉 is empty."""
    cur_pct = pct(cur)
    if not prev or cur["fuzzy_code"] == prev["fuzzy_code"]:
        return cur_pct, None, 0, ""
    prev_pct = pct(prev)
    party = " 🎉" if round(cur_pct, 2) // 10 > round(prev_pct, 2) // 10 else ""
    return cur_pct, cur_pct - prev_pct, cur["fuzzy_code"] - prev["fuzzy_code"], party


def share(name, cur_pct, moved, party):
    """`**name** pct% (+change%) 🎉`, as the second and third lines list them."""
    return f"**{name}** {cur_pct:.2f}%" + (f" ({moved:+.2f}%)" if moved is not None else "") + party


def percent_text(percent):
    """A percentage as text, never rounded up to 100.00%."""
    return f"{percent if percent == 100 else min(percent, 99.99):.2f}"


def step(name, before, after, prev_size, size):
    """OK's `name -> (+pct%, +bytes) -> pct%`, bytes as the fuzzy-matched share of the code."""
    gained = round(size * after / 100) - round(prev_size * before / 100)
    return f"`{name} -> ({after - before:+.2f}%, {gained:+,}) -> {percent_text(after)}%`"


def unit_change(p, c):
    """(rank, bytes changed, line, function lines) for a unit whose match changed, else None."""
    p = p or {"fuzzy": 0.0, "size": c["size"], "complete": False, "funcs": {}}
    label = f" matched, {c['functions']} function{'s' if c['functions'] != 1 else ''}" if c["complete"] and not p["complete"] else \
        " unmatched" if p["complete"] and not c["complete"] else ""
    if percent_text(p["fuzzy"]) == percent_text(c["fuzzy"]) and not label:
        return None
    funcs = []
    if not c["complete"]:
        for key, (name, after, size) in c["funcs"].items():
            _, before, prev_size = p["funcs"].get(key, (name, 0.0, size))
            if percent_text(before) != percent_text(after):
                funcs.append((name, before, after, prev_size, size))
    done = sum(1 for f in funcs if f[2] == 100)
    if done > COLLAPSE:
        funcs = [f for f in funcs if f[2] != 100]
    short = [func_name(f[0]) for f in funcs]
    funcs = ["- " + step(s if short.count(s) == 1 else f[0], *f[1:]) for s, f in zip(short, funcs)]
    if done > COLLAPSE:
        funcs.append(f"- {'and ' if funcs else ''}{done} functions now at 100.00%")
    rank = 0 if c["complete"] and not p["complete"] else 2 if p["complete"] else 1 if c["fuzzy"] >= p["fuzzy"] else 2
    gained = round(c["size"] * c["fuzzy"] / 100) - round(p["size"] * p["fuzzy"] / 100)
    return rank, gained, step(c["name"], p["fuzzy"], c["fuzzy"], p["size"], c["size"]) + label, funcs


def contributor():
    env = os.environ.get
    repo, head, prev, pusher = env("REPO"), env("HEAD_SHA"), env("PREV_SHA"), env("PUSHER")
    if not (repo and head):
        return "Changes:"
    url = f"https://github.com/{repo}"
    commits = int(env("COMMITS")) if (env("COMMITS") or "").isdigit() else 0
    if prev and commits != 1:
        ref = f"[{prev[:7]}..{head[:7]}](<{url}/compare/{prev}...{head}>)" + (f" ({commits} commits)" if commits else "")
    else:
        ref = f"[{head[:7]}](<{url}/commit/{head}>)"
    if not pusher:
        return f"Changes in {ref}:"
    return f"[{pusher}](<https://github.com/{pusher}>) just contributed the following in {ref}:"


def badge(path, label, cur, **options):
    """Write a shields.io endpoint badge with the percentage of cur."""
    cur_pct = f"{pct(cur):.2f}"
    path.write_text(json.dumps({"schemaVersion": 1, "label": label, "message": f"{cur_pct}%",
                                "color": BADGE_COLORS[cur_pct == "100.00"], **options}) + "\n")


def badges(out_dir, cur_dir):
    """Write OUT_DIR/<VERSION>.json for each version of VERSIONS, and OUT_DIR/<library>.json for each of LIBRARIES.
    A version's badge shows the game's percentage, labeled with the version, or "decompiled" when there is only one.
    A library's badge shows its percentage from the post's third line, and there is none without its files."""
    rows = [(ver, load(cur_dir, ver)) for ver in VERSIONS]
    rows = [(ver, loaded) for ver, loaded in rows if loaded]
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    for ver, (measures, _) in rows:
        badge(out / f"{ver}.json", ver if len(rows) > 1 else "decompiled", measures[CATEGORY])
    for library in LIBRARIES.values():
        cur = summed([loaded for _, loaded in rows], library)
        if cur["total_code"]:
            badge(out / f"{library}.json", library, cur, labelColor=LIBRARY_LABEL)


def main():
    args = sys.argv[1:]
    if args[0] == "--badges":
        badges(args[1], args[2])
        return
    cur_dir, prev_dir = args[0], (args[1] if len(args) > 1 else None)
    rows = []
    changes = {}
    changed = False
    for ver in VERSIONS:
        cur = load(cur_dir, ver)
        if cur is None:
            continue
        prev = load(prev_dir, ver) if prev_dir else None
        if prev is None:
            changed = True
        else:
            changed |= any(m["fuzzy_code"] != prev[0].get(part, m)["fuzzy_code"] for part, m in cur[0].items())
            for key, u in cur[1].items():
                change = unit_change(prev[1].get(key), u)
                if change:
                    changes.setdefault(key, []).append((ver, change))
        rows.append((ver, cur, prev))
    if not any(prev for _, _, prev in rows):
        return
    if not changed and not changes:
        return

    platforms = {}
    for row in rows:
        platforms.setdefault(row[0].split("_")[0], []).append(row)
    percents = []
    for platform, group in platforms.items():
        cur, prev = summed_rows(group)
        cur_pct, moved, _, _ = pct_change(cur, prev)
        done = prev and 0 < cur["total_code"] == cur["matched_code"] and prev["matched_code"] != prev["total_code"]
        percents.append(share(platform, cur_pct, moved, " 🎉" if done else ""))
    cur, prev = summed_rows(rows)
    cur_pct, moved, gained, party = pct_change(cur, prev)
    stats = f"{cur['fuzzy_code']:,} / {cur['total_code']:,}"
    stats = f"({moved:+.2f}% {gained:+,}), {stats}" if moved is not None else stats
    files = cur["matched_files"] - prev["matched_files"] if prev else 0
    stats += f" · {cur['matched_files']:,} / {cur['total_files']:,} files" + (f" ({files:+})" if files else "")
    lines = [f"{GAME} is **{cur_pct:.2f}%** decompiled{party or '.'} `{stats}`", " · ".join(percents)]
    libraries = []
    for library in LIBRARIES.values():
        cur, prev = summed_rows(rows, library)
        if cur["total_code"]:
            cur_pct, moved, _, party = pct_change(cur, prev)
            libraries.append(share(library, cur_pct, moved, party))
    if libraries:
        lines.append("SDK: " + " · ".join(libraries))

    vers = [ver for ver, _, prev in rows if prev]
    items = []
    for key, per_ver in changes.items():
        rank, gained, line, funcs = per_ver[0][1]  # the first version in VERSIONS order with the change
        builds = [ver for ver, _ in per_ver]
        if builds != vers:
            names = []
            for platform, group in platforms.items():
                vers_changed = [ver for ver, _, _ in group if ver in builds]
                names += [platform] if len(vers_changed) == len(group) else vers_changed
            line += f" ({', '.join(ABBREVS.get(name, name) for name in names)})"
        items.append((rank, -abs(gained), line.lower(), [line] + funcs))
    groups = [group for *_, group in sorted(items)]
    if not groups:
        print(json.dumps({"username": USERNAME, "content": "\n".join(lines)}))
        return
    lines += ["", contributor()]

    def message(shown, more):
        return "\n".join(lines + shown + ([f"... and {more} more file{'s' if more != 1 else ''}"] if more else []))

    shown = []
    for i, group in enumerate(groups):
        more = len(groups) - i - 1
        if len(message(shown + group, more)) <= MAX_CONTENT:
            shown += group
            continue
        if not shown:  # the first file alone is too long: as many of its lines as fit
            for k in range(len(group) - 1, 0, -1):
                part = group[:k] + [f"- and {len(group) - k} more line{'s' if len(group) - k != 1 else ''}"]
                if len(message(part, more)) <= MAX_CONTENT:
                    shown = part
                    break
            if shown:
                break
        more += 1
        break
    else:
        more = 0
    print(json.dumps({"username": USERNAME, "content": message(shown, more)}))


if __name__ == "__main__":
    main()
