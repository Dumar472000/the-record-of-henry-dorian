"""Generate crisp, palette-locked Tactile Pixel-Pastel sprites for the Phase 2
"Campfire on the Snow Ridge" proof-of-concept, sanitize every sprite through
sanitize_sprite.py, and pack into game/assets/atlases/campfire_poc.{png,json}.
"""

from __future__ import annotations

import math
from pathlib import Path
import numpy as np
from PIL import Image

from pack_atlas import pack_atlas
from sanitize_sprite import sanitize_sprite

# Canonical Art Bible 'dhurwin_pastel' pigment colors (zero #000000 or #FFFFFF)
C = {
    ".": (0, 0, 0, 0),              # Transparent
    "K": (0x1E, 0x25, 0x38, 255),   # Glacial Charcoal (cool deep ink)
    "U": (0x3A, 0x2B, 0x28, 255),   # Burnt Umber (warm ink / wood / rock shadow)
    "B": (0x4A, 0x5D, 0x7A, 255),   # Alpine Blue-Gray (deep snow shadow / coat)
    "E": (0x52, 0x6F, 0x63, 255),   # Deep Evergreen (pine shadow)
    "P": (0x6F, 0x8F, 0x7D, 255),   # Pine Pastel (pine mid / cloak moss)
    "F": (0xA8, 0xBD, 0xD1, 255),   # Frost Wash (mid snow)
    "W": (0xED, 0xEA, 0xE1, 255),   # Cold-Press Cream (snow highlight)
    "R": (0xB8, 0x79, 0x4C, 255),   # Cedar Bark (wood / rock warm facet / boots)
    "O": (0xD9, 0xA7, 0x60, 255),   # Lantern Ochre (chalk / scarf stripe / fire mid)
    "A": (0xE8, 0x9B, 0x7C, 255),   # Ember Apricot (scarf / fire rim / warm highlight)
    "G": (0xF7, 0xE3, 0xBE, 255),   # Candle Wax (fire core / warm skin / highlight)
}


def set_px(arr: np.ndarray, x: int, y: int, key: str) -> None:
    h, w, _ = arr.shape
    if 0 <= x < w and 0 <= y < h:
        arr[y, x] = C[key]


def draw_ellipse(arr: np.ndarray, cx: float, cy: float, rx: float, ry: float, key: str) -> None:
    h, w, _ = arr.shape
    for y in range(h):
        for x in range(w):
            dx = (x + 0.5 - cx) / max(rx, 0.1)
            dy = (y + 0.5 - cy) / max(ry, 0.1)
            if dx * dx + dy * dy <= 1.0:
                arr[y, x] = C[key]


