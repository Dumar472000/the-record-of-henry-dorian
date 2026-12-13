---
name: tactile-pixel-pastel
description: >-
  Use whenever creating, sanitizing, or reviewing sprites, tilemaps, watercolor
  paper textures, color palettes, or HLSL shader passes for The Record of Henry Dorian.
---

# Tactile Pixel-Pastel Art Direction Skill

Enforce the exact visual identity defined in `docs/ART_BIBLE.md`.

## Hard Visual Invariants (Auto-FAIL if Violated)
1. **Strict Pixel-Grid Lock (Zero Mixels):**
   - Internal world framebuffer is fixed at `480×270` (integer scaled cleanly to `960×540`, `1440×810`, `1920×1080`, `3840×2160`).
   - All world sprites & tiles obey a uniform `16×16` or `32×32` texel density. Never mix high-res vector sprites with pixel art or rotate pixel sprites at non-grid sub-pixel angles.
2. **Forbidden Pure Black (`#000000`):**
   - Never output `#000000` in any sprite, outline, shadow, or UI text.
   - Darkest wet-ink outlines use Prussian Indigo (`#181C32`), Pine Charcoal (`#232A34`), or Burnt Umber (`#2B211E`).
3. **Diegetic Medium Separation:**
   - **Cold Reality (Prologue & Act I):** Crisp pixel art + Monet watercolor sky washes + cold-press paper grain (`10–18%` multiply opacity).
   - **Grace & Memory (Dhurwin, "The Hint", Campfires, Journal):** Warm pastel/wax-crayon accents (`crayon_pastel.frag.hlsl` with `6–8 FPS` quantized boiling jitter + paper wax-tooth height mask + Bayer pastel dithering).
4. **Asset Pipeline Mandate:**
   - Every generated pixel sprite MUST pass through `tools/art_pipeline/sanitize_sprite.py` to enforce grid alignment, palette quantization, background transparency, and zero `#000000` pixels before entering `game/assets/`.
   - Every painterly paper scan MUST pass through `tools/art_pipeline/make_seamless_paper.py` to guarantee seamless edge wrap-around and a companion wax-tooth heightmap.
