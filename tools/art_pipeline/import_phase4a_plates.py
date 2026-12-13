"""Slice, background-remove, grid-sanitize, and pack the approved Phase 4A
art plates (Prologue: "The Monet Night" + Act I: "Hollow of the Ravens") into:
  - game/assets/atlases/prologue.{png,json}
  - game/assets/atlases/act1_hollow.{png,json}
  - game/assets/textures/monet_night_sky.png
  - game/assets/textures/monet_blizzard_sky.png

Every extracted sprite passes through sanitize_sprite.py to enforce strict
Art Bible palette compliance and zero #000000 / #FFFFFF pixels.
"""

from __future__ import annotations

import math
from pathlib import Path
import numpy as np
from PIL import Image

from import_day5_plates import (
    find_row_components,
    fit_sprite_to_pixel_box,
    remove_sheet_background,
)
from pack_atlas import pack_atlas
from sanitize_sprite import sanitize_sprite
from terrain_tiles import (
    make_cliff_east_end,
    make_cliff_face,
    make_footprints,
    make_particle,
    make_snow_edge_east,
    make_snow_edge_north,
    make_snow_tile,
    make_stone_steps,
)


def _save_sanitized_sky(src: Path, dst: Path, width: int = 960, height: int = 540) -> None:
    im = Image.open(src).convert("RGBA").resize((width, height), Image.Resampling.LANCZOS)
    arr = np.array(im, dtype=np.uint8)
    # Prevent pure #000000 or sterile #FFFFFF extremes per ART_BIBLE.md
    arr[:, :, :3] = np.clip(arr[:, :, :3], 20, 242)
    dst.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(arr, mode="RGBA").save(dst)
    print(f"SAVED sky -> {dst} ({width}x{height})")


def _make_road_tile(variant: int) -> Image.Image:
    """16x16 damp moonlit gravel road surface in Palette A."""
    ink = (0x18, 0x1C, 0x32, 255)
    indigo = (0x27, 0x31, 0x4F, 255)
    slate = (0x4C, 0x5E, 0x7D, 255)
    silver = (0x9F, 0xB4, 0xC7, 255)

    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    arr[:, :] = indigo
    rng = np.random.default_rng(101 + variant * 19)
    for y in range(16):
        for x in range(16):
            r = float(rng.random())
            if r < 0.14:
                arr[y, x] = ink
            elif r > 0.86:
                arr[y, x] = slate
            elif r > 0.975:
                arr[y, x] = silver
    if variant == 1:
        # Subtle moonlit damp sheen streak
        for x in range(3, 12):
            arr[7, x] = slate
            if x % 3 == 0:
                arr[7, x] = silver
    return Image.fromarray(arr, mode="RGBA")


def _make_road_shoulder_tile(is_north: bool) -> Image.Image:
    """16x16 organic gravel shoulder spilling onto misty grass verge."""
    ink = (0x18, 0x1C, 0x32, 255)
    indigo = (0x27, 0x31, 0x4F, 255)
    slate = (0x4C, 0x5E, 0x7D, 255)
    haze = (0x75, 0x8B, 0xA8, 255)

    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    edge = [6, 6, 5, 5, 6, 7, 7, 6, 5, 5, 6, 6, 7, 6, 5, 6]
    for x in range(16):
        e = edge[x]
        for y in range(16):
            if is_north:
                if y < e - 1:
                    arr[y, x] = ink
                elif y == e - 1:
                    arr[y, x] = indigo
                elif y == e:
                    arr[y, x] = haze if (x % 3 == 0) else slate
                else:
                    arr[y, x] = indigo
            else:
                ry = 15 - y
                if ry < e - 1:
                    arr[y, x] = ink
                elif ry == e - 1:
                    arr[y, x] = indigo
                elif ry == e:
                    arr[y, x] = slate
                else:
                    arr[y, x] = indigo
    return Image.fromarray(arr, mode="RGBA")


def _make_road_dash_tile() -> Image.Image:
    """16x16 faded dashed highway center line in Silver Lining."""
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    silver = (0x9F, 0xB4, 0xC7, 255)
    slate = (0x4C, 0x5E, 0x7D, 255)
    for x in range(2, 14):
        arr[7, x] = silver if (x % 4 != 0) else slate
        arr[8, x] = slate if (x % 3 == 0) else silver
    return Image.fromarray(arr, mode="RGBA")