def make_henry(variant: str) -> Image.Image:
    bob = 1 if variant == "idle_1" else 0
    step_l = -1 if variant == "walk_0" else (1 if variant == "walk_1" else 0)
    step_r = -step_l

    arr = np.zeros((28, 20, 4), dtype=np.uint8)
    y0 = 2 + bob

    # Tousled dark brown hair
    for dy, (x0, x1) in enumerate([(7, 13), (6, 14), (5, 14), (5, 14), (6, 14)]):
        for x in range(x0, x1):
            set_px(arr, x, y0 + dy, "U")
    for x, dy in [(7, 1), (8, 1), (10, 1), (11, 2), (6, 2), (9, 2), (12, 2)]:
        set_px(arr, x, y0 + dy, "R")

    # Warm face with wet-ink eyes
    for dy in range(4, 9):
        for x in range(7, 13):
            set_px(arr, x, y0 + dy, "G")
    for dy in range(5, 9):
        set_px(arr, 7, y0 + dy, "A")
    set_px(arr, 6, y0 + 4, "U")
    set_px(arr, 6, y0 + 5, "U")
    set_px(arr, 7, y0 + 4, "U")
    set_px(arr, 12, y0 + 4, "U")
    set_px(arr, 9, y0 + 6, "K")
    set_px(arr, 11, y0 + 6, "K")
    for dy in range(4, 9):
        set_px(arr, 13, y0 + dy, "U")
    for x in range(7, 13):
        set_px(arr, x, y0 + 9, "U")

    # Iconic Ember-Apricot & Lantern-Ochre striped scarf
    for x in range(6, 14):
        set_px(arr, x, y0 + 9, "A" if x % 2 == 0 else "O")
        set_px(arr, x, y0 + 10, "O" if x % 2 == 0 else "A")
    tail_shift = 1 if variant in ("idle_1", "walk_1") else 0
    for dx, dy, col in [
        (4, 10 + tail_shift, "U"), (5, 10, "A"),
        (4, 11 + tail_shift, "A"), (5, 11, "O"),
        (3, 12 + tail_shift, "A"), (4, 12 + tail_shift, "O"), (5, 12, "U"),
        (3, 13 + tail_shift, "R"), (4, 13 + tail_shift, "U"),
    ]:
        set_px(arr, dx, y0 + dy, col)

    # Alpine slate winter coat with warm firelight catch on right side
    for dy in range(11, 19):
        for x in range(6, 14):
            set_px(arr, x, y0 + dy, "B")
    for dy in range(11, 19):
        set_px(arr, 5, y0 + dy, "K")
        set_px(arr, 14, y0 + dy, "K")
        set_px(arr, 6, y0 + dy, "K")
        set_px(arr, 13, y0 + dy, "F" if dy % 3 != 0 else "A")
    for dy in range(12, 18):
        set_px(arr, 10, y0 + dy, "K")
    set_px(arr, 11, y0 + 13, "O")
    set_px(arr, 11, y0 + 16, "O")
    for x in range(6, 14):
        set_px(arr, x, y0 + 18, "K")

    # Sleeves & warm mittens
    arm_y = 12 if variant != "climb" else 9
    for dy in range(arm_y, arm_y + 5):
        set_px(arr, 5, y0 + dy, "B")
        set_px(arr, 14, y0 + dy, "B")
    set_px(arr, 5, y0 + arm_y + 5, "A")
    set_px(arr, 14, y0 + arm_y + 5, "A")

    # Legs & cedar boots
    for dy in range(19, 23):
        set_px(arr, 7, y0 + dy + step_l, "K")
        set_px(arr, 8, y0 + dy + step_l, "B")
        set_px(arr, 11, y0 + dy + step_r, "K")
        set_px(arr, 12, y0 + dy + step_r, "B")
    for x in (6, 7, 8):
        set_px(arr, x, min(27, y0 + 23 + step_l), "R")
        set_px(arr, x, min(27, y0 + 24 + step_l), "U")
    for x in (11, 12, 13):
        set_px(arr, x, min(27, y0 + 23 + step_r), "R")
        set_px(arr, x, min(27, y0 + 24 + step_r), "U")

    return Image.fromarray(arr, mode="RGBA")


