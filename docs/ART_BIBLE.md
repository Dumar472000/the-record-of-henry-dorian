# Art Bible: *Tactile Pixel-Pastel*

> **Core Thesis:** The entire game is experienced as pages of *The Mysterious Record of Henry Dorian*—a living hybrid of **crisp pixel memory**, **Monet-like watercolor atmosphere**, **cold-press cotton paper**, and **hand-drawn wax crayon / pastel strokes**.

---

## 1. Golden Visual Laws (Non-Negotiable)

1. **Strict `480×270` Internal Pixel Framebuffer:**
   - World sprites, tiles, and elevation ledges render onto a `480×270` offscreen target (16:9), integer-scaled cleanly (`×2` 960×540, `×4` 1920×1080, `×8` 3840×2160).
   - **Zero Mixels:** Every pixel entity obeys uniform `16×16` or `32×32` texel density. Never scale sprites arbitrarily or rotate pixel quads off-grid.
2. **Pure Black (`#000000`) Is Strictly Forbidden:**
   - Every outline, shadow, and night sky uses rich pigment darks so shadows read as wet ink and indigo watercolor rather than harsh digital holes.
3. **Medium = Meaning (Diegetic Contrast):**
   - **Pixel Art + Icy Watercolor:** Harsh tangible reality (snow, cliffs, ravens, hypothermia, isolation).
   - **Wax Crayon + Warm Pastel:** Grace, imagination, warmth, **"The Hint"**, **Dhurwin Mulyall**, campfire halos, and Henry's handwritten Journal sketches.
4. **Organic Tile Overflow:**
   - Environment tiles (snowdrifts, pine boughs, rock ledges) intentionally bleed 2–4 pixels past tile bounds so the terrain feels hand-painted rather than tiled on a spreadsheet.

---

## 2. Canonical Curated Pigment Palettes

### Palette A — Prologue: *The Monet Night*
| Role | Name | Hex | Usage |
| :--- | :--- | :--- | :--- |
| Deep Ink | Prussian Midnight | `#181C32` | Outlines, deep cloud shadows (never `#000000`) |
| Shadow Wash | Storm Indigo | `#27314F` | Misty plains, silhouettes |
| Midtone | Slate Mist | `#4C5E7D` | Shrubs, car silhouette, fog layers |
| Highlight | Silver Lining | `#9FB4C7` | Cloud edges, damp road sheen |
| Accent | Diamond Moonlight | `#E8F1F5` | Piercing moonlight beams, headlights |

### Palette B — Act I: *The White Expanse (Isolation)*
| Role | Name | Hex | Usage |
| :--- | :--- | :--- | :--- |
| Deep Ink | Glacial Charcoal | `#1E2538` | Ravens, jagged rock outlines, tree trunks |
| Deep Snow Shadow | Alpine Blue-Gray | `#4A5D7A` | Cliff undersides, oblique contact shadows |
| Mid Snow | Frost Wash | `#A8BDD1` | Snow terraces, blizzard horizon |
| Paper White | Cold-Press Cream | `#EDEAE1` | Primary snow highlight (warm paper, never sterile `#FFFFFF`) |
| Stark Shock | Rabbit Crimson | `#B83B44` | Fresh blood trail on snow (sole vivid color in Act I!) |

### Palette C — Acts II–III: *Dhurwin's Pastel & Wax Crayon*
| Role | Name | Hex | Usage |
| :--- | :--- | :--- | :--- |
| Warm Ink | Burnt Umber | `#3A2B28` | Cabin timber, Dhurwin's soft sketch contours |
| Earthy Sage | Pine Pastel | `#6F8F7D` | Sheltered evergreens, moss, pine-bark tea |
| Chalk Ochre | Lantern Ochre | `#D9A760` | "The Hint" chalk glyphs, cairn markers |
| Soft Peach | Ember Apricot | `#E89B7C` | Dhurwin's scarf/aura, campfire pastel rim |
| Cream Glow | Candle Wax | `#F7E3BE` | Fire cores, warm breath of grace |

### Palette D — Act V: *The Record (Epilogue Dawn)*
| Role | Name | Hex | Usage |
| :--- | :--- | :--- | :--- |
| Ink | Sepia Quill | `#3B2F2F` | Study shadows, handwritten notebook ink |
| Paper | Aged Parchment | `#EFE5D1` | Notebook pages, morning window light |
| Pastel | Dawn Rose | `#D99B9B` | Horizon clouds, final pastel window breeze |
| Accent | Quiet Gold | `#E6C27A` | Desk lamp, sunrise glint |

---

## 3. Five-Pass `SDL_GPU` HLSL Shader Specifications

1. **`watercolor_sky.frag.hlsl` (Pass 0):**
   - Renders Monet cloud/peak washes using 2-octave Simplex noise UV edge displacement (`strength: 0.008`) to mimic wet pigment bleeding into cotton fibers.
2. **`sprite_batch.vert/frag.hlsl` (Pass 1 — `480×270` FBO):**
   - Batched textured quads sorted by `(worldY - groundOffset, elevationZ)` with soft oblique contact shadows in Alpine Blue-Gray (`#4A5D7A` at `40%` alpha).
3. **`crayon_pastel.frag.hlsl` (Pass 2 — Diegetic Overlay):**
   - **Boiling Edge Jitter:** Stepped time `floor(uTime * 7.0)` (7 FPS) offsets UV edges by `±0.6` pixel along alpha boundary.
   - **Wax-Tooth Paper Mask:** Modulates pastel opacity by cold-press paper heightmap so crayon skips slightly over paper valleys.
   - **Bayer 4×4 Pastel Dithering:** Quantizes firelight and Dhurwin's aura into chalky stippled bands.
4. **`palette_grade.frag.hlsl` (Pass 3):**
   - Smoothly interpolates scene shadow/midtone/highlight tint across Act mood LUTs + increases warm saturation within radial distance of campfires and Dhurwin.
5. **`paper_composite.frag.hlsl` (Pass 4 — Final Swapchain Present):**
   - Multiplies seamless cold-press paper texture at `14%` opacity (camera-linked subtle drift `0.15×`), overlays frost crystallization mask around screen borders when `Warmth < 35`, and adds subtle charcoal vignette tremor when `Dread > 50`.

---

## 4. Visual Anti-Slop Rubric (Mandatory PASS/FAIL Gate)

Every sprite sheet, paper texture, and `--capture-scene` PNG must pass all 5 checks:
- **No Mixels:** Single crisp pixel density across all world objects.
- **No `#000000` / `#FFFFFF` Extremes:** Uses Cold-Press Cream (`#EDEAE1`) and Wet-Ink Indigo/Umber.
- **Readable Silhouette at 1×:** Henry, Dhurwin, ravens, ledges, and clues are immediately legible even without zooming in.
- **Restrained Paper Texture:** Grain supports mood (`10–18%`), never turns into noisy mud.
- **Cohesive Palette Discipline:** No random neon glow, plastic gradients, or out-of-palette pixels.