def _make_verge_tile(variant: int) -> Image.Image:
    """16x16 dark moonlit plain verge with sparse grass blades."""
    ink = (0x18, 0x1C, 0x32, 255)
    indigo = (0x27, 0x31, 0x4F, 255)
    slate = (0x4C, 0x5E, 0x7D, 255)
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    arr[:, :] = ink
    rng = np.random.default_rng(77 + variant * 13)
    for y in range(16):
        for x in range(16):
            v = float(rng.random())
            if v > 0.78:
                arr[y, x] = indigo
            elif v > 0.96:
                arr[y, x] = slate
    return Image.fromarray(arr, mode="RGBA")


def _make_headlight_cone() -> Image.Image:
    """64x28 Bayer-dithered diamond moonlight headlight beam cone."""
    arr = np.zeros((28, 64, 4), dtype=np.uint8)
    diamond = (0xE8, 0xF1, 0xF5, 255)
    silver = (0x9F, 0xB4, 0xC7, 255)
    for y in range(28):
        for x in range(64):
            u = x / 63.0
            half_h = 3.5 + u * 10.5
            dy = abs(y - 14.0) / half_h
            if dy <= 1.0:
                strength = (1.0 - u * 0.85) * (1.0 - dy * 0.75)
                if strength > 0.55 and ((x + y) % 2 == 0 or strength > 0.72):
                    arr[y, x] = diamond
                elif strength > 0.22 and (x + y) % 2 == 0:
                    arr[y, x] = silver
    return Image.fromarray(arr, mode="RGBA")


def _make_mist_wisp() -> Image.Image:
    """28x10 stippled moonlight mist wisp."""
    arr = np.zeros((10, 28, 4), dtype=np.uint8)
    haze = (0x75, 0x8B, 0xA8, 255)
    silver = (0x9F, 0xB4, 0xC7, 255)
    for y in range(10):
        for x in range(28):
            dx = (x - 14.0) / 13.0
            dy = (y - 5.0) / 4.2
            d = dx * dx + dy * dy
            if d < 0.85 and (x + y) % 2 == 0:
                arr[y, x] = silver if d < 0.35 else haze
    return Image.fromarray(arr, mode="RGBA")


def _make_blood_trail_sprite(variant: int) -> Image.Image:
    """16x16 stark Rabbit Crimson (#B83B44) blood droplets on snow (sole vivid color in Act I)."""
    arr = np.zeros((16, 16, 4), dtype=np.uint8)
    crimson = (0xB8, 0x3B, 0x44, 255)
    frost = (0xA8, 0xBD, 0xD1, 255)
    spots = (
        [(4, 10, 2), (8, 8, 1), (11, 5, 2)]
        if variant == 0
        else [(3, 6, 2), (7, 9, 2), (12, 11, 1), (10, 6, 1)]
    )
    for cx, cy, r in spots:
        for y in range(16):
            for x in range(16):
                d = math.hypot(x - cx, y - cy)
                if d <= r:
                    arr[y, x] = crimson
                elif d <= r + 0.9 and arr[y, x, 3] == 0:
                    arr[y, x] = frost
    return Image.fromarray(arr, mode="RGBA")


