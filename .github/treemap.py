#!/usr/bin/env python3
"""Draw a treemap of the Game and SDK units as a PNG, for the Discord progress post and the README.
This file is the same in every game's repo. The game's own facts are in progress.json beside it.

Usage:
    treemap.py CUR_DIR OUT.png [PREV_DIR]

Each directory holds <VERSION>_report/report.json, as for progress.py.

There is one panel per version with a report, in VERSIONS order.
The panels go in the fewest rows of at most MAX_ROW, split evenly, so 17 panels make rows of 5, 4, 4, and 4.
Each is headed by the version's name and, smaller on a second line, its game's match as progress.py computes it.
With PREV_DIR, the match's change follows when it moved, and a 🎉 when it passed a multiple of 10%.
The 🎉 comes from the system's Noto Color Emoji font, and is left out where that isn't installed.
A panel holds its version's files, its folders in order of size overall, each under a label.
The SDK libraries of progress.LIBRARIES are the last folders, labeled with their match too where it fits.
With one row the folders are stacked.
With more, the rows are shorter, so each top folder gets a column instead, its folders stacked, Core on the right.
The libraries then lie side by side below the columns.
Files without code are left out, and so is a version without any.
Where wadmap.json lists a unity Wad's files, the Wad shows as those files (progress.split_wads).

There is one box per file, sized by its code bytes.
Each panel and column is as wide as its own code within its row, so a byte takes about the same area in all of them.
Each row is laid out on its own, so the area can differ a little between rows.
Tiny files are raised to a minimum box, and narrow panels to a minimum width.
Every folder's height also gets FOLDER_MIN under its label.

Green is complete, grey has nothing matched, and blue is partly matched, brighter the more is matched.
With PREV_DIR, a file whose match changed in its panel's version gets an outline.
A file too small for one gets a yellow fill instead.

Every label is drawn. The headings share one font size, the largest down to MIN_FONT at which every heading fits.
The folder labels share another.
With one row the image is wide and short, to stay readable on a phone without filling the screen.

This script needs Pillow and progress.py doesn't, so a failure here only costs the post its image.
"""
import json
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

import progress
from progress import CATEGORY, LIBRARIES, VERSIONS, part_of, pct, pct_change, percent_text, split_wads

WIDTH, HEIGHT = 1000, 420  # HEIGHT with one row of panels
ROW_HEIGHT, ROWS_EXTRA = 200, 60  # the height with more rows: 460 for two, 860 for four
MAX_ROW = 5  # the most panels in a row
MARGIN = 4
GAP = 2
PANEL_GAP = 10  # between panels, and between rows
COLUMN_GAP = 5  # between a panel's folder columns
TITLE_FONT = 18  # the headings' largest size
PCT_SCALE = 0.7  # the match percentage's font size against its version name's
PCT_LINE = 15  # the height of the match percentage's line
EMOJI_SIZE = 109  # the only size in Noto Color Emoji
HEADING = TITLE_FONT + PCT_LINE + 4
LABEL_FONT = 11  # the folder labels' largest size
LABEL = LABEL_FONT + 3
MIN_FONT = 9
FOLDER_MIN = 10  # the least height of a folder's boxes
OUTLINE = 4
MIN_BOX = 1  # the smallest unit box side, so that every unit shows as its own box
PHI = (1 + 5 ** 0.5) / 2
SURFACE = (0x1a, 0x1a, 0x19)
INK = (0xf0, 0xef, 0xec)
MATCHED = (0x1f, 0xa8, 0x4f)
PARTIAL = (0x39, 0x87, 0xe5)
UNMATCHED = (0x3c, 0x3c, 0x39)
CHANGED = (0xff, 0xd3, 0x3d)


def load(d, ver):
    """{unit path without the build's prefix: its measures and metadata} of the Game and SDK units.
    None without a report."""
    path = Path(d) / f"{ver}_report" / "report.json"
    if not path.exists():
        return None
    units = {}
    for unit in split_wads(json.loads(path.read_text())["units"]):
        if part_of(unit):
            units[unit["name"].split("/", 1)[-1]] = unit
    return units


def match_state(unit):
    """What progress.py's list of changed units compares."""
    if unit is None:
        return percent_text(0), False
    complete = bool(unit["metadata"].get("complete"))
    fuzzy = 100.0 if complete else float(unit.get("measures", {}).get("fuzzy_match_percent", 0.0))
    return percent_text(fuzzy), complete


