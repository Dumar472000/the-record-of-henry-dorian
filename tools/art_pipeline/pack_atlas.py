"""Pack sanitized pixel-art PNG sprites into a power-of-two texture atlas + JSON manifest."""

from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
from PIL import Image


def pack_atlas(src_dir: Path, out_png: Path, out_json: Path, padding: int = 2) -> int:
    files = sorted(p for p in src_dir.glob("*.png") if p.is_file())
    if not files:
        raise FileNotFoundError(f"No PNG sprites found in {src_dir}")

    sprites = [(p.stem, Image.open(p).convert("RGBA")) for p in files]
    max_w = max(im.width for _, im in sprites) + padding
    max_h = max(im.height for _, im in sprites) + padding
    cols = max(1, math.ceil(math.sqrt(len(sprites))))
    rows = math.ceil(len(sprites) / cols)

    atlas_w = 1 << math.ceil(math.log2(max(16, cols * max_w)))
    atlas_h = 1 << math.ceil(math.log2(max(16, rows * max_h)))
    atlas = Image.new("RGBA", (atlas_w, atlas_h), (0, 0, 0, 0))

    entries: dict[str, dict[str, float | int]] = {}
    for idx, (name, im) in enumerate(sprites):
        col = idx % cols
        row = idx // cols
        x = col * max_w
        y = row * max_h
        atlas.paste(im, (x, y))
        entries[name] = {
            "x": x,
            "y": y,
            "w": im.width,
            "h": im.height,
            "u0": x / atlas_w,
            "v0": y / atlas_h,
            "u1": (x + im.width) / atlas_w,
            "v1": (y + im.height) / atlas_h,
        }

    out_png.parent.mkdir(parents=True, exist_ok=True)
    out_json.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(out_png)
    out_json.write_text(
        json.dumps({"atlasWidth": atlas_w, "atlasHeight": atlas_h, "sprites": entries}, indent=2),
        encoding="utf-8",
    )
    return len(sprites)


def main() -> None:
    parser = argparse.ArgumentParser(description="Pack pixel sprites into a texture atlas.")
    parser.add_argument("src_dir", type=Path)
    parser.add_argument("--png", type=Path, required=True)
    parser.add_argument("--json", type=Path, required=True)
    args = parser.parse_args()

    count = pack_atlas(args.src_dir, args.png, args.json)
    print(f"Packed {count} sprites -> {args.png} + {args.json}")


if __name__ == "__main__":
    main()
