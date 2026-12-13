"""Automated smoke tests for tools/art_pipeline (palette lock, zero #000000, seamless paper, atlas)."""

from __future__ import annotations

import json
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image

from make_seamless_paper import generate_paper_textures
from pack_atlas import pack_atlas
from palette import FORBIDDEN_COLORS
from sanitize_sprite import sanitize_sprite


def test_pipeline() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)

        # 1. Create a deliberately "sloppy" test sprite containing pure #000000 & #FFFFFF at 47x47
        sloppy = np.zeros((47, 47, 4), dtype=np.uint8)
        sloppy[5:40, 5:40] = [0, 0, 0, 255]        # Forbidden pure black
        sloppy[12:30, 12:30] = [255, 255, 255, 255] # Forbidden pure white
        sloppy[18:24, 18:24] = [232, 155, 124, 255] # Ember Apricot
        raw_path = root / "raw_henry.png"
        Image.fromarray(sloppy, mode="RGBA").save(raw_path)

        sanitized_dir = root / "sanitized"
        out_sprite = sanitized_dir / "henry_idle.png"
        stats = sanitize_sprite(raw_path, out_sprite, 32, 32, "dhurwin_pastel")
        assert stats["width"] == 32 and stats["height"] == 32
        assert stats["opaque_pixels"] > 0

        # Double-check zero forbidden colors on disk
        loaded = np.array(Image.open(out_sprite).convert("RGBA"))
        opaque = loaded[loaded[:, :, 3] == 255][:, :3]
        for bad in FORBIDDEN_COLORS:
            assert not np.any(np.all(opaque == np.array(bad, dtype=np.uint8), axis=-1))

        # 2. Pack atlas & verify JSON UV manifest
        atlas_png = root / "atlas.png"
        atlas_json = root / "atlas.json"
        count = pack_atlas(sanitized_dir, atlas_png, atlas_json)
        assert count == 1
        manifest = json.loads(atlas_json.read_text(encoding="utf-8"))
        assert "henry_idle" in manifest["sprites"]
        assert manifest["sprites"]["henry_idle"]["w"] == 32

        # 3. Verify seamless paper & heightmap dimensions
        albedo, tooth = generate_paper_textures(root / "textures", size=64, seed=42)
        assert Image.open(albedo).size == (64, 64)
        assert Image.open(tooth).size == (64, 64)

    print("ALL ART PIPELINE TESTS PASSED")


if __name__ == "__main__":
    test_pipeline()
