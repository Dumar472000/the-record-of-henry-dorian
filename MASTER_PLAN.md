# Master Plan: *The Record of Henry Dorian*

> **Status:** Vision & Architecture **LOCKED** (Ready for Phase 0 Execution)  
> **Title:** *The Record of Henry Dorian* *(Subtitle: A Parable in Pigment & Frost)*  
> **Genre:** Top-Down Oblique 2D Exploration & Punishing Atmospheric Survival-Narrative (*A Short Hike* meets *Undertale* & *The Long Dark*)  
> **Signature Aesthetic:** **Tactile Pixel-Pastel** — Crisp Pixel Art fused with Monet-style Watercolor Washes, Cold-Press Paper Grain, and Hand-Drawn Crayon/Pastel Strokes  
> **Engine Stack:** Custom **C++20/23** Engine on **SDL3 (`SDL_GPU` + `SDL_shadercross`)**, **HLSL Multi-Pass Shaders**, **`miniaudio`**, **CMake + Ninja + MSVC**  
> **Scope:** Tightly Polished **1–2 Hour Indie Masterpiece** (Zero Filler)

---

## 1. Locked Creative & Technical Decisions

| Dimension | Locked Decision |
| :--- | :--- |
| **Title** | ***The Record of Henry Dorian*** *(A Parable in Pigment & Frost)* |
| **Perspective** | **Top-Down Oblique 2D Exploration** (leaning toward *A Short Hike*: layered terrain elevation, snow ledges, gentle climbing/clambering, scenic ridge lookouts, compact interconnected alpine valley) |
| **Language & Graphics** | **C++20/23** + **SDL3 (`SDL_GPU` → D3D12/Vulkan/Metal)** + **`SDL_shadercross`** (write shaders once in HLSL with runtime hot-reload!) |
| **Survival & Tone** | **Story-first & atmospheric, YET genuinely punishing survival** (hypothermia, windchill, dampness, exhaustion, dread have real bite; fair shelter checkpoints prevent soft-locks). Day-1 vulnerability handled tastefully (shivering silhouette / tattered minimal state until scavenging early wraps/pelts). |
| **Sabotaged-Car Mystery** | **Stays hauntingly unanswered** — subtle interpretive clues (an unexplained detail or scrap in Henry's record/home) let players draw their own conclusions. |
| **Art Asset Pipeline** | **100% Hybrid Agentic Art Pipeline** — zero manual drawing needed from you; combines `image-generator` (watercolor/paper/concept), Pixel-Art MCP + deterministic Python grid/palette sanitizer, procedural shader masks, and automated in-engine PNG screenshot critique. |
| **Target Scope** | **1–2 hour tightly crafted indie masterpiece** — dense verticality, unforgettable emotional arc, museum-grade visual and mechanical polish. |
| **Machine Readiness** | **MSVC (`cl.exe` v14.51), `CMake`, `Ninja`** already detected in Visual Studio 18 BuildTools; `git`, `python`, `node`, `bun`, `winget` ready! |

---

## 2. Executive Vision & Core Pillars

Rooted in your story draft in [The_Mysterious_Record_of_Henry_Dorian_copy.docx](./The_Mysterious_Record_of_Henry_Dorian_copy.docx), this game turns an impossible ordeal into a tactile, unforgettable parable about courage, fragility, and unseen grace:

1. **Ludonarrative Harmony (Punishing Survival → Earned Grace):** Because the cold, snowdrifts, and encroaching dread genuinely threaten Henry in Acts I–II, **Dhurwin Mulyall's** arrival on Day 5 isn't just a plot beat—it feels like an urgent, miraculous lifeline. And when Dhurwin vanishes in Act IV, losing his companion button forces Henry (and the player) to prove they truly internalized every lesson.
2. **Tactile Mixed-Media Identity ("The Classic Monet"):** Your opening prose explicitly describes the moonlight clouds as manifesting *"a classic Monet."* Our custom `SDL_GPU` renderer makes **medium equal meaning**: harsh reality is crisp pixel art washed in icy watercolor, while *"The Hint"* and **Dhurwin** bleed into the frame as living wax crayon and warm pastel chalk.
3. **Oblique Alpine Verticality (*A Short Hike* Spirit):** Rather than a flat grid, the valley rises in stepped snowy terraces, fallen-log bridges, icy gullies, and wind-scoured lookout ridges. Climbing costs warmth and stamina; reaching high ridges rewards you with sweeping camera pull-backs over watercolor peaks and distant clues.
4. **Native C++ Craft with Zero Bloat & Zero AI Slop:** Clean data-oriented C++20/23 governed by **Ponytail** (YAGNI discipline), **Matt Pocock Vertical-Slice TDD** (`doctest`), **Superpowers** verification, **ASan/UBSan + `clang-tidy`**, and strict visual/literary anti-slop rubrics.

---

## 3. Complete Story & Gameplay Blueprint (1–2 Hour Pacing)

### 3.1 Core Characters
- **Henry Dorian:** Disorganized, anxious, ordinary city man whose quiet resilience surprises even himself. Mechanically fragile at first (slow in deep snow, trembling hands fail flint-striking, low cold tolerance), steadily growing capable through survival and Dhurwin's guidance.
- **Dhurwin Mulyall:** Henry's enigmatic Day-5 mentor and friend. Calm, wryly compassionate, intimately familiar with wind patterns, deadfall tinder, and forgotten shepherd paths. Mechanically guides Henry rather than brute-forcing physics—visually outlined with subtly boiling pastel & crayon strokes.

### 3.2 Five-Act Structure (Compact Interconnected Valley)

| Act | Est. Time | Story Beats (From Your Draft → Original Finale) | Gameplay, Survival & Aesthetic Arc |
| :--- | :--- | :--- | :--- |
| **Prologue**<br>*The Monet Night* | 8 min | Sabotaged car (**two** tires slashed despite being brand new). Silver-lined dark clouds, diamond-flame moonlight over misty plains. Rummaging the messy trunk for spare, lug wrench, and jack. Rapid footsteps in the dark. Impact. | Atmospheric opening introducing oblique movement, object inspection, and the Monet moonlight watercolor palette. Ends abruptly on blackout. |
| **Act I**<br>*Days 1–4: The White Expanse* | 20 min | Wakes to `CAW! CAW!!` — ravens plucking at his feet; bump on the back of his head; stripped and freezing amid jagged snow peaks after a receding blizzard *(portrayed tastefully as a shivering silhouette until scavenging early bark/cloth wraps)*. Follows bright crimson blood across white snow to the injured snow rabbit; struggles and fails to light sticks; endures four punishing days fighting hypothermia and creeping dread. | **Punishing Survival Phase.** Stark icy pixel art + cold-press indigo/cream watercolor washes. Windchill spikes on exposed ridges; trudging snow drains warmth/stamina; dread narrows vision and quickens heartbeat. Zero pastel/crayon warmth yet. |
| **Act II**<br>*Day 5: The Hint* | 15 min | Impending doom while foraging. Strange lingering sounds just behind him. **"The Hint"** emerges—impossible stacked cairns, warm chalk marks on pine bark, soft humming—where *"tangible reality could unequivocally be confused with the realms of fiction."* Following the trail leads Henry to **Dhurwin Mulyall**. | **Sensory & Mechanical Breakthrough.** First glowing **crayon & pastel strokes** appear on pixel snow. Unlocks the **`Call / Ask Dhurwin`** companion mechanic and the first successful fire lit *together*. |
| **Act III**<br>*The Long Crossing* | 35 min | Traversing 3 compact, vertical interconnected valley zones (Frozen Pine Basin, Trapper's Ridge & Cabin, Cracked Glacial Tarn) toward the mountain pass. Dhurwin teaches firecraft, wind-sheltering, trail-reading, and breath-calming against dread. | **Companion Synergy + Subtle Foreshadowing.** Warm apricot/ochre/sage pastels bloom near Dhurwin and campfires. **Environmental clues** reward observant players: only *one* set of footprints stays in fresh snow; ice reflections show only Henry; shared food remains untouched; cabin guestbook has only Henry's handwriting; Dhurwin never moves physical latches directly—he guides Henry's hands. |
| **Act IV**<br>*The Whiteout Ascent* | 18 min | A brutal whiteout seals the final ridge overlooking distant valley lights. Henry collapses near the summit. Dhurwin stays beside him through the night: *"Courage is walking one step past the dark."* At dawn, Henry wakes beneath a fallen spruce beside a glowing fire built by his own frostbitten hands—Dhurwin is gone, leaving a single pastel chalk stroke pointing down the pass. | **Mechanical Subversion & Peak Test.** Pressing `Call Dhurwin` triggers soft fading echoes, then silence. The survival systems hit peak intensity—Henry must climb ledges, shelter from gusts, and kindle emergency sparks *entirely alone* using every skill he learned. |
| **Act V**<br>*The Record (Epilogue)* | 10 min | Picked up on the valley road and brought home. Henry pleads for rescuers to go back for Dhurwin Mulyall and opens his weathered notebook. Quietly, the pieces click: single tracks on the ridge, one set of entries, and the portrait/maps of Dhurwin sketched in *Henry's own hand* in faded wax crayon—yet no unorganized city man who couldn't spark a twig on Day 2 could have found a forgotten shepherd's pass in a −30°C blizzard alone. | **The Realization & Haunting Loose Thread.** In his quiet study under Monet clouds, one final prompt invites you to press `Call Dhurwin`. No sprite appears—only a warm pastel breeze rippling across the watercolor windowpane. *(On his desk sits one quiet, unanswered detail hinting at the sabotaged tires—never explained, left for the player to wonder.)* Henry opens a clean page and titles it: *The Mysterious Record of Henry Dorian.* |

### 3.3 Punishing Yet Fair Survival Mechanics (Diegetic UI)
- **Four Intertwined Survival States** (Zero ugly MMO health bars—all communicated through art, shader, animation, and sound):
  1. **Core Warmth:** Drains continuously in cold; drops rapidly in open-ridge windchill or wet snow. Shown via creeping frost crystallization on the paper edges, breath plumes, and shivering animations. Restored by sheltered fires, warm wraps, and heated forage.
  2. **Stamina / Footing:** Drains when clambering up oblique snow ledges or sprinting through deep drifts. Overexertion increases cold drain—forcing smart route-planning (*A Short Hike* traversal meets real survival risk).
  3. **Hunger / Strength:** Low calories cap max warmth recovery and slow fire-starting.
  4. **Dread (Mental Steadiness):** Climbs in darkness, isolation, and raven/blizzard ambushes; distorts shadows with scratchy charcoal tremors and muffled heartbeat audio. Calmed by **deep breathing** (callback to your Prologue!), firelight, and Dhurwin's presence.
- **Fair Stakes on Collapse:** Freezing or succumbing to dread never deletes progress or soft-locks the story—Henry blacks out and wakes barely clinging to life at the last sheltered landmark/fire with reduced warmth/tinder and heightened frost tremor, making every expedition genuinely tense and meaningful.

---

## 4. Art Direction: The "Tactile Pixel-Pastel" Shader Pipeline

### 4.1 Five-Pass `SDL_GPU` HLSL Rendering Pipeline
Every frame renders through five disciplined passes compiled via **`SDL_shadercross`** (hot-reloadable at runtime by pressing `F5`!):

1. **Pass 0 — Monet Watercolor Backdrop (`watercolor_sky.frag.hlsl`):**
   - Low-frequency hand-crafted watercolor sky & distant mountain washes with subtle animated wet-edge pigment bleed (Simplex noise UV displacement on soft edges) and drifting blizzard mist.
2. **Pass 1 — Crisp Oblique Pixel-Art World (`480×270` Offscreen Render Target, Integer Scaled):**
   - All characters, stepped snow ledges, pines, cabins, ravens, and footprints adhere strictly to a **16×16 / 32×32 pixel grid** (zero mixels, zero sub-pixel sprite rotation).
   - **Oblique Elevation Sorting:** Sprites sort cleanly by `(worldY - groundOffset, elevationZ)` with grounded soft-ink contact shadows so climbing ledges reads effortlessly.
   - **No Pure Black (`#000000`):** Darkest lines use wet-ink Prussian indigo (`#181C32`), pine charcoal, or burnt umber.
   - **Organic Tile Overflow:** Snow banks, bushes, and bark edges spill 2–4 pixels past tile seams to break grid rigidity.
3. **Pass 2 — Diegetic Crayon & Pastel Pass (`crayon_pastel.frag.hlsl`):**
   - Applied intentionally to **Dhurwin Mulyall**, **"The Hint" clues**, **campfire embers/halos**, and **Journal overlays**.
   - **Boiling Crayon Edge Jitter:** Quantized pseudo-random UV offset stepped at **6–8 FPS** for living hand-drawn warmth (with an accessibility slider to reduce/disable motion).
   - **Cold-Press Wax-Tooth Mask:** Samples the paper heightmap so crayon pigment catches realistically on raised paper fibers.
   - **Bayer Pastel Dithering:** Smooth gradients are forbidden—light falloff breaks into stylized chalky stippling mapped to pastel ramps.
4. **Pass 3 — Atmospheric Lighting & Emotional Palette LUT (`palette_grade.frag.hlsl`):**
   - Smooth 3D/1D pigment LUT transitions driven by story Act, warmth, and proximity to Dhurwin:
     - *Prologue:* Monet Silver, Midnight Prussian Blue, Misty Slate
     - *Act I (Isolation):* Cold-Press Cream, Glacial Indigo, Stark Crimson (rabbit blood)
     - *Acts II–III (Dhurwin):* Warm Apricot Pastel, Chalk Ochre, Soft Sage, Ember Gold
     - *Act V (Epilogue):* Dawn Rose, Paper Sepia, Quiet Amber
5. **Pass 4 — Unified Paper Canvas Composite (`paper_composite.frag.hlsl`):**
   - Seamless cold-press watercolor paper albedo + subtle normal texture multiplied at **10–18% opacity** with gentle parallax drift, plus frost-edge crystallization shader when Henry's warmth is critically low.

---

## 5. Hybrid Agentic Art Pipeline (Zero Manual Drawing)

Since you will not be drawing textures yourself, we treat art creation as a **strict, verifiable engineering pipeline** combining MCPs, generative models, deterministic Python post-processing, and visual inspection:

### 5.1 Three-Tier Asset Generation Architecture

```text
[1. Concept & Painterly Media]          [2. Crisp Pixel-Art Sprites & Tiles]         [3. Deterministic Post-Processing & QA]
  Antigravity `image-generator`           Pixel-Art MCP Server                         Python `tools/art_pipeline/` (Pillow/NumPy)
  (Nano Banana)                           (PixelLab MCP / Sprite Fusion MCP            ├── Enforce exact 16x16 / 32x32 pixel grid
  ├── Seamless cold-press paper scans      OR local `light-vp/pixelart-mcp`)           ├── Quantize strictly to ART_BIBLE palette
  ├── Paper height/tooth normal maps      ├── 4/8-dir Henry & Dhurwin walk/climb       ├── Remove backgrounds & fix 1px wet-ink outlines
  ├── Monet watercolor sky washes         ├── Ravens, snow rabbit, campfires, pines    ├── Pack Texture Atlases + JSON UV metadata
  └── Biome color keys & moodboards       └── Organic-overflow snow/ledge tilesets     └── Auto-render in C++ `--capture-scene` → PNG
                                                                                            ↓
                                                                                 Antigravity Multimodal Visual Audit (`read_file`)
                                                                                 PASS / FAIL against Anti-Slop & Art Bible Rubric
```

### 5.2 Art MCP & Tool Setup (Phase 0)
- **Painterly Textures & Concept Keys:** Built-in **`image-generator`** subagent (already active in Antigravity—no extra setup!) refined with a Python seamless-tiling & heightmap script (`tools/art_pipeline/make_seamless_paper.py`).
- **Pixel Sprites & Multi-Direction Animations:**
  - *Primary Option (Remote MCP, highest sprite consistency):* **PixelLab MCP** (`https://api.pixellab.ai/mcp`) or **Sprite Fusion MCP** — purpose-built for true grid-aligned 16×16/32×32 pixel sprites, 4/8-direction rotations, walk/climb animations, and style-locked tilesets.
  - *Zero-Cost Local Fallback / Companion:* **`light-vp/pixelart-mcp`** (local Python/Pillow MCP) + our own custom `tools/art_pipeline/` sprite quantizer, palette locker, and atlas packer so we are **never blocked** by external API credits!
- **Closed-Loop Visual QA (Native C++ Advantage):** We build a `--capture-scene <scene_id> --frame <n> --out <path.png>` headless GPU screenshot command right into our C++ engine binary. Whenever we create or tweak a sprite, tilemap, or HLSL shader, Antigravity compiles, renders the live scene to PNG, opens it with `read_file`, and critiques pixel clarity, palette harmony, and crayon/watercolor balance!

---

## 6. Custom C++20/23 Game Engine Architecture

### 6.1 Core Technology Stack (Lean, Modern, Proven)

| Subsystem | Library / Choice | Why This Choice |
| :--- | :--- | :--- |
| **Language** | **C++20** (MSVC 14.51 / Clang compatible) | Zero GC stutters, full cache/memory control, concepts & `std::span` for clean safe code. |
| **Window, Input & Modern GPU** | **SDL3 (`SDL_GPU`)** | Modern render-pass & command-buffer API over **Direct3D 12, Vulkan, and Metal**—without raw Vulkan's 5,000 lines of boilerplate; also handles windows, gamepad, and file I/O. |
| **Shader Pipeline** | **`SDL_shadercross` + DXC (HLSL)** | Write shaders once in clean HLSL; automatically cross-compiles to DXIL/SPIR-V/MSL with **live runtime hot-reload (`F5`)**! |
| **Build & Dependencies** | **CMake 3.25+ + Ninja + `vcpkg` manifest** (or `FetchContent` pinned tags) | Already have MSVC + CMake + Ninja installed via Visual Studio BuildTools; reproducible pinned dependencies. |
| **Audio Engine** | **`miniaudio`** (single-header C/C++) | Zero external bloat; supports both **procedural real-time DSP synthesis** (blizzard wind, snow crunches, crackling fire, heartbeat) and streaming adaptive music stems. |
| **Testing (TDD)** | **`doctest`** (header-only, ultra-fast compile) | Sub-second incremental test builds for Matt Pocock vertical-slice Red-Green-Refactor TDD! |
| **Data & Serialization** | **`nlohmann/json`** + **`stb_image` / `stb_image_write`** | Clean typed JSON for LDtk/Tiled maps, dialogue graphs, save snapshots, and headless PNG screenshot export. |
| **DevTools Overlay** | **Dear ImGui (SDL3 + `SDL_GPU` backend, Debug-only)** | Live in-engine tuning of crayon jitter, paper opacity, palette LUTs, survival curves, and ECS entity inspection. |
| **Safety & Quality** | **MSVC `/W4 /WX` + ASan (`/fsanitize=address`) + `clang-tidy`** | Catches memory leaks, buffer overflows, and undefined behavior immediately on every test run. |

### 6.2 Repository Layout

```text
henry-dorian-game/
├── AGENTS.md                        # Antigravity workspace constitution (< 24 KB)
├── CLAUDE.md                        # Optional thin shim pointing to AGENTS.md
├── CMakeLists.txt                   # Root CMake (C++20, strict warnings, ASan option)
├── CMakePresets.json                # Windows MSVC + Ninja Debug/ASan/Release presets
├── vcpkg.json                       # Pinned native dependencies (sdl3, sdl3-shadercross, doctest, etc.)
├── .clang-tidy                      # Modern C++20 Core Guidelines static analysis rules
├── .clang-format                    # Deterministic formatting
├── .agents/
│   ├── hooks.json                   # PostToolUse build/test hook & PreToolUse safety guardrails
│   ├── rules/                       # Scoped C++ engine, shader, and narrative rules
│   └── skills/                      # Installed community + 4 custom project SKILL.md modules
├── docs/
│   ├── GDD.md                       # Living Game Design Document (mechanics, survival tuning)
│   ├── ART_BIBLE.md                 # Exact pigment hex palettes, pixel scale, shader specs
│   ├── NARRATIVE_BIBLE.md           # 5-Act script, Foreshadowing Matrix, Dhurwin voice guide
│   └── ADR/                         # Architecture Decision Records
├── engine/                          # Reusable, game-agnostic custom C++20 2D engine
│   ├── include/dorian/
│   │   ├── core/                    # Fixed-timestep loop (60Hz + alpha), SeededRNG, EventBus, Log
│   │   ├── ecs/                     # Sparse-set ECS, generational EntityID, deferred CommandBuffer
│   │   ├── math/                    # Vec2/Vec3 (x,y,z oblique), Mat4, AABB, SpatialHash, Easing
│   │   ├── render/                  # SDL_GPU RHI, SpriteBatcher, ShaderHotReloader, OffscreenCapture
│   │   ├── assets/                  # Integer AssetHandle registry, TextureAtlas, LDtk/Tiled loader
│   │   ├── input/                   # Action maps, keyboard/gamepad, input buffering
│   │   ├── audio/                   # miniaudio mixer busses + procedural wind/snow/fire DSP nodes
│   │   ├── narrative/               # Typed dialogue/flag graph, trigger zones, journal state
│   │   └── persistence/             # Versioned JSON save/load + deterministic input replay
│   ├── src/                         # Implementation files
│   └── tests/                       # Fast headless `doctest` vertical-slice TDD suite
├── game/                            # "The Record of Henry Dorian" gameplay, shaders & content
│   ├── src/
│   │   ├── systems/                 # Oblique elevation/climbing, Survival (Warmth/Dread), Dhurwin AI, Hints
│   │   ├── scenes/                  # Prologue + Acts I–V + Valley interconnect
│   │   ├── ui/                      # Diegetic Sketchbook Journal & minimal prompts
│   │   └── debug/                   # Dear ImGui live shader/survival/ECS overlay (Debug builds only)
│   ├── shaders/                     # HLSL source files (hot-reloaded at runtime!)
│   │   ├── sprite_batch.vert.hlsl
│   │   ├── sprite_batch.frag.hlsl
│   │   ├── watercolor_sky.frag.hlsl
│   │   ├── crayon_pastel.frag.hlsl
│   │   ├── palette_grade.frag.hlsl
│   │   └── paper_composite.frag.hlsl
│   └── assets/                      # Packed atlases, paper scans, tilemaps, dialogue JSON, audio stems
└── tools/
    └── art_pipeline/                # Python scripts: palette quantizer, grid checker, atlas packer, seamless paper
```

### 6.3 Non-Negotiable Engine Invariants
1. **Strict Headless Core (`engine_core` library) vs. GPU Shell (`engine_gpu` library):** All ECS, physics, oblique elevation, survival math, Dhurwin AI, dialogue graphs, and save/load compile **with zero SDL/GPU dependencies**, enabling lightning-fast headless `doctest` TDD and deterministic input-replay tests.
2. **Sparse-Set ECS + Generational Entity IDs + Deferred Command Buffer:** Cache-friendly contiguous POD arrays; no mid-iteration structural mutation; zero OOP `GameObject` inheritance trees.
3. **Fixed `60Hz` Simulation Timestep + `alpha` Render Interpolation:** Clamps frame spikes at `0.25s`; smoothly interpolates transforms at 60/120/144/240Hz.
4. **Zero-Allocation Hot Loop & RAII Everywhere:** Pre-allocated vertex staging buffers (`std::vector` reserved once), integer `AssetHandle` IDs (no `std::string` lookups in `update()`/`render()`), and RAII wrappers around every `SDL_GPU*` resource (zero manual `new`/`delete`).

---

## 7. Professional Agentic Setup (Antigravity + Gemini Models)

### 7.1 Installed & Recommended Plugins / MCPs
- **Installed:**
  - ✅ **Superpowers** (`antigravity-plugins-partners/plugin/superpowers`) — Planning, brainstorming, TDD, systematic debugging, code review, verification-before-completion.
  - ✅ **Chrome DevTools** (`antigravity-plugins-official/plugin/chrome-devtools-plugin`) — Available if we ever ship a web/WASM build or web-based level/art inspection dashboard.
- **Recommended to Add:**
  - **Context7** (`antigravity-plugins-partners/plugin/context7`) — **High priority for C++ + SDL3!** Since `SDL_GPU` and `SDL_shadercross` are modern APIs, Context7 pulls exact up-to-date header signatures and examples so the agent never confuses SDL2 and SDL3 APIs.
  - **Optional Art MCP:** PixelLab MCP (`api.pixellab.ai/mcp`) or local `light-vp/pixelart-mcp` (configured in `~/.gemini/config/mcp_config.json` during Phase 0).
  - **Optional Code Governance:** **SonarQube** or **CodeRabbit** from the Antigravity Marketplace for automated C++ bug/security sweeps.

### 7.2 Workspace Rules (`AGENTS.md`) & Community Skills (`.agents/skills/`)
- **`AGENTS.md` (Primary Antigravity Rule File, kept < 5 KB):** Encodes C++20 standards, zero-raw-owning-pointers, headless-vs-GPU boundary, Ponytail YAGNI discipline, vertical-slice TDD mandate, pixel-grid lock, and exact `cmake --build` / `ctest` commands.
- **Community Skills to Install into `.agents/skills/`:**
  1. **Ponytail** (`DietrichGebert/ponytail`) — Enforces "lazy senior engineer" YAGNI so our custom C++ engine stays razor-lean instead of drowning in unused abstractions.
  2. **Matt Pocock Skills** (`mattpocock/skills` — `/tdd`, `/code-review`) — Strict vertical-slice Red-Green-Refactor through public engine seams (adapted cleanly for `doctest`!).
  3. **Anti-AI-Slop — Visual/Code** (`miqdadbadjuber/anti-slop`) — Hard PASS/FAIL gate blocking generic UI, lazy boilerplate, and ungrounded aesthetics.
  4. **No-AI-Slop — Literary Prose** (`petergyang/no-ai-slop`) — Purges AI writing clichés from Henry's journal, clues, and Dhurwin's dialogue.
  5. **Security & Hardening Audit** (`agentic-hardening-skill`) — Audits native C++ memory safety (ASan/UBSan coverage), untrusted JSON/asset parsing bounds, and pinned dependency provenance.
- **4 Custom Project Skills We Will Author:**
  1. **`tactile-pixel-pastel`** — Exact `480×270` FBO rules, forbidden `#000000`, biome hex palettes, HLSL shader parameter bounds, and anti-mixel checks.
  2. **`cpp-engine-discipline`** — Sparse-set ECS patterns, RAII `SDL_GPU` wrappers, zero-alloc frame rules, and CMake/Ninja/ASan build commands.
  3. **`narrative-loom`** — Enforces the **Foreshadowing Matrix** (every Act III area contains subtle environmental proof without giving away the twist) and preserves Henry/Dhurwin's human literary voices.
  4. **`visual-playtest-gate`** — Compiles the C++ engine, runs `--capture-scene` across test scenes/passes, inspects the output PNGs via `read_file`, and issues a PASS/FAIL visual critique.
- **Antigravity Hooks (`.agents/hooks.json`):**
  - `PostToolUse` (after `.cpp`/`.hpp`/`.hlsl` edits): Runs fast incremental Ninja compile + `ctest --output-on-failure` (or HLSL shader syntax validation) so broken C++ or shader typos are caught on the spot.
  - `PreToolUse`: Blocks destructive shell commands against `assets/` or accidental git resets.

---

## 8. Step-by-Step Development Roadmap (1–2 Hour Masterpiece)

### Phase 0: Toolchain, Bibles & Agentic Scaffolding *(Days 1–3)*
1. Verify/wire Visual Studio BuildTools (`cl.exe`, `cmake`, `ninja`) + install `vcpkg` (via `git clone` / bootstrap) so `SDL3`, `SDL3_shadercross`, `directx-dxc`, `doctest`, `nlohmann-json`, `miniaudio`, and `imgui` build cleanly out of the box.
2. Initialize Git repo + CMake presets (`windows-debug-asan`, `windows-release`) + `.clang-tidy` + `.clang-format`.
3. Write `AGENTS.md`, `.agents/hooks.json`, install the 5 community skills, and author our 4 custom project skills.
4. Author `docs/ART_BIBLE.md` (with 3 generated visual style targets/moodboards via `image-generator`), `docs/GDD.md`, and `docs/NARRATIVE_BIBLE.md` (complete 5-Act beat sheet + Foreshadowing Matrix).
5. Build `tools/art_pipeline/` (Python palette quantizer, pixel-grid validator, atlas packer, seamless paper/heightmap generator).
- **Phase 0 Gate:** Empty C++20 SDL3 window opens + `ctest` runs a passing smoke test under ASan + Art Bible moodboards approved by you!

### Phase 1: Core Headless C++20 Engine via Strict TDD *(Weeks 1–2)*
- Build `engine_core` strictly via Matt Pocock vertical-slice TDD (`doctest`):
  1. Generational Entity Manager, Sparse-Set ECS, and deferred Command Buffer.
  2. Fixed `60Hz` simulation loop with `alpha` interpolation & deterministic `SeededRNG`.
  3. **Oblique 2.5D Physics & Elevation:** `(x, y, z)` coordinates, stepped snow-ledge heightmaps, climbing/clambering checks, AABB/circle collision, spatial hash.
  4. Input Action Mapper (keyboard + gamepad + buffering) & EventBus.
  5. Narrative State Machine (dialogue trees, story flags, Journal records) & versioned Save/Load + deterministic input replay.
- **Phase 1 Gate:** 100% deterministic headless `doctest` suite green under MSVC `/W4 /WX` + ASan; zero SDL/GPU leaks into `engine_core`; Ponytail bloat audit passed.

### Phase 2: Signature "Tactile Pixel-Pastel" `SDL_GPU` Renderer Proof-of-Concept *(Weeks 2–3)*
- Build `engine_gpu` on `SDL_GPU` + `SDL_shadercross`:
  - Zero-alloc batched sprite renderer (Y+Z oblique sorting, texture atlas support, contact shadows).
  - Runtime HLSL hot-reloader (`F5`) + Dear ImGui live shader/LUT tuner (Debug builds).
  - Built-in `--capture-scene` offscreen GPU render-to-PNG CLI for automated visual QA.
- Implement all 5 HLSL passes (`watercolor_sky`, `480×270` pixel world, `crayon_pastel` boiling edge + wax-tooth + Bayer dither, `palette_grade` LUT, `paper_composite` + frost edge).
- Generate initial test assets via our **Hybrid Agentic Art Pipeline** and build a 1-screen **"Campfire on the Snow Ridge" playable visual prototype** (Henry + Dhurwin + stepped snow ledge + swaying pines + falling snow + warm campfire glow).
- **Phase 2 Gate:** Locked 60–144 FPS; live visual screenshots reviewed with you and passing the `visual-playtest-gate` & Anti-Slop rubric!

### Phase 3: Playable Vertical Slice — *"Day 5: The Hint"* *(Weeks 4–6)*
- Build one complete, shippable-quality **10–15 minute vertical slice** covering Henry's freezing Day-5 forage across a stepped pine hollow, discovering **The Hint** (glowing crayon clues in pixel snow), meeting **Dhurwin Mulyall**, lighting their first campfire together, and flipping open Henry's diegetic Journal.
- Integrate **`miniaudio`** procedural blizzard wind, crunching snow footsteps, raven calls, crackling fire, and sparse adaptive piano/cello motif.
- Playtest and tune **punishing survival curves** (warmth drain, windchill on exposed ledges, stamina climbing, dread vignette) until tension feels palpable yet fair.
- **Phase 3 Gate:** A complete, atmospheric, playable vertical slice proving engine, art, audio, survival tension, and emotional resonance work in harmony.

### Phase 4: Full 5-Act Production *(Weeks 7–12)*
- **Prologue:** *The Monet Night* (sabotaged car, two slashed tires, messy trunk search, footsteps).
- **Act I:** *Days 1–4* (ravens wake-up, shivering survival, makeshift wraps, snow rabbit beat, failed fire, dread).
- **Acts II–III:** *The Long Crossing* (3 compact, vertical interconnected valley zones with *A Short Hike*-style climbing shortcuts, lookout vistas, Dhurwin cooperation, and every scene verified against the Foreshadowing Matrix).
- **Act IV:** *The Whiteout Ascent* (Dhurwin's final night, mechanical subversion of `Call Dhurwin`, peak solo survival climb to the ridge overlooking town lights).
- **Act V:** *The Record* (rescue, notebook realization, haunting unanswered car-sabotage hint, final Monet-window `Call Dhurwin` prompt, credits).

### Phase 5: Hardening, Polish & Ship *(Weeks 13–14)*
- **Security, Memory & Stability Audit:** Full ASan soak test, fuzzing save/map JSON parsers, zero compiler/`clang-tidy` warnings, deterministic full-game replay check.
- **Ponytail Audit & Performance Pass:** `< 3ms` CPU+GPU frame budget at 1080p/4K integer scaling, clean asset packaging.
- **Anti-Slop Literary & Accessibility Pass:** Line-by-line dialogue/journal polish; accessibility toggles (crayon jitter intensity, high-contrast journal text, colorblind-safe clue symbols, remappable controls, optional "Story Comfort" survival toggle alongside default "True Frost" punishing mode).
- **Release Packaging:** Standalone signed/zipped Windows build (portable executable + assets, zero external runtime installs required; Steam / itch.io ready).