def squarify(values, x0, y0, x1, y1):
    """Rectangles for values sorted large to small, in d3.treemap's squarified layout."""
    boxes, total, i0, n = [], sum(values), 0, len(values)
    while i0 < n:
        dx, dy = x1 - x0, y1 - y0
        i1 = i0 + 1
        row = low = high = values[i0]
        alpha = max(dy / dx, dx / dy) / (total * PHI)
        beta = row * row * alpha
        best = max(high / beta, beta / low)
        while i1 < n:
            value = values[i1]
            beta = (row + value) * (row + value) * alpha
            ratio = max(max(high, value) / beta, beta / min(low, value))
            if ratio > best:
                break
            row, low, high, best, i1 = row + value, min(low, value), max(high, value), ratio, i1 + 1
        if dx < dy:  # a horizontal row across the top
            bottom = y0 + dy * row / total
            x = x0
            for value in values[i0:i1]:
                boxes.append((x, y0, x + dx * value / row, bottom))
                x += dx * value / row
            y0 = bottom
        else:  # a vertical column on the left
            right = x0 + dx * row / total
            y = y0
            for value in values[i0:i1]:
                boxes.append((x0, y, right, y + dy * value / row))
                y += dy * value / row
            x0 = right
        total -= row
        i0 = i1
    return boxes


def unit_boxes(values, x0, y0, x1, y1):
    """Boxes for values sorted large to small, tiny values raised until every box is at least MIN_BOX on a side."""
    width, height = x1 - x0, y1 - y0
    if width <= 0 or height <= 0:
        return []
    cell = (MIN_BOX + GAP) ** 2
    for _ in range(12):  # squarify's last cells can be thin: raise the floor until they fit
        floor = 0
        for _ in range(8):  # the floor grows the total, which lowers the bytes per pixel
            floor = cell * sum(max(v, floor) for v in values) / (width * height)
        boxes = [(round(bx0), round(by0), round(bx1) - GAP - 1, round(by1) - GAP - 1)
                 for bx0, by0, bx1, by1 in squarify([max(v, floor) for v in values], x0, y0, x1, y1)]
        if all(min(r - l, b - u) + 1 >= MIN_BOX for l, u, r, b in boxes):
            break
        cell *= 2
    return [(l, u, max(l, r), max(u, b)) for l, u, r, b in boxes]


def color(unit):
    """Green when complete, else grey to blue by how much is matched, square-rooted so that a small share still shows."""
    if unit["metadata"].get("complete"):
        return MATCHED
    measures = unit["measures"]
    share = min(1, int(measures.get("matched_code", 0)) / int(measures["total_code"])) ** 0.5
    return tuple(round(u + (p - u) * share) for u, p in zip(UNMATCHED, PARTIAL))


def split_width(weights, total):
    """total split in proportion to weights, each share at least MIN_BOX + 1 so that its boxes still show."""
    floor = MIN_BOX + 1
    fixed = set()
    while True:
        free = total - floor * len(fixed)
        rest = sum(w for i, w in enumerate(weights) if i not in fixed) or 1
        widths = [floor if i in fixed else free * w / rest for i, w in enumerate(weights)]
        small = {i for i, w in enumerate(widths) if w < floor} - fixed
        if not small:
            return widths
        fixed |= small