def make_dhurwin(frame: int) -> Image.Image:
    arr = np.zeros((30, 24, 4), dtype=np.uint8)
    y0 = 3 + (1 if frame == 1 else 0)

    # Hooded shepherd cloak (warm Burnt Umber contour, soft cream/sage folds)
    draw_ellipse(arr, 12.0, y0 + 5.5, 6.2, 5.8, "U")
    draw_ellipse(arr, 12.0, y0 + 5.5, 5.2, 4.8, "F")
    draw_ellipse(arr, 12.0, y0 + 4.8, 4.5, 3.8, "W")

    draw_ellipse(arr, 11.5, y0 + 6.0, 3.3, 3.0, "U")
    for y in range(y0 + 4, y0 + 7):
        for x in range(9, 14):
            set_px(arr, x, y, "A")
    set_px(arr, 10, y0 + 5, "G")
    set_px(arr, 12, y0 + 5, "G")
    set_px(arr, 10, y0 + 6, "U")
    set_px(arr, 12, y0 + 6, "U")
    for y in range(y0 + 7, y0 + 11):
        span = 3 if y < y0 + 10 else 2
        for x in range(12 - span, 12 + span):
            set_px(arr, x, y, "W" if y < y0 + 9 else "F")

    for dy in range(10, 23):
        half_w = 5 + min(4, (dy - 10) // 3)
        for x in range(12 - half_w, 12 + half_w):
            if x == 12 - half_w or x == 12 + half_w - 1:
                col = "U"
            elif x < 9:
                col = "G" if dy % 4 != 0 else "O"
            elif x < 14:
                col = "P" if (x + dy) % 5 != 0 else "W"
            else:
                col = "E" if dy > 13 else "F"
            set_px(arr, x, y0 + dy, col)

    for dy in range(13, 22):
        for x in range(10, 14):
            set_px(arr, x, y0 + dy, "R" if dy < 19 else "U")
    set_px(arr, 9, y0 + 16, "A")
    set_px(arr, 10, y0 + 16, "G")
    set_px(arr, 11, y0 + 16, "A")

    for x in range(4, 20):
        set_px(arr, x, y0 + 23, "U")
    for x in (8, 9, 10, 13, 14, 15):
        set_px(arr, x, y0 + 24, "R")
        set_px(arr, x, y0 + 25, "U")

    return Image.fromarray(arr, mode="RGBA")


def make_campfire(frame: int) -> Image.Image:
    arr = np.zeros((28, 28, 4), dtype=np.uint8)

    stones = [
        (7, 21, 3.0, 2.0), (11, 23, 3.2, 2.0), (16, 23, 3.2, 2.0), (20, 21, 3.0, 2.0),
        (6, 18, 2.5, 1.8), (21, 18, 2.5, 1.8), (9, 16, 2.5, 1.6), (18, 16, 2.5, 1.6),
    ]
    for sx, sy, rx, ry in stones:
        draw_ellipse(arr, sx, sy, rx, ry, "U")
        draw_ellipse(arr, sx, sy - 0.5, rx - 0.8, ry - 0.5, "B")
        set_px(arr, int(sx), int(sy - 1), "O" if sy > 19 else "F")

    for i in range(9, 19):
        set_px(arr, i, 19, "U")
        set_px(arr, i, 20, "R")
        set_px(arr, i, 18, "R" if i % 2 == 0 else "U")
    for x in range(11, 17):
        set_px(arr, x, 19, "A")

    sway = [0, 1, 0, -1][frame % 4]
    tall = [0, -2, -1, -2][frame % 4]
    for y in range(5 + tall, 20):
        t = (y - (5 + tall)) / max(1.0, 15.0 - tall)
        width = math.sin(t * math.pi) * 5.6 + (1.0 - t) * 0.7
        cx = 13.5 + sway * (1.0 - t) * 1.4 + math.sin(y * 0.6 + frame * 1.7) * 0.8
        for x in range(int(cx - width) - 1, int(cx + width) + 2):
            dist = abs(x - cx) / max(width, 0.2)
            if dist <= 1.0:
                if dist < 0.38 and t > 0.32:
                    col = "G"
                elif dist < 0.74 and t > 0.16:
                    col = "O"
                else:
                    col = "A"
                set_px(arr, x, y, col)

    sparks = [(12 + sway, 3), (16 - sway, 5), (10, 8 + (frame % 2)), (18, 9 - (frame % 2))]
    for idx, (sx, sy) in enumerate(sparks):
        set_px(arr, sx, sy - (frame + idx) % 3, "G" if idx % 2 == 0 else "O")

    return Image.fromarray(arr, mode="RGBA")


def make_pine(tall: bool) -> Image.Image:
    # Lush, full snow-laden alpine evergreens (matching moodboard_03 silhouettes!)
    w, h = (38, 54) if tall else (28, 40)
    arr = np.zeros((h, w, 4), dtype=np.uint8)
    cx = w // 2
    trunk_top = h - (11 if tall else 8)

    # Sturdy cedar trunk with warm umber bark & slight root flare
    tw = 3 if tall else 2
    for y in range(trunk_top, h - 1):
        flare = 1 if y >= h - 3 else 0
        for x in range(cx - tw - flare, cx + tw + flare + 1):
            col = "U" if x in (cx - tw - flare, cx + tw + flare) else ("R" if x <= cx else "U")
            set_px(arr, x, y, col)

    # Layered overlapping evergreen bough clusters (bottom-up so upper snow drapes over lower)
    tiers = 5 if tall else 4
    top_y = 4
    span_y = trunk_top + 4 - top_y
    for tier in range(tiers - 1, -1, -1):
        frac_t = tier / max(1, tiers - 1)
        ty = top_y + int(frac_t * span_y * 0.78)
        th = int(span_y * 0.35) + (2 if tier > 0 else 0)
        max_hw = int((0.26 + frac_t * 0.74) * (w * 0.45))

        for dy in range(th):
            v = dy / max(1, th - 1)
            min_hw = 0 if tier == 0 else 2
            hw = max(min_hw, int((0.18 * (1 if tier > 0 else 0) + (0.82 if tier > 0 else 1.0) * math.pow(v, 0.78)) * max_hw))
            for dx in range(-hw, hw + 1):
                x = cx + dx
                y = ty + dy
                scallop = int(round(math.sin((dx + tier * 2) * 0.85) * 1.2))
                if dy >= th - 2 + scallop:
                    continue
                edge_dist = hw - abs(dx)
                if edge_dist == 0:
                    col = "K" if dy > 2 else "B"
                elif v < 0.46 + math.cos(dx * 0.5) * 0.08:
                    col = "W" if (dx * 3 + dy) % 7 != 0 else "F"
                elif v < 0.62:
                    col = "F" if abs(dx) < hw * 0.75 else "P"
                elif dx < 1:
                    col = "P" if (x + y) % 3 != 0 else "E"
                else:
                    col = "E" if (x + y) % 4 != 0 else "K"
                set_px(arr, x, y, col)

    # Clean snow-tipped evergreen apex
    set_px(arr, cx, top_y - 1, "F")
    set_px(arr, cx, top_y, "W")
    set_px(arr, cx - 1, top_y + 1, "F")
    set_px(arr, cx, top_y + 1, "W")
    set_px(arr, cx + 1, top_y + 1, "F")
    return Image.fromarray(arr, mode="RGBA")


def make_snow_tile(variant: int) -> Image.Image:
    # 16x16 calm hand-painted snow field (no repeating diagonal stripes!)
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    arr[:, :] = C["W"]
    if variant == 0:
        # Subtle horizontal wind-carved snow whisper
        for x, y in [(3, 5), (4, 5), (5, 5), (6, 6), (11, 12), (12, 12)]:
            set_px(arr, x, y, "F")
    elif variant == 1:
        # Gentle shallow drift crescent
        for x, y in [(2, 10), (3, 10), (4, 11), (5, 11), (6, 11), (7, 10), (10, 3), (11, 3), (12, 4)]:
            set_px(arr, x, y, "F")
    else:
        # Clean calm snow around hearth (Pass 2 Bayer pastel glow lights it organically!)
        for x, y in [(4, 8), (5, 8), (11, 4)]:
            set_px(arr, x, y, "F")
    return Image.fromarray(arr, mode="RGBA")


def make_snow_edge_north(variant: int) -> Image.Image:
    # 16x16 gentle wind-rounded snow ridge crest (soft organic curve, no sawtooth)
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    crest = [7, 7, 6, 6, 6, 5, 5, 5, 5, 6, 6, 6, 7, 7, 7, 7]
    if variant == 1:
        crest = [7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 6, 6, 6, 7, 7, 7]
    for x in range(16):
        top = crest[x]
        for y in range(top, 16):
            if y == top:
                col = "F"
            elif y == top + 1:
                col = "W"
            else:
                col = "W"
            set_px(arr, x, y, col)
    return Image.fromarray(arr, mode="RGBA")


def make_snow_edge_east(variant: int) -> Image.Image:
    # 16x16 soft rounded eastern cliff rim
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    rim = [11, 11, 12, 12, 12, 11, 11, 11, 10, 10, 10, 11, 11, 11, 11, 11]
    if variant == 1:
        rim = [11, 11, 10, 10, 11, 11, 12, 12, 12, 11, 11, 10, 10, 11, 11, 11]
    for y in range(16):
        r = rim[y]
        for x in range(0, r):
            if x == r - 1:
                col = "U"
            elif x == r - 2:
                col = "B"
            elif x == r - 3:
                col = "F"
            else:
                col = "W"
            set_px(arr, x, y, col)
    return Image.fromarray(arr, mode="RGBA")


def make_cliff_face(variant: int) -> Image.Image:
    # 16x24 warm alpine rock face (earthy Umber/Cedar/Slate facets like moodboard_03!)
    arr = np.zeros((24, 16, 4), dtype=np.uint8)
    rng = np.random.default_rng(420 + variant * 31)

    for y in range(3, 24):
        for x in range(16):
            # Broad layered rock facets with gentle diagonal grain
            strata = math.sin((x + variant * 5) * 0.28 + y * 0.34)
            crag = math.cos((x - variant * 4) * 0.45 - y * 0.25)
            val = strata * 0.55 + crag * 0.45 + float(rng.uniform(-0.14, 0.14))
            if y == 23 and (x + variant) % 4 == 0:
                col = "K"
            elif val > 0.32:
                col = "R"  # Warm Cedar Bark rock facet
            elif val > -0.15:
                col = "U"  # Earthy Burnt Umber stone
            elif val > -0.58:
                col = "B"  # Cool Alpine Blue-Gray stone shadow
            else:
                col = "K"  # Sparingly placed deep fissure
            set_px(arr, x, y, col)

    # Subtle snow pocket resting on a rock shelf
    if variant == 1:
        for x in range(4, 10):
            set_px(arr, x, 14, "W")
            set_px(arr, x, 15, "F")
    elif variant == 2:
        for x in range(8, 13):
            set_px(arr, x, 12, "W")
            set_px(arr, x, 13, "F")

    # Organic overhanging snow cap spilling 4-7px over cliff brow
    lips = [
        [5, 5, 6, 6, 5, 5, 4, 4, 5, 6, 6, 5, 5, 4, 5, 5],
        [5, 5, 5, 6, 6, 5, 5, 5, 4, 5, 5, 6, 5, 5, 4, 5],
        [5, 6, 6, 5, 5, 5, 6, 7, 6, 5, 5, 4, 5, 5, 6, 5],
    ]
    lip = lips[variant % len(lips)]
    for x in range(16):
        depth = lip[x]
        for y in range(0, depth):
            if y == depth - 1:
                col = "B"
            elif y == depth - 2:
                col = "F"
            else:
                col = "W"
            set_px(arr, x, y, col)
        set_px(arr, x, depth, "U")

    return Image.fromarray(arr, mode="RGBA")


def make_cliff_east_end() -> Image.Image:
    # 16x24 rocky cliff flank tapering cleanly into the alpine valley on the right
    base = np.array(make_cliff_face(2))
    taper = [13, 13, 12, 12, 12, 11, 11, 11, 10, 10, 10, 9, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6, 5, 5]
    for y in range(24):
        lim = taper[y]
        base[y, lim:] = C["."]
        if lim - 1 >= 0:
            base[y, lim - 1] = C["U"] if y > 5 else C["F"]
    return Image.fromarray(base, mode="RGBA")


def make_stone_steps() -> Image.Image:
    # 16x24 continuous snow-dusted carved stone stairs (tall enough to bridge full +12px oblique drop!)
    arr = np.zeros((24, 16, 4), dtype=np.uint8)
    for step in range(4):
        sy = step * 6
        for x in range(16):
            border = (x == 0 or x == 15)
            # Snow-dusted horizontal tread (3px)
            set_px(arr, x, sy + 0, "U" if border else ("W" if (x + step) % 4 != 0 else "F"))
            set_px(arr, x, sy + 1, "U" if border else ("W" if x % 3 != 0 else "F"))
            set_px(arr, x, sy + 2, "U" if border else ("F" if x % 5 != 0 else "B"))
            # Warm stone vertical riser (3px)
            set_px(arr, x, sy + 3, "K" if border else ("B" if (x + step) % 3 != 0 else "R"))
            set_px(arr, x, sy + 4, "K" if border else ("U" if x % 2 == 0 else "B"))
            set_px(arr, x, sy + 5, "K")
    return Image.fromarray(arr, mode="RGBA")


def make_log_bench() -> Image.Image:
    arr = np.zeros((14, 30, 4), dtype=np.uint8)
    for y in range(3, 12):
        for x in range(4, 27):
            if y == 3 or y == 11:
                col = "U"
            elif y == 4:
                col = "O" if (x % 4 != 0) else "W"
            elif y in (5, 6):
                col = "R" if (x + y) % 5 != 0 else "O"
            elif y in (7, 8):
                col = "R" if (x % 3 != 0) else "U"
            else:
                col = "U"
            set_px(arr, x, y, col)
    draw_ellipse(arr, 4.5, 7.5, 3.2, 4.0, "U")
    draw_ellipse(arr, 4.5, 7.5, 2.2, 3.0, "O")
    draw_ellipse(arr, 4.5, 7.5, 1.1, 1.5, "R")
    set_px(arr, 4, 7, "U")
    draw_ellipse(arr, 26.5, 7.5, 2.2, 3.8, "U")
    draw_ellipse(arr, 26.0, 7.2, 1.5, 2.8, "R")
    return Image.fromarray(arr, mode="RGBA")


def make_cairn(tall: bool) -> Image.Image:
    w, h = (18, 24) if tall else (16, 18)
    arr = np.zeros((h, w, 4), dtype=np.uint8)
    cx = w / 2.0
    stones = (
        [(cx, h - 4, 6.5, 3.0), (cx, h - 9, 5.2, 2.6), (cx + 0.5, h - 14, 3.8, 2.2), (cx, h - 18, 2.4, 1.8)]
        if tall
        else [(cx, h - 4, 5.8, 2.8), (cx - 0.5, h - 9, 4.2, 2.4), (cx, h - 13, 2.6, 1.9)]
    )
    for sx, sy, rx, ry in stones:
        draw_ellipse(arr, sx, sy, rx, ry, "K")
        draw_ellipse(arr, sx, sy - 0.4, rx - 1.0, ry - 0.7, "B")
        draw_ellipse(arr, sx - 0.5, sy - 1.0, max(1.0, rx - 2.2), max(0.8, ry - 1.3), "F")
        set_px(arr, int(sx - 1), int(sy - ry + 1), "W")
    mark_y = h - 10 if tall else h - 9
    set_px(arr, int(cx), mark_y, "O")
    set_px(arr, int(cx + 1), mark_y, "G")
    set_px(arr, int(cx), mark_y + 1, "O")
    return Image.fromarray(arr, mode="RGBA")


def make_boulder() -> Image.Image:
    arr = np.zeros((16, 22, 4), dtype=np.uint8)
    draw_ellipse(arr, 11.0, 10.0, 9.5, 5.2, "K")
    draw_ellipse(arr, 11.0, 9.5, 8.3, 4.4, "B")
    draw_ellipse(arr, 12.0, 10.5, 6.5, 3.2, "U")
    draw_ellipse(arr, 10.5, 7.0, 7.2, 2.5, "F")
    draw_ellipse(arr, 10.0, 6.2, 5.8, 1.8, "W")
    return Image.fromarray(arr, mode="RGBA")


def make_grass_tuft() -> Image.Image:
    arr = np.zeros((12, 14, 4), dtype=np.uint8)
    blades = [
        [(4, 10), (3, 8), (2, 6)],
        [(6, 10), (6, 7), (5, 4)],
        [(7, 10), (8, 7), (9, 5)],
        [(9, 10), (10, 8), (11, 7)],
    ]
    for b in blades:
        for idx, (x, y) in enumerate(b):
            set_px(arr, x, y, "U" if idx == 0 else ("R" if idx == 1 else "O"))
    for x in range(4, 10):
        set_px(arr, x, 11, "F")
    return Image.fromarray(arr, mode="RGBA")


def make_footprints() -> Image.Image:
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    for cx, cy in [(5, 11), (10, 5)]:
        draw_ellipse(arr, cx, cy, 2.2, 1.5, "F")
        set_px(arr, cx, cy, "B")
        set_px(arr, cx + 1, cy, "B")
    return Image.fromarray(arr, mode="RGBA")


def make_radial_pastel_halo(size: int, inner_key: str, outer_key: str) -> Image.Image:
    arr = np.zeros((size, size, 4), dtype=np.uint8)
    c = (size - 1) * 0.5
    rad = size * 0.46
    for y in range(size):
        for x in range(size):
            d = math.hypot(x - c, y - c) / rad
            if d <= 0.50:
                arr[y, x] = C[inner_key]
            elif d <= 0.96 and (d < 0.76 or ((x + y) % 2 == 0)):
                arr[y, x] = C[outer_key]
    return Image.fromarray(arr, mode="RGBA")


def make_hint_chalk() -> Image.Image:
    arr = np.zeros((20, 20, 4), dtype=np.uint8)
    pts = [
        (4, 14), (5, 13), (6, 12), (7, 11), (8, 10), (9, 9), (10, 8), (11, 7), (12, 6), (13, 6),
        (14, 7), (14, 9), (13, 10), (11, 10), (10, 9), (13, 5), (15, 6), (15, 8),
    ]
    for x, y in pts:
        set_px(arr, x, y, "O")
        if (x + y) % 2 == 0:
            set_px(arr, x + 1, y, "G")
    return Image.fromarray(arr, mode="RGBA")


def make_particle(size: int, key: str) -> Image.Image:
    arr = np.zeros((size, size, 4), dtype=np.uint8)
    if size <= 2:
        arr[:, :] = C[key]
    else:
        draw_ellipse(arr, (size - 1) * 0.5, (size - 1) * 0.5, size * 0.45, size * 0.45, key)
    return Image.fromarray(arr, mode="RGBA")


def main() -> None:
    repo_root = Path(__file__).resolve().parents[2]
    raw_dir = repo_root / "tools" / "art_pipeline" / "_raw_poc"
    san_dir = repo_root / "game" / "assets" / "sprites" / "campfire_poc"
    raw_dir.mkdir(parents=True, exist_ok=True)
    san_dir.mkdir(parents=True, exist_ok=True)

    # Clear old sprites so removed/renamed sprites don't linger
    for old in san_dir.glob("*.png"):
        old.unlink()

    sprites: dict[str, Image.Image] = {
        "henry_idle_0": make_henry("idle_0"),
        "henry_idle_1": make_henry("idle_1"),
        "henry_walk_0": make_henry("walk_0"),
        "henry_walk_1": make_henry("walk_1"),
        "henry_climb": make_henry("climb"),
        "dhurwin_sit_0": make_dhurwin(0),
        "dhurwin_sit_1": make_dhurwin(1),
        "campfire_0": make_campfire(0),
        "campfire_1": make_campfire(1),
        "campfire_2": make_campfire(2),
        "campfire_3": make_campfire(3),
        "pine_tall": make_pine(True),
        "pine_small": make_pine(False),
        "snow_top_0": make_snow_tile(0),
        "snow_top_1": make_snow_tile(1),
        "snow_warm": make_snow_tile(2),
        "snow_edge_n_0": make_snow_edge_north(0),
        "snow_edge_n_1": make_snow_edge_north(1),
        "snow_edge_e_0": make_snow_edge_east(0),
        "snow_edge_e_1": make_snow_edge_east(1),
        "cliff_face_0": make_cliff_face(0),
        "cliff_face_1": make_cliff_face(1),
        "cliff_face_2": make_cliff_face(2),
        "cliff_east_end": make_cliff_east_end(),
        "stone_steps": make_stone_steps(),
        "log_bench": make_log_bench(),
        "cairn_small": make_cairn(False),
        "cairn_tall": make_cairn(True),
        "boulder_snow": make_boulder(),
        "grass_tuft": make_grass_tuft(),
        "footprints": make_footprints(),
        "fire_halo": make_radial_pastel_halo(48, "G", "A"),
        "dhurwin_aura": make_radial_pastel_halo(36, "G", "O"),
        "hint_chalk": make_hint_chalk(),
        "snowflake_sm": make_particle(2, "W"),
        "snowflake_lg": make_particle(4, "W"),
        "ember_spark": make_particle(2, "G"),
    }

    for name, img in sprites.items():
        raw_path = raw_dir / f"{name}.png"
        out_path = san_dir / f"{name}.png"
        img.save(raw_path)
        stats = sanitize_sprite(raw_path, out_path, img.width, img.height, "dhurwin_pastel")
        print(f"SANITIZED {name}: {stats['width']}x{stats['height']}, "
              f"{stats['opaque_pixels']} px, {stats['unique_colors']} colors")

    atlas_png = repo_root / "game" / "assets" / "atlases" / "campfire_poc.png"
    atlas_json = repo_root / "game" / "assets" / "atlases" / "campfire_poc.json"
    count = pack_atlas(san_dir, atlas_png, atlas_json, padding=2)
    print(f"PACKED {count} sprites -> {atlas_png} + {atlas_json}")


if __name__ == "__main__":
    main()
