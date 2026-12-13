# The Record of Henry Dorian
*A Parable in Pigment & Frost*

A custom **C++20 / SDL3 (`SDL_GPU`)** top-down oblique 2D atmospheric survival-narrative game built around a signature **Tactile Pixel-Pastel** aesthetic—combining crisp pixel art (`480×270`), Monet-inspired watercolor washes, cold-press paper grain, and hand-drawn wax crayon/pastel shaders.

---

## Documentation
- **[MASTER_PLAN.md](./MASTER_PLAN.md)** — Complete vision, architecture, art pipeline, agentic workflow, and phased roadmap
- **[docs/GIT_WORKFLOW.md](./docs/GIT_WORKFLOW.md)** — Game-dev GitFlow branching model (`main`, `develop`, `feature/*`, `fix/*`, `hotfix/*`) & GitHub push guide
- **[docs/GDD.md](./docs/GDD.md)** — Game Design Document (oblique elevation, punishing survival, Dhurwin companion mechanics)
- **[docs/ART_BIBLE.md](./docs/ART_BIBLE.md)** — Pigment palettes, pixel-grid rules, 5-pass HLSL shader pipeline, and Anti-Slop rubric
- **[docs/NARRATIVE_BIBLE.md](./docs/NARRATIVE_BIBLE.md)** — 5-Act story blueprint, Foreshadowing Matrix, and character voice guides
- **[docs/ADR/ADR-001-cpp20-sdl3-gpu-architecture.md](./docs/ADR/ADR-001-cpp20-sdl3-gpu-architecture.md)** — Core engine stack decision record

---

## Quick Build (Windows — MSVC + CMake + Ninja)

From a **Developer Command Prompt for VS** (or using `./scripts/build.ps1`):

```powershell
# Configure + Build + Run headless TDD unit tests
.\scripts\build.ps1 -Test

# Run the game window (or capture a headless GPU screenshot)
.\build\windows-debug\game\henry_dorian.exe
```

## Git Branching Overview
- **`main`** — Shipping / release branch (tagged playable milestones & releases; game-dev equivalent of `prod`)
- **`develop`** — Integration branch (always builds cleanly and passes all unit tests)
- **`feature/<name>`** — New engine/game features branched from `develop`
- **`fix/<name>`** — Bug fixes branched from `develop`
- **`hotfix/<name>`** — Emergency release fixes branched from `main`
- **`art/<name>`** — Art, shader, audio, and narrative content passes branched from `develop`
