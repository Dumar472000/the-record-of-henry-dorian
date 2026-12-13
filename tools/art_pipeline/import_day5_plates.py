"""Slice, background-remove, grid-sanitize, and pack the approved Phase 3
"Day 5: The Hint" art plates into game/assets/atlases/day5_slice.{png,json}
and game/assets/textures/journal_spread.png.

Every extracted sprite passes through sanitize_sprite.py to guarantee strict
Art Bible palette compliance and zero #000000 / #FFFFFF pixels.
"""

from __future__ import annotations

from collections import deque
from pathlib import Path
import numpy as np
from PIL import Image

from generate_poc_sprites import (
    make_boulder,
    make_cliff_east_end,
    make_cliff_face,
    make_footprints,
    make_grass_tuft,
    make_hint_chalk,
    make_particle,
    make_radial_pastel_halo,
    make_snow_edge_east,
    make_snow_edge_north,
    make_snow_tile,
    make_stone_steps,
)
from pack_atlas import pack_atlas
from sanitize_sprite import sanitize_sprite


def remove_sheet_background(img_rgb: np.ndarray, tol: float = 34.0) -> np.ndarray:
    """Flood-fill background removal from all 4 border edges using corner bg color.

    Using edge-connected flood fill keeps interior pale snow/cloak pixels intact!
    """
    h, w, _ = img_rgb.shape
    # Sample border median color as true background color (~#C8D2DC)
    border = np.concatenate([
        img_rgb[0, :, :],
        img_rgb[-1, :, :],
        img_rgb[:, 0, :],
        img_rgb[:, -1, :],
    ], axis=0)
    bg = np.median(border, axis=0).astype(np.float32)

    diff = np.linalg.norm(img_rgb.astype(np.float32) - bg[None, None, :], axis=-1)
    bg_like = diff <= tol

    visited = np.zeros((h, w), dtype=bool)
    q: deque[tuple[int, int]] = deque()
    for x in range(w):
        if bg_like[0, x]:
            visited[0, x] = True
            q.append((0, x))
        if bg_like[h - 1, x]:
            visited[h - 1, x] = True
            q.append((h - 1, x))
    for y in range(h):
        if bg_like[y, 0] and not visited[y, 0]:
            visited[y, 0] = True
            q.append((y, 0))
        if bg_like[y, w - 1] and not visited[y, w - 1]:
            visited[y, w - 1] = True
            q.append((y, w - 1))

    while q:
        cy, cx = q.popleft()
        for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
            if 0 <= ny < h and 0 <= nx < w and not visited[ny, nx] and bg_like[ny, nx]:
                visited[ny, nx] = True
                q.append((ny, nx))

    rgba = np.zeros((h, w, 4), dtype=np.uint8)
    rgba[:, :, :3] = img_rgb
    rgba[:, :, 3] = np.where(visited, 0, 255)
    return rgba


def find_row_components(
    alpha: np.ndarray,
    y0: int,
    y1: int,
    min_area: int = 800,
    merge_gap_x: int = 24,
) -> list[tuple[int, int, int, int]]:
    """Find left-to-right sprite bounding boxes inside a horizontal band."""
    sub = alpha[y0:y1, :] > 0
    col_has = np.any(sub, axis=0)
    spans: list[tuple[int, int]] = []
    in_span = False
    sx = 0
    for x, val in enumerate(col_has):
        if val and not in_span:
            sx = x
            in_span = True
        elif not val and in_span:
            spans.append((sx, x))
            in_span = False
    if in_span:
        spans.append((sx, len(col_has)))

    # Merge nearby horizontal fragments belonging to the same sprite (e.g., sparks/spruce needles)
    merged: list[tuple[int, int]] = []
    for x0, x1 in spans:
        if merged and x0 - merged[-1][1] <= merge_gap_x:
            merged[-1] = (merged[-1][0], x1)
        else:
            merged.append((x0, x1))

    boxes: list[tuple[int, int, int, int]] = []
    for x0, x1 in merged:
        patch = sub[:, x0:x1]
        area = int(np.sum(patch))
        if area < min_area:
            continue
        ys = np.where(np.any(patch, axis=1))[0]
        by0 = y0 + int(ys[0])
        by1 = y0 + int(ys[-1]) + 1
        boxes.append((x0, by0, x1, by1))
    return boxes


