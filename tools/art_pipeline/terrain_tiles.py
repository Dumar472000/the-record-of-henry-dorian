"""Procedural pixel-art alpine terrain tiles, snow rims, cliffs, and FX particles
shared by tools/art_pipeline/import_day5_plates.py.

Every color comes strictly from the Art Bible 'dhurwin_pastel' pigment palette
(zero pure #000000 or sterile #FFFFFF).
"""

from __future__ import annotations

import math
import numpy as np
from PIL import Image

C = {
    ".": (0, 0, 0, 0),
    "K": (0x1E, 0x25, 0x38, 255),  # Glacial Charcoal
    "U": (0x3A, 0x2B, 0x28, 255),  # Burnt Umber
    "B": (0x4A, 0x5D, 0x7A, 255),  # Alpine Blue-Gray
    "F": (0xA8, 0xBD, 0xD1, 255),  # Frost Wash
    "W": (0xED, 0xEA, 0xE1, 255),  # Cold-Press Cream
    "R": (0xB8, 0x79, 0x4C, 255),  # Cedar Bark
    "O": (0xD9, 0xA7, 0x60, 255),  # Lantern Ochre
    "A": (0xE8, 0x9B, 0x7C, 255),  # Ember Apricot
    "G": (0xF7, 0xE3, 0xBE, 255),  # Candle Wax
}


def _set_px(arr: np.ndarray, x: int, y: int, key: str) -> None:
    h, w, _ = arr.shape
    if 0 <= x < w and 0 <= y < h:
        arr[y, x] = C[key]


def _draw_ellipse(arr: np.ndarray, cx: float, cy: float, rx: float, ry: float, key: str) -> None:
    h, w, _ = arr.shape
    for y in range(h):
        for x in range(w):
            dx = (x + 0.5 - cx) / max(rx, 0.1)
            dy = (y + 0.5 - cy) / max(ry, 0.1)
            if dx * dx + dy * dy <= 1.0:
                arr[y, x] = C[key]


def make_snow_tile(variant: int) -> Image.Image:
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    arr[:, :] = C["W"]
    if variant == 0:
        for x, y in [(3, 5), (4, 5), (5, 5), (6, 6), (11, 12), (12, 12)]:
            _set_px(arr, x, y, "F")
    else:
        for x, y in [(2, 10), (3, 10), (4, 11), (5, 11), (6, 11), (7, 10), (10, 3), (11, 3), (12, 4)]:
            _set_px(arr, x, y, "F")
    return Image.fromarray(arr, mode="RGBA")


def make_snow_edge_north(variant: int) -> Image.Image:
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    crest = (
        [7, 7, 6, 6, 6, 5, 5, 5, 5, 6, 6, 6, 7, 7, 7, 7]
        if variant == 0
        else [7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 6, 6, 6, 7, 7, 7]
    )
    for x in range(16):
        top = crest[x]
        for y in range(top, 16):
            _set_px(arr, x, y, "F" if y == top else "W")
    return Image.fromarray(arr, mode="RGBA")


def make_snow_edge_east(variant: int) -> Image.Image:
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    rim = (
        [11, 11, 12, 12, 12, 11, 11, 11, 10, 10, 10, 11, 11, 11, 11, 11]
        if variant == 0
        else [11, 11, 10, 10, 11, 11, 12, 12, 12, 11, 11, 10, 10, 11, 11, 11]
    )
    for y in range(16):
        r = rim[y]
        for x in range(0, r):
            col = "U" if x == r - 1 else ("B" if x == r - 2 else ("F" if x == r - 3 else "W"))
            _set_px(arr, x, y, col)
    return Image.fromarray(arr, mode="RGBA")