def _make_cold_firepit() -> Image.Image:
    """28x22 snow-dusted stone fire ring with unlit wet sticks (Act I failed fire)."""
    arr = np.zeros((22, 28, 4), dtype=np.uint8)
    ink = (0x1E, 0x25, 0x38, 255)
    blue = (0x4A, 0x5D, 0x7A, 255)
    frost = (0xA8, 0xBD, 0xD1, 255)
    cream = (0xED, 0xEA, 0xE1, 255)

    # Stone ring
    for a in range(12):
        ang = a * math.tau / 12.0
        sx = int(round(14.0 + math.cos(ang) * 9.0))
        sy = int(round(13.0 + math.sin(ang) * 5.0))
        for dy in range(-2, 3):
            for dx in range(-2, 3):
                px, py = sx + dx, sy + dy
                if 0 <= px < 28 and 0 <= py < 22 and dx * dx + dy * dy <= 4:
                    arr[py, px] = ink if dy > 0 else (cream if dy < -1 else blue)

    # Crossed dark twigs in center
    for i in range(-5, 6):
        for (px, py) in [(14 + i, 12 + i // 2), (14 + i, 12 - i // 2)]:
            if 0 <= px < 28 and 0 <= py < 22:
                arr[py, px] = ink
                if py - 1 >= 0 and i % 3 == 0:
                    arr[py - 1, px] = frost
    return Image.fromarray(arr, mode="RGBA")


def _make_act1_tinder_twigs() -> Image.Image:
    """20x16 frost-rimed deadfall twigs pickup in Palette B."""
    arr = np.zeros((16, 20, 4), dtype=np.uint8)
    ink = (0x1E, 0x25, 0x38, 255)
    pine = (0x34, 0x43, 0x5E, 255)
    frost = (0xA8, 0xBD, 0xD1, 255)
    cream = (0xED, 0xEA, 0xE1, 255)

    for i in range(4, 16):
        arr[10 - (i - 4) // 4, i] = ink
        arr[11 - (i - 4) // 4, i] = pine
        arr[7 + (i - 4) // 3, i] = ink
        if i % 3 == 0:
            arr[6 + (i - 4) // 3, i] = cream
    for x in range(5, 15):
        if arr[12, x, 3] == 0:
            arr[12, x] = frost
    return Image.fromarray(arr, mode="RGBA")


def _build_prologue_atlas(repo_root: Path, sheet_path: Path) -> None:
    raw_dir = repo_root / "tools" / "art_pipeline" / "_raw_prologue"
    san_dir = repo_root / "game" / "assets" / "sprites" / "prologue"
    raw_dir.mkdir(parents=True, exist_ok=True)
    san_dir.mkdir(parents=True, exist_ok=True)
    for old in san_dir.glob("*.png"):
        old.unlink()

    rgb = np.array(Image.open(sheet_path).convert("RGB"))
    rgba = remove_sheet_background(rgb, tol=36.0)
    h, w, _ = rgba.shape
    mid_y = int(h * 0.52)

    top_boxes = find_row_components(rgba[:, :, 3], 0, mid_y, min_area=1500, merge_gap_x=20)
    bot_boxes = find_row_components(rgba[:, :, 3], mid_y, h, min_area=1500, merge_gap_x=20)
    print(f"[Prologue] Detected {len(top_boxes)} Henry poses, {len(bot_boxes)} props")
    if len(top_boxes) != 5 or len(bot_boxes) < 5:
        raise RuntimeError(f"Unexpected Prologue counts: {len(top_boxes)}, {len(bot_boxes)}")

    extracted: dict[str, tuple[Image.Image, str]] = {}
    henry_specs = [
        ("henry_night_idle", 24, 30),
        ("henry_night_walk_0", 24, 30),
        ("henry_night_walk_1", 24, 30),
        ("henry_night_crouch", 24, 26),
        ("henry_night_breath", 24, 30),
    ]
    for (name, tw, th), (x0, y0, x1, y1) in zip(henry_specs, top_boxes):
        extracted[name] = (fit_sprite_to_pixel_box(rgba[y0:y1, x0:x1], tw, th), "monet_night")

    # Note: bottom row may detect milepost and guardrail separately if gap > 20px; merge if 6 boxes
    if len(bot_boxes) == 6:
        # Merge boxes 2 and 3 (milepost + guardrail)
        b2, b3 = bot_boxes[2], bot_boxes[3]
        merged = (min(b2[0], b3[0]), min(b2[1], b3[1]), max(b2[2], b3[2]), max(b2[3], b3[3]))
        bot_boxes = [bot_boxes[0], bot_boxes[1], merged, bot_boxes[4], bot_boxes[5]]

    prop_specs = [
        ("sedan_closed", 84, 52),
        ("sedan_open_trunk", 84, 54),
        ("road_guardrail", 38, 30),
        ("scrub_bush", 38, 32),
        ("trunk_tools", 38, 26),
    ]
    for (name, tw, th), (x0, y0, x1, y1) in zip(prop_specs, bot_boxes[:5]):
        extracted[name] = (fit_sprite_to_pixel_box(rgba[y0:y1, x0:x1], tw, th), "monet_night")

    # Procedural Moonlit Road tiles & FX
    extracted["road_gravel_0"] = (_make_road_tile(0), "monet_night")
    extracted["road_gravel_1"] = (_make_road_tile(1), "monet_night")
    extracted["road_shoulder_n"] = (_make_road_shoulder_tile(True), "monet_night")
    extracted["road_shoulder_s"] = (_make_road_shoulder_tile(False), "monet_night")
    extracted["road_dash"] = (_make_road_dash_tile(), "monet_night")
    extracted["verge_plain_0"] = (_make_verge_tile(0), "monet_night")
    extracted["verge_plain_1"] = (_make_verge_tile(1), "monet_night")
    extracted["headlight_cone"] = (_make_headlight_cone(), "monet_night")
    extracted["mist_wisp"] = (_make_mist_wisp(), "monet_night")
    extracted["moon_mote"] = (make_particle(2, "W"), "monet_night")

    for name, (img, pal) in extracted.items():
        raw_path = raw_dir / f"{name}.png"
        out_path = san_dir / f"{name}.png"
        img.save(raw_path)
        stats = sanitize_sprite(raw_path, out_path, img.width, img.height, pal, alpha_threshold=110)
        print(f"  [Prologue] SANITIZED {name}: {stats['width']}x{stats['height']} ({stats['opaque_pixels']} px)")

    atlas_png = repo_root / "game" / "assets" / "atlases" / "prologue.png"
    atlas_json = repo_root / "game" / "assets" / "atlases" / "prologue.json"
    count = pack_atlas(san_dir, atlas_png, atlas_json, padding=2)
    print(f"PACKED Prologue ({count} sprites) -> {atlas_png} + {atlas_json}")


def _build_act1_atlas(repo_root: Path, sheet_path: Path) -> None:
    raw_dir = repo_root / "tools" / "art_pipeline" / "_raw_act1"
    san_dir = repo_root / "game" / "assets" / "sprites" / "act1_hollow"
    raw_dir.mkdir(parents=True, exist_ok=True)
    san_dir.mkdir(parents=True, exist_ok=True)
    for old in san_dir.glob("*.png"):
        old.unlink()

    rgb = np.array(Image.open(sheet_path).convert("RGB"))
    rgba = remove_sheet_background(rgb, tol=36.0)
    h, w, _ = rgba.shape
    y1 = int(h * 0.36)
    y2 = int(h * 0.70)

    row1 = find_row_components(rgba[:, :, 3], 0, y1, min_area=1200, merge_gap_x=24)
    row2 = find_row_components(rgba[:, :, 3], y1, y2, min_area=1200, merge_gap_x=24)
    row3 = find_row_components(rgba[:, :, 3], y2, h, min_area=1200, merge_gap_x=20)
    print(f"[Act I] Detected row1={len(row1)}, row2={len(row2)}, row3={len(row3)}")
    if len(row1) != 4 or len(row2) != 5 or len(row3) != 6:
        raise RuntimeError(f"Unexpected Act I counts: {len(row1)}, {len(row2)}, {len(row3)}")

    extracted: dict[str, tuple[Image.Image, str]] = {}

    bare_specs = [
        ("henry_bare_idle", 24, 30),
        ("henry_bare_walk_0", 24, 30),
        ("henry_bare_walk_1", 24, 30),
        ("henry_bare_climb", 24, 30),
    ]
    for (name, tw, th), (x0, by0, x1, by1) in zip(bare_specs, row1):
        extracted[name] = (fit_sprite_to_pixel_box(rgba[by0:by1, x0:x1], tw, th), "white_expanse_ice")

    wrap_specs = [
        ("henry_wrap_idle", 24, 30),
        ("henry_wrap_walk_0", 24, 30),
        ("henry_wrap_walk_1", 24, 30),
        ("henry_wrap_climb", 24, 30),
        ("henry_wrap_flint", 30, 28),
    ]
    for (name, tw, th), (x0, by0, x1, by1) in zip(wrap_specs, row2):
        extracted[name] = (fit_sprite_to_pixel_box(rgba[by0:by1, x0:x1], tw, th), "white_expanse_ice")

    # Only snow_rabbit_burrow gets "white_expanse" (with Rabbit Crimson #B83B44)!
    prop_specs = [
        ("raven_peck", 28, 22, "white_expanse_ice"),
        ("raven_fly", 32, 26, "white_expanse_ice"),
        ("snow_rabbit_burrow", 38, 24, "white_expanse"),
        ("wraps_bundle", 30, 22, "white_expanse_ice"),
        ("fallen_spruce", 56, 36, "white_expanse_ice"),
        ("ice_crag", 34, 30, "white_expanse_ice"),
    ]
    for (name, tw, th, pal), (x0, by0, x1, by1) in zip(prop_specs, row3):
        extracted[name] = (fit_sprite_to_pixel_box(rgba[by0:by1, x0:x1], tw, th), pal)

    # Procedural Act I icy terrain tiles, stark crimson blood droplets & cold firepit
    extracted["snow_top_0"] = (make_snow_tile(0), "white_expanse_ice")
    extracted["snow_top_1"] = (make_snow_tile(1), "white_expanse_ice")
    extracted["snow_edge_n_0"] = (make_snow_edge_north(0), "white_expanse_ice")
    extracted["snow_edge_n_1"] = (make_snow_edge_north(1), "white_expanse_ice")
    extracted["snow_edge_e_0"] = (make_snow_edge_east(0), "white_expanse_ice")
    extracted["snow_edge_e_1"] = (make_snow_edge_east(1), "white_expanse_ice")
    extracted["cliff_face_0"] = (make_cliff_face(0), "white_expanse_ice")
    extracted["cliff_face_1"] = (make_cliff_face(1), "white_expanse_ice")
    extracted["cliff_face_2"] = (make_cliff_face(2), "white_expanse_ice")
    extracted["cliff_east_end"] = (make_cliff_east_end(), "white_expanse_ice")
    extracted["stone_steps"] = (make_stone_steps(), "white_expanse_ice")
    extracted["footprints"] = (make_footprints(), "white_expanse_ice")
    extracted["blood_trail_0"] = (_make_blood_trail_sprite(0), "white_expanse")
    extracted["blood_trail_1"] = (_make_blood_trail_sprite(1), "white_expanse")
    extracted["cold_firepit"] = (_make_cold_firepit(), "white_expanse_ice")
    extracted["cold_twigs"] = (_make_act1_tinder_twigs(), "white_expanse_ice")
    extracted["snowflake_sm"] = (make_particle(2, "W"), "white_expanse_ice")
    extracted["snowflake_lg"] = (make_particle(4, "W"), "white_expanse_ice")

    for name, (img, pal) in extracted.items():
        raw_path = raw_dir / f"{name}.png"
        out_path = san_dir / f"{name}.png"
        img.save(raw_path)
        stats = sanitize_sprite(raw_path, out_path, img.width, img.height, pal, alpha_threshold=110)
        print(f"  [Act I] SANITIZED {name}: {stats['width']}x{stats['height']} ({stats['opaque_pixels']} px)")

    atlas_png = repo_root / "game" / "assets" / "atlases" / "act1_hollow.png"
    atlas_json = repo_root / "game" / "assets" / "atlases" / "act1_hollow.json"
    count = pack_atlas(san_dir, atlas_png, atlas_json, padding=2)
    print(f"PACKED Act I ({count} sprites) -> {atlas_png} + {atlas_json}")


def main() -> None:
    repo_root = Path(__file__).resolve().parents[2]
    art_dir = Path(
        r"C:\Users\alika\.gemini\antigravity\brain\78129dc8-eece-4a16-9aa5-b1e4f91ae20d"
    )

    _save_sanitized_sky(
        art_dir / "prologue_monet_night_backdrop_1797163619626.jpg",
        repo_root / "game" / "assets" / "textures" / "monet_night_sky.png",
    )
    _save_sanitized_sky(
        art_dir / "act1_white_expanse_backdrop_1797163623027.jpg",
        repo_root / "game" / "assets" / "textures" / "monet_blizzard_sky.png",
    )

    _build_prologue_atlas(
        repo_root,
        art_dir / "prologue_monet_night_spritesheet_v2_1797163658983.jpg",
    )
    _build_act1_atlas(
        repo_root,
        art_dir / "henry_dorian_act1_spritesheet_1797163627080.jpg",
    )


if __name__ == "__main__":
    main()