def fit_sprite_to_pixel_box(
    crop_rgba: np.ndarray,
    target_w: int,
    target_h: int,
) -> Image.Image:
    """Aspect-preserving downsample into exact target_w x target_h bottom-centered canvas."""
    im = Image.fromarray(crop_rgba, mode="RGBA")
    src_w, src_h = im.size
    scale = min(target_w / max(1, src_w), target_h / max(1, src_h))
    new_w = max(1, int(round(src_w * scale)))
    new_h = max(1, int(round(src_h * scale)))

    # Use BOX/LANCZOS downsample for RGB+alpha then sharpen cleanly via sanitizer threshold
    resized = im.resize((new_w, new_h), resample=Image.Resampling.BOX)
    canvas = Image.new("RGBA", (target_w, target_h), (0, 0, 0, 0))
    ox = (target_w - new_w) // 2
    oy = target_h - new_h
    canvas.paste(resized, (ox, oy))
    return canvas


def main() -> None:
    repo_root = Path(__file__).resolve().parents[2]
    art_dir = Path(
        r"C:\Users\alika\.gemini\antigravity\brain\bcd869a7-b61a-45cc-b8a7-177547d329ca"
    )
    char_sheet_path = art_dir / "character_sprite_sheet_1797154655996.jpg"
    prop_sheet_path = art_dir / "alpine_pine_basin_spritesheet_v2_1797154692825.jpg"
    journal_path = art_dir / "henry_dorian_journal_backdrop_v2_1797154686064.jpg"

    raw_dir = repo_root / "tools" / "art_pipeline" / "_raw_day5"
    san_dir = repo_root / "game" / "assets" / "sprites" / "day5_slice"
    raw_dir.mkdir(parents=True, exist_ok=True)
    san_dir.mkdir(parents=True, exist_ok=True)
    for old in san_dir.glob("*.png"):
        old.unlink()

    extracted: dict[str, tuple[Image.Image, str]] = {}

    # --- 1. Extract Character Sprites (Henry 6 poses + Dhurwin 4 poses) ---
    char_rgb = np.array(Image.open(char_sheet_path).convert("RGB"))
    char_rgba = remove_sheet_background(char_rgb, tol=30.0)
    ch, cw, _ = char_rgba.shape
    mid_y = ch // 2

    henry_boxes = find_row_components(char_rgba[:, :, 3], 0, mid_y, min_area=1200, merge_gap_x=24)
    dhurwin_boxes = find_row_components(char_rgba[:, :, 3], mid_y, ch, min_area=2000, merge_gap_x=16)
    print(f"Detected {len(henry_boxes)} Henry poses, {len(dhurwin_boxes)} Dhurwin poses")
    if len(henry_boxes) != 6 or len(dhurwin_boxes) < 4:
        raise RuntimeError(f"Unexpected character sprite counts: {len(henry_boxes)}, {len(dhurwin_boxes)}")
    dhurwin_boxes = dhurwin_boxes[:4]

    henry_specs = [
        ("henry_idle_0", 24, 30),
        ("henry_walk_0", 24, 30),
        ("henry_walk_1", 24, 30),
        ("henry_climb", 24, 30),
        ("henry_shiver", 24, 30),
        ("henry_flint", 28, 28),
    ]
    for (name, tw, th), (x0, y0, x1, y1) in zip(henry_specs, henry_boxes):
        extracted[name] = (fit_sprite_to_pixel_box(char_rgba[y0:y1, x0:x1], tw, th), "dhurwin_pastel")

    dhurwin_specs = [
        ("dhurwin_idle", 26, 32),
        ("dhurwin_walk", 26, 32),
        ("dhurwin_point", 28, 32),
        ("dhurwin_sit", 36, 32),
    ]
    for (name, tw, th), (x0, y0, x1, y1) in zip(dhurwin_specs, dhurwin_boxes):
        crop = char_rgba[y0:y1, x0:x1]
        if name == "dhurwin_sit":
            # Trim the small sample campfire on the far right of Dhurwin's seated pose
            crop = crop[:, : int(crop.shape[1] * 0.72)]
            extracted[name] = (fit_sprite_to_pixel_box(crop, 26, 28), "dhurwin_pastel")
        else:
            extracted[name] = (fit_sprite_to_pixel_box(crop, tw, th), "dhurwin_pastel")

    # --- 2. Extract Pine Basin Environment & Prop Sprites (10 props) ---
    prop_rgb = np.array(Image.open(prop_sheet_path).convert("RGB"))
    prop_rgba = remove_sheet_background(prop_rgb, tol=30.0)
    ph, pw, _ = prop_rgba.shape
    pmid_y = ph // 2

    top_props = find_row_components(prop_rgba[:, :, 3], 0, pmid_y - 10, min_area=1500, merge_gap_x=12)
    bot_props = find_row_components(prop_rgba[:, :, 3], pmid_y + 20, ph, min_area=1500, merge_gap_x=12)
    print(f"Detected {len(top_props)} top props, {len(bot_props)} bottom props")
    if len(top_props) != 5 or len(bot_props) != 5:
        raise RuntimeError(f"Unexpected prop counts: {len(top_props)}, {len(bot_props)}")

    top_specs = [
        ("pine_tall", 42, 56),
        ("spruce_windbreak", 52, 36),
        ("log_bridge", 48, 22),
        ("birch_bark", 24, 20),
        ("deadfall_twigs", 26, 20),
    ]
    for (name, tw, th), (x0, y0, x1, y1) in zip(top_specs, top_props):
        extracted[name] = (fit_sprite_to_pixel_box(prop_rgba[y0:y1, x0:x1], tw, th), "dhurwin_pastel")
        if name == "pine_tall":
            extracted["pine_small"] = (
                fit_sprite_to_pixel_box(prop_rgba[y0:y1, x0:x1], 32, 42),
                "dhurwin_pastel",
            )

    bot_specs = [
        ("firepit_unlit", 32, 26),
        ("firepit_lit_0", 32, 36),
        ("cairn_hint", 24, 34),
        ("stump_hint", 28, 28),
        ("raven_perched", 30, 26),
    ]
    for (name, tw, th), (x0, y0, x1, y1) in zip(bot_specs, bot_props):
        extracted[name] = (fit_sprite_to_pixel_box(prop_rgba[y0:y1, x0:x1], tw, th), "dhurwin_pastel")

    # Add a slightly flipped/bobbed second frame for campfire animation so flames feel alive
    lit0 = extracted["firepit_lit_0"][0]
    extracted["firepit_lit_1"] = (lit0.transpose(Image.Transpose.FLIP_LEFT_RIGHT), "dhurwin_pastel")

    # --- 3. Include Clean Crisp Terrain Tiles, Halos & Weather Particles ---
    terrain_and_fx: dict[str, Image.Image] = {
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
        "boulder_snow": make_boulder(),
        "grass_tuft": make_grass_tuft(),
        "footprints": make_footprints(),
        "fire_halo": make_radial_pastel_halo(56, "G", "A"),
        "dhurwin_aura": make_radial_pastel_halo(40, "G", "O"),
        "hint_chalk": make_hint_chalk(),
        "snowflake_sm": make_particle(2, "W"),
        "snowflake_lg": make_particle(4, "W"),
        "ember_spark": make_particle(2, "G"),
        "dust_mote": make_particle(3, "O"),
    }
    for name, img in terrain_and_fx.items():
        extracted[name] = (img, "dhurwin_pastel")

    # Sanitize every sprite strictly through sanitize_sprite.py
    for name, (img, pal) in extracted.items():
        raw_path = raw_dir / f"{name}.png"
        out_path = san_dir / f"{name}.png"
        img.save(raw_path)
        stats = sanitize_sprite(raw_path, out_path, img.width, img.height, pal, alpha_threshold=110)
        print(f"SANITIZED {name}: {stats['width']}x{stats['height']} ({stats['opaque_pixels']} px)")

    atlas_png = repo_root / "game" / "assets" / "atlases" / "day5_slice.png"
    atlas_json = repo_root / "game" / "assets" / "atlases" / "day5_slice.json"
    count = pack_atlas(san_dir, atlas_png, atlas_json, padding=2)
    print(f"PACKED {count} sprites -> {atlas_png} + {atlas_json}")

    # --- 4. Save Sanitized Journal Parchment Spread (960x540, zero #000000/#FFFFFF) ---
    j_im = Image.open(journal_path).convert("RGBA").resize((960, 540), Image.Resampling.LANCZOS)
    j_arr = np.array(j_im)
    j_arr[:, :, :3] = np.clip(j_arr[:, :, :3], 24, 244)
    j_out = repo_root / "game" / "assets" / "textures" / "journal_spread.png"
    j_out.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(j_arr, mode="RGBA").save(j_out)
    print(f"SAVED Journal spread -> {j_out} ({j_arr.shape[1]}x{j_arr.shape[0]})")


if __name__ == "__main__":
    main()
