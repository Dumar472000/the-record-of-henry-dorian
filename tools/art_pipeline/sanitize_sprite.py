"""Sanitize pixel-art sprites to strict grid, palette, and Anti-Slop Art Bible rules.

Usage:
    python sanitize_sprite.py input.png output.png --size 32 32 --palette dhurwin_pastel
"""

from __future__ import annotations

import argparse
from pathlib import Path
import numpy as np
from PIL import Image

from palette import FORBIDDEN_COLORS, PALETTES


def sanitize_sprite(
    src_path: Path,
    dst_path: Path,
    width: int,
    height: int,
    palette_name: str,
    alpha_threshold: int = 128,
) -> dict[str, int]:
    if palette_name not in PALETTES:
        raise ValueError(f"Unknown palette '{palette_name}'. Available: {list(PALETTES)}")

    img = Image.open(src_path).convert("RGBA")
    if img.size != (width, height):
        # Nearest-neighbor preserves crisp pixel boundaries (no blurry mixels)
        img = img.resize((width, height), resample=Image.Resampling.NEAREST)

    rgba = np.array(img, dtype=np.uint8)
    rgb = rgba[:, :, :3].astype(np.int32)
    alpha = rgba[:, :, 3]

    # Snap alpha cleanly to 0 or 255 for crisp pixel silhouettes
    opaque_mask = alpha >= alpha_threshold
    rgba[:, :, 3] = np.where(opaque_mask, 255, 0)

    pal = np.array(PALETTES[palette_name], dtype=np.int32)
    # Compute Euclidean RGB distance to nearest palette color for every pixel
    diff = rgb[:, :, None, :] - pal[None, None, :, :]
    dist_sq = np.sum(diff * diff, axis=-1)
    nearest_idx = np.argmin(dist_sq, axis=-1)
    quantized_rgb = pal[nearest_idx].astype(np.uint8)

    rgba[:, :, :3] = np.where(opaque_mask[:, :, None], quantized_rgb, 0)

    # Verify zero forbidden colors among opaque pixels
    opaque_pixels = rgba[opaque_mask][:, :3]
    forbidden_count = 0
    for forbidden in FORBIDDEN_COLORS:
        matches = np.all(opaque_pixels == np.array(forbidden, dtype=np.uint8), axis=-1)
        forbidden_count += int(np.sum(matches))
    if forbidden_count > 0:
        raise AssertionError(f"Sanitizer produced {forbidden_count} forbidden pixels!")

    dst_path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(rgba, mode="RGBA").save(dst_path)

    return {
        "width": width,
        "height": height,
        "opaque_pixels": int(np.sum(opaque_mask)),
        "unique_colors": int(len(np.unique(opaque_pixels, axis=0))) if len(opaque_pixels) else 0,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description="Sanitize sprite to Art Bible grid & palette.")
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--size", nargs=2, type=int, metavar=("W", "H"), default=[32, 32])
    parser.add_argument("--palette", default="dhurwin_pastel", choices=list(PALETTES.keys()))
    args = parser.parse_args()

    stats = sanitize_sprite(args.input, args.output, args.size[0], args.size[1], args.palette)
    print(f"PASS {args.output} ({stats['width']}x{stats['height']}, "
          f"{stats['opaque_pixels']} opaque px, {stats['unique_colors']} palette colors)")


if __name__ == "__main__":
    main()
