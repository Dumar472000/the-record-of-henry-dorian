---
name: visual-playtest-gate
description: >-
  Use after any change to HLSL shaders, sprites, tilemaps, lighting LUTs, or camera
  framing to capture an offscreen GPU PNG and perform a visual anti-slop audit.
---

# Visual Playtest Gate (Native C++ Offscreen Capture)

Never declare a rendering, shader, or art change complete on compilation alone.

## Mandatory Verification Steps
1. **Build cleanly:** Run `.\scripts\build.ps1 -Test` and confirm exit code `0`.
2. **Render offscreen frame:** Run:
   `.\build\windows-debug\game\henry_dorian.exe --capture-scene <scene_id> --out captures/<scene_id>.png`
3. **Inspect visually:** Call `read_file` on `captures/<scene_id>.png`.
4. **Score against PASS/FAIL Rubric:**
   - [ ] **Pixel Integrity:** Sharp integer-scaled pixels, zero mixels, readable silhouettes at `480×270`.
   - [ ] **No Pure Black:** Shadows/outlines stay in wet-ink indigo/umber pigment tones.
   - [ ] **Tactile Unification:** Cold-press paper grain subtly unifies the scene (`10–18%`) without muddying contrast.
   - [ ] **Diegetic Crayon Contrast:** Where Dhurwin / Hints / Fire appear, warm pastel/crayon strokes clearly pop against icy watercolor frost.
   - [ ] **Oblique Readability:** Elevation ledges and contact shadows make climbable paths immediately legible.
5. **Gate:** If any item fails, fix the shader/asset and re-capture until all 5 items PASS.
