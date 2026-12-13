"""Generate deterministic seamless cold-press watercolor paper albedo & wax-tooth heightmap.

Produces tileable wrap-around textures (zero visible seams) for Pass 2 (crayon wax-tooth)
and Pass 4 (cold-press paper composite) in the SDL_GPU shader pipeline.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import numpy as np
from PIL import Image


def _tileable_fbm(size: int, seed: int, octaves: list[tuple[int, float]]) -> np.ndarray:
    """Generate smooth periodic 2D value noise using FFT-filtered tileable grids."""
    rng = np.random.default_rng(seed)
    acc = np.zeros((size, size), dtype=np.float32)
    weight_sum = 0.0

    for freq, amp in octaves:
        grid = rng.random((freq, freq), dtype=np.float32)
        # Smooth periodic upsampling via bilinear wrap interpolation
        y_coords = np.linspace(0, freq, size, endpoint=False)
        x_coords = np.linspace(0, freq, size, endpoint=False)
        y0 = np.floor(y_coords).astype(np.int32) % freq
        x0 = np.floor(x_coords).astype(np.int32) % freq
        y1 = (y0 + 1) % freq
        x1 = (x0 + 1) % freq
        ty = (y_coords - np.floor(y_coords))[:, None]
        tx = (x_coords - np.floor(x_coords))[None, :]
        # Smoothstep curve for organic paper fibers
        sy = ty * ty * (3.0 - 2.0 * ty)
        sx = tx * tx * (3.0 - 2.0 * tx)

        c00 = grid[y0[:, None], x0[None, :]]
        c10 = grid[y0[:, None], x1[None, :]]
        c01 = grid[y1[:, None], x0[None, :]]
        c11 = grid[y1[:, None], x1[None, :]]
        top = c00 * (1.0 - sx) + c10 * sx
        bot = c01 * (1.0 - sx) + c11 * sx
        layer = top * (1.0 - sy) + bot * sy
        acc += layer * amp
        weight_sum += amp

    norm = acc / max(weight_sum, 1e-6)
    return (norm - norm.min()) / max(float(norm.max() - norm.min()), 1e-6)


def generate_paper_textures(out_dir: Path, size: int = 256, seed: int = 1898) -> tuple[Path, Path]:
    out_dir.mkdir(parents=True, exist_ok=True)

    # Cold-press cotton paper tooth: medium dimples + fine fiber grain
    tooth = _tileable_fbm(
        size,
        seed=seed,
        octaves=[(8, 0.25), (16, 0.30), (32, 0.25), (64, 0.14), (128, 0.06)],
    )
    # Subtle directional cotton fiber weave
    fiber = _tileable_fbm(size, seed=seed + 77, octaves=[(32, 0.5), (64, 0.5)])
    height = np.clip(tooth * 0.78 + fiber * 0.22, 0.0, 1.0)

    # Warm cold-press cream albedo (#EDEAE1 ± subtle pigment modulation)
    base_rgb = np.array([237.0, 234.0, 225.0], dtype=np.float32)
    shade = 0.88 + height * 0.12
    albedo = np.clip(base_rgb[None, None, :] * shade[:, :, None], 16, 252).astype(np.uint8)

    albedo_path = out_dir / "cold_press_paper_albedo.png"
    tooth_path = out_dir / "cold_press_paper_tooth.png"

    Image.fromarray(albedo, mode="RGB").save(albedo_path)
    Image.fromarray(np.clip(height * 255.0, 0, 255).astype(np.uint8), mode="L").save(tooth_path)
    return albedo_path, tooth_path


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate seamless cold-press paper textures.")
    parser.add_argument("--out", type=Path, default=Path("game/assets/textures"))
    parser.add_argument("--size", type=int, default=256)
    parser.add_argument("--seed", type=int, default=1898)
    args = parser.parse_args()

    albedo, tooth = generate_paper_textures(args.out, size=args.size, seed=args.seed)
    print(f"Generated seamless paper albedo: {albedo}")
    print(f"Generated wax-tooth heightmap:   {tooth}")


if __name__ == "__main__":
    main()
