# AGENTS.md — *The Record of Henry Dorian* Constitution

You are engineering ***The Record of Henry Dorian***, a custom **C++20 / SDL3 (`SDL_GPU`)** top-down oblique 2D atmospheric survival-narrative game with a **Tactile Pixel-Pastel** aesthetic (pixel art + Monet watercolor washes + cold-press paper grain + boiling wax crayon/pastel shaders).

## 1. Non-Negotiable Architecture Invariants
- **Strict Headless Core (`dorian_core`) vs. GPU Shell (`dorian_gpu`):**
  - `engine/core` (ECS, math, fixed timestep, oblique elevation physics, survival math, Dhurwin AI, narrative state machine, save/load) MUST have **zero `#include <SDL3/...>` or GPU dependencies**.
  - All simulation systems must run deterministically and headlessly in `doctest` unit tests.
- **Data-Oriented C++20 Discipline:**
  - Sparse-Set ECS with generational `EntityId`s, POD components, stateless systems, and deferred `CommandBuffer` for structural entity changes. No deep OOP `GameObject` hierarchies.
  - Fixed `60 Hz` (`1.0 / 60.0`) simulation step with accumulator clamped at `0.25s` and `alpha` render interpolation.
  - **Zero-allocation hot loops:** No heap allocations, no `std::string` asset lookups, and no `std::map` lookups inside `update()` or `render()`. Use integer `AssetHandle` IDs and pre-reserved buffers.
  - **RAII Everywhere:** No raw owning `new`/`delete`. Wrap all `SDL_GPU*` handles in move-only RAII types. Compiler flags `/W4 /WX` (warnings as errors) and ASan must stay green.

## 2. Engineering Discipline (Ponytail + Vertical-Slice TDD + Zero Slop)
- **Ponytail (YAGNI / Lazy Senior Dev):** Write the smallest correct abstraction that satisfies the current milestone. Never build speculative multi-threaded job systems, scripting VMs, or unused editor frameworks before a real gameplay need exists.
- **Matt Pocock Vertical-Slice TDD:** For every engine or gameplay feature, write **one** failing `doctest` behavior test through a public seam → write the minimum code to turn it green → refactor cleanly. Never dump horizontal batches of mock-heavy tests.
- **Anti-AI-Slop (Visual & Literary):**
  - Visuals: Strict `480×270` internal pixel grid (`16×16`/`32×32` sprites, zero mixels). **Never use pure `#000000` black**—use wet-ink indigo (`#181C32`) or umber (`#2B211E`). Follow `docs/ART_BIBLE.md`.
  - Narrative: No generic AI prose clichés (*"It's not just X, it's Y"*, melodramatic adjectives). Follow `docs/NARRATIVE_BIBLE.md`.
- **Verification Before Completion:** Never claim a task works until you run `.\scripts\build.ps1 -Test` (and `--capture-scene` + visual `read_file` inspection for rendering/art changes) and verify exit code `0`.

## 3. Git Workflow (Game-Dev GitFlow)
- **`main`:** Shipping / release branch (tagged playable milestones only). Never commit directly to `main`.
- **`develop`:** Integration branch. Must always compile cleanly and pass all `ctest` suites.
- **`feature/<scope>`:** Cut from `develop` for new engine or gameplay features.
- **`fix/<scope>`:** Cut from `develop` for bug fixes.
- **`art/<scope>`:** Cut from `develop` for sprites, shaders, audio, or narrative scripts.
- **`hotfix/<scope>`:** Cut from `main` for urgent release fixes; merge back to both `main` and `develop`.
- Use **Conventional Commits** (`feat:`, `fix:`, `test:`, `refactor:`, `art:`, `docs:`, `chore:`). See `docs/GIT_WORKFLOW.md`.

## 4. Build, Test & Visual Verification Commands (Windows)
- **Build + Run Headless Tests:** `.\scripts\build.ps1 -Test`
- **Build with AddressSanitizer:** `.\scripts\build.ps1 -Preset windows-debug-asan -Test`
- **Capture Headless GPU Screenshot:** `.\build\windows-debug\henry_dorian.exe --capture-scene <scene_id> --out captures/<name>.png`
- **Sanitize & Pack Pixel Assets:** `.\tools\art_pipeline\.venv\Scripts\python.exe tools\art_pipeline\sanitize_sprite.py ...`

## 5. Project Skills (Load On Demand)
- `.agents/skills/cpp-engine-discipline/SKILL.md` — C++20, SDL3 `SDL_GPU`, HLSL hot-reload, ASan rules
- `.agents/skills/tactile-pixel-pastel/SKILL.md` — Palettes, pixel-grid lock, 5-pass shader parameters
- `.agents/skills/narrative-loom/SKILL.md` — 5-Act beats, Foreshadowing Matrix, Henry & Dhurwin voices
- `.agents/skills/visual-playtest-gate/SKILL.md` — Headless `--capture-scene` PNG audit workflow
- `.agents/skills/cpp-security-hardening/SKILL.md` — C++20 memory safety, asset/JSON bounds, supply chain audit
- `.agents/skills/no-ai-slop/SKILL.md` — Literary prose editing & AI-slop pattern detection
- `.agents/skills/antislop-code/SKILL.md` — Code comment hygiene (remove generic AI-slop comments)
- `.agents/skills/ponytail/SKILL.md` & `.agents/skills/tdd/SKILL.md` — YAGNI discipline & vertical-slice TDD