def split_rows(panels):
    """panels in the fewest rows of at most MAX_ROW, as even as can be, the longer rows first."""
    if not panels:
        return []
    count = -(-len(panels) // MAX_ROW)
    sizes = [len(panels) // count + (i < len(panels) % count) for i in range(count)]
    return [panels[sum(sizes[:i]):sum(sizes[:i + 1])] for i in range(count)]


def columns(folders, side):
    """A panel's (columns, strip), as [{folder: bytes}] and {library: bytes}.
    Every folder is in one column, or with side, there is one per top folder, Core last, and the libraries' strip."""
    sizes = {name: sum(u[0] for u in units) for name, units in folders.items()}
    if not side:
        return [sizes], {}
    strip = {name: size for name, size in sizes.items() if name in LIBRARIES.values()}
    found = {}
    for name, size in sizes.items():
        if name not in strip:
            found.setdefault(name.split("/")[0], {})[name] = size
    return [column for _, column in sorted(found.items(), key=lambda c: c[0] == "Core")], strip  # Core on the right


def strip_height(panel_columns, strip, height):
    """The strip's part of a panel's height, its label and FOLDER_MIN plus its code's share of the rest."""
    if not strip:
        return 0
    code = sum(strip.values())
    rest = height - 2 * (LABEL + FOLDER_MIN)
    return LABEL + FOLDER_MIN + rest * code / (code + sum(sum(column.values()) for column in panel_columns))


def column_weight(column, height):
    """A column's bytes over its boxes' height, the width at which a byte takes the same area in every column."""
    return sum(column.values()) / (height - len(column) * (LABEL + FOLDER_MIN))


def folder_boxes(panel_columns, strip, x0, y0, x1, y1, after):
    """{folder: (rectangle, its label's room)} of a panel, its columns left to right, each column's folders stacked,
    the strip's libraries side by side below them.
    A folder is LABEL and FOLDER_MIN tall plus its share of the rest. after is the room past the panel for labels."""
    boxes = {}

    def side_by_side(weights):
        """(left edge, width, label's room) of each weight's part of the panel's width."""
        x = x0
        widths = split_width(weights, x1 - x0 - (len(weights) - 1) * COLUMN_GAP)
        for i, width in enumerate(widths):
            yield x, width, width + (COLUMN_GAP if i < len(widths) - 1 else after) - 2 * GAP
            x += width + COLUMN_GAP

    bottom = y1 - strip_height(panel_columns, strip, y1 - y0)
    for name, (x, width, room) in zip(strip, side_by_side(list(strip.values()))):
        boxes[name] = ((x, bottom, x + width, y1), room)
    height = bottom - y0
    weights = [column_weight(column, height) for column in panel_columns]
    for column, (x, width, room) in zip(panel_columns, side_by_side(weights)):
        y, rest = y0, height - len(column) * (LABEL + FOLDER_MIN)
        for name, size in column.items():
            end = y + LABEL + FOLDER_MIN + rest * size / sum(column.values())
            boxes[name] = ((x, y, x + width, end), room)
            y = end
    return boxes


def font(size, scale=1.0):
    return ImageFont.load_default(size=max(1, round(size * scale)))


def party_emoji(size):
    """A 🎉 size pixels wide, or None without the font."""
    try:
        emoji_font = ImageFont.truetype("NotoColorEmoji.ttf", EMOJI_SIZE)
    except OSError:
        return None
    left, top, right, bottom = emoji_font.getbbox("🎉")
    image = Image.new("RGBA", (right - left, bottom - top))
    ImageDraw.Draw(image).text((-left, -top), "🎉", font=emoji_font, embedded_color=True)
    return image.resize((size, round(size * image.height / image.width)))


def fit_size(draw, size, lines):
    """The largest font size from size down to MIN_FONT at which every line fits its width, else MIN_FONT.
    Each line is a (text, font scale, width) tuple."""
    while size > MIN_FONT and any(draw.textlength(text, font=font(size, scale)) > width
                                  for text, scale, width in lines):
        size -= 1
    return size


def main():
    cur_dir, out, prev_dir = sys.argv[1], sys.argv[2], (sys.argv[3] if len(sys.argv) > 3 else None)
    # (version, its percentage and change, whether it gets a 🎉, {library: its percentage},
    # {folder: [(bytes, unit, changed)]})
    panels = []
    size = {}
    for ver in VERSIONS:
        cur = progress.load(cur_dir, ver)
        if cur is None:
            continue
        prev = progress.load(prev_dir, ver) if prev_dir else None
        prev_units = load(prev_dir, ver) if prev else {}
        folders = {}
        for key, unit in load(cur_dir, ver).items():
            code = int(unit.get("measures", {}).get("total_code", 0))
            if not code:
                continue
            folder = part_of(unit)
            if folder == CATEGORY:
                parts = key.split("/")[1:]  # without the game's source folder
                folder = "/".join([p for p in parts[:-1] if p != "Engine"][:2]) or "(top)"
            changed = prev is not None and match_state(unit) != match_state(prev_units.get(key))
            folders.setdefault(folder, []).append((code, unit, changed))
            size[folder] = size.get(folder, 0) + code
        if not folders:
            continue
        cur_pct, moved, _, party = pct_change(cur[0][CATEGORY], prev[0][CATEGORY] if prev else None)
        percent = f"{cur_pct:.2f}%" + (f" ({moved:+.2f}%)" if moved is not None else "")
        libraries = {name: f"{pct(cur[0][name]):.2f}%" for name in LIBRARIES.values() if name in cur[0]}
        panels.append((ver, percent, bool(party), libraries, folders))
    order = sorted(size, key=lambda f: (f in LIBRARIES.values(), -size[f]))  # the libraries last
    panels = [(ver, percent, party, libraries, {f: folders[f] for f in order if f in folders})
              for ver, percent, party, libraries, folders in panels]

    rows = split_rows(panels)
    side = len(rows) > 1
    image_height = HEIGHT if len(rows) <= 1 else ROWS_EXTRA + ROW_HEIGHT * len(rows)
    row_height = (image_height - 2 * MARGIN - (len(rows) - 1) * PANEL_GAP) / max(1, len(rows))
    titles = []  # (x, the names' baseline, version, percentage, 🎉, the room up to the next panel's or the image's edge)
    folder_rows = []  # [{folder: (rectangle, its label's room)}] of each panel
    for r, row in enumerate(rows):
        top = MARGIN + r * (row_height + PANEL_GAP)
        height = row_height - HEADING
        row_columns = [columns(folders, side) for *_, folders in row]
        widths = split_width([sum(column_weight(c, height - strip_height(panel_columns, strip, height))
                                  for c in panel_columns) for panel_columns, strip in row_columns],
                             WIDTH - 2 * MARGIN - (len(row) - 1) * PANEL_GAP)
        x = MARGIN
        for i, ((ver, percent, party, *_), row_column, width) in enumerate(zip(row, row_columns, widths)):
            after = PANEL_GAP if i < len(row) - 1 else MARGIN
            titles.append((x, top + TITLE_FONT, ver, percent, party, width + after - 2 * GAP))
            folder_rows.append(folder_boxes(*row_column, x, top + HEADING, x + width, top + row_height, after))
            x += width + PANEL_GAP

    image = Image.new("RGB", (WIDTH, image_height), SURFACE)
    draw = ImageDraw.Draw(image)
    title_size = fit_size(draw, TITLE_FONT, [(ver, 1.0, room) for _, _, ver, _, _, room in titles]
                          + [(percent, PCT_SCALE, room - TITLE_FONT * party) for *_, percent, party, room in titles])
    emoji = party_emoji(round(title_size * PCT_SCALE))
    label_size = fit_size(draw, LABEL_FONT, [(folder, 1.0, room)
                                             for boxes in folder_rows for folder, (_, room) in boxes.items()])

    def label(folder, room, libraries):
        """The folder's name, with its percentage when it is a library and there is room for both."""
        text = f"{folder} {libraries[folder]}" if folder in libraries else folder
        return text if draw.textlength(text, font=font(label_size)) <= room else folder

    outlines = []
    for (x, baseline, ver, percent, party, _), (*_, libraries, folders), boxes in zip(titles, panels, folder_rows):
        draw.text((x, baseline), ver, font=font(title_size), fill=INK, anchor="ls")
        baseline += PCT_LINE
        draw.text((x, baseline), percent, font=font(title_size, PCT_SCALE), fill=INK, anchor="ls")
        if party and emoji:
            x += draw.textlength(percent + " ", font=font(title_size, PCT_SCALE))
            image.paste(emoji, (round(x), round(baseline) - emoji.height + GAP), emoji)
        for folder, ((x0, y0, x1, y1), room) in boxes.items():
            draw.text((x0, y0), label(folder, room, libraries), font=font(label_size), fill=INK)
            units = sorted(folders[folder], key=lambda u: -u[0])
            for (_, unit, changed), box in zip(units, unit_boxes([u[0] for u in units], x0, y0 + LABEL, x1 + GAP, y1)):
                draw.rectangle(box, fill=color(unit))
                if changed:
                    outlines.append(box)
    for box in outlines:  # last, so that no neighbour covers one
        if min(box[2] - box[0], box[3] - box[1]) < 2 * OUTLINE + 1:  # too small for an outline around a 2 px hole
            draw.rectangle(box, fill=CHANGED)
        else:
            draw.rectangle(box, outline=CHANGED, width=OUTLINE)
    image.save(out)


if __name__ == "__main__":
    main()