def make_cliff_face(variant: int) -> Image.Image:
    arr = np.zeros((24, 16, 4), dtype=np.uint8)
    rng = np.random.default_rng(420 + variant * 31)
    for y in range(3, 24):
        for x in range(16):
            strata = math.sin((x + variant * 5) * 0.28 + y * 0.34)
            crag = math.cos((x - variant * 4) * 0.45 - y * 0.25)
            val = strata * 0.55 + crag * 0.45 + float(rng.uniform(-0.14, 0.14))
            if y == 23 and (x + variant) % 4 == 0:
                col = "K"
            elif val > 0.32:
                col = "R"
            elif val > -0.15:
                col = "U"
            elif val > -0.58:
                col = "B"
            else:
                col = "K"
            _set_px(arr, x, y, col)

    if variant == 1:
        for x in range(4, 10):
            _set_px(arr, x, 14, "W")
            _set_px(arr, x, 15, "F")
    elif variant == 2:
        for x in range(8, 13):
            _set_px(arr, x, 12, "W")
            _set_px(arr, x, 13, "F")

    lips = [
        [5, 5, 6, 6, 5, 5, 4, 4, 5, 6, 6, 5, 5, 4, 5, 5],
        [5, 5, 5, 6, 6, 5, 5, 5, 4, 5, 5, 6, 5, 5, 4, 5],
        [5, 6, 6, 5, 5, 5, 6, 7, 6, 5, 5, 4, 5, 5, 6, 5],
    ]
    lip = lips[variant % len(lips)]
    for x in range(16):
        depth = lip[x]
        for y in range(0, depth):
            _set_px(arr, x, y, "B" if y == depth - 1 else ("F" if y == depth - 2 else "W"))
        _set_px(arr, x, depth, "U")
    return Image.fromarray(arr, mode="RGBA")


def make_cliff_east_end() -> Image.Image:
    base = np.array(make_cliff_face(2))
    taper = [13, 13, 12, 12, 12, 11, 11, 11, 10, 10, 10, 9, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6, 5, 5]
    for y in range(24):
        lim = taper[y]
        base[y, lim:] = C["."]
        if lim - 1 >= 0:
            base[y, lim - 1] = C["U"] if y > 5 else C["F"]
    return Image.fromarray(base, mode="RGBA")


def make_stone_steps() -> Image.Image:
    arr = np.zeros((24, 16, 4), dtype=np.uint8)
    for step in range(4):
        sy = step * 6
        for x in range(16):
            border = x in (0, 15)
            _set_px(arr, x, sy + 0, "U" if border else ("W" if (x + step) % 4 != 0 else "F"))
            _set_px(arr, x, sy + 1, "U" if border else ("W" if x % 3 != 0 else "F"))
            _set_px(arr, x, sy + 2, "U" if border else ("F" if x % 5 != 0 else "B"))
            _set_px(arr, x, sy + 3, "K" if border else ("B" if (x + step) % 3 != 0 else "R"))
            _set_px(arr, x, sy + 4, "K" if border else ("U" if x % 2 == 0 else "B"))
            _set_px(arr, x, sy + 5, "K")
    return Image.fromarray(arr, mode="RGBA")


def make_boulder() -> Image.Image:
    arr = np.zeros((16, 22, 4), dtype=np.uint8)
    _draw_ellipse(arr, 11.0, 10.0, 9.5, 5.2, "K")
    _draw_ellipse(arr, 11.0, 9.5, 8.3, 4.4, "B")
    _draw_ellipse(arr, 12.0, 10.5, 6.5, 3.2, "U")
    _draw_ellipse(arr, 10.5, 7.0, 7.2, 2.5, "F")
    _draw_ellipse(arr, 10.0, 6.2, 5.8, 1.8, "W")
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
            _set_px(arr, x, y, "U" if idx == 0 else ("R" if idx == 1 else "O"))
    for x in range(4, 10):
        _set_px(arr, x, 11, "F")
    return Image.fromarray(arr, mode="RGBA")


def make_footprints() -> Image.Image:
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    for cx, cy in [(5, 11), (10, 5)]:
        _draw_ellipse(arr, cx, cy, 2.2, 1.5, "F")
        _set_px(arr, cx, cy, "B")
        _set_px(arr, cx + 1, cy, "B")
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
        _set_px(arr, x, y, "O")
        if (x + y) % 2 == 0:
            _set_px(arr, x + 1, y, "G")
    return Image.fromarray(arr, mode="RGBA")


def make_particle(size: int, key: str) -> Image.Image:
    arr = np.zeros((size, size, 4), dtype=np.uint8)
    if size <= 2:
        arr[:, :] = C[key]
    else:
        _draw_ellipse(arr, (size - 1) * 0.5, (size - 1) * 0.5, size * 0.45, size * 0.45, key)
    return Image.fromarray(arr, mode="RGBA")
