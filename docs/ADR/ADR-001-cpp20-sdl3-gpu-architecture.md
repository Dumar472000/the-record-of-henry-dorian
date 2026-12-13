# ADR-001: Custom C++20 Engine on SDL3 (`SDL_GPU`) + HLSL (`dxc`) + `doctest`

- **Status:** Accepted
- **Date:** 2026-12-13
- **Deciders:** Ahmed Kamal (`Dumar472000`), Antigravity Engineering Agent

## Context
We are building a custom 2D game engine for *The Record of Henry Dorian*, a tightly polished 1–2 hour top-down oblique 2D survival-narrative game featuring a 5-pass **Tactile Pixel-Pastel** shader pipeline (pixel art + Monet watercolor washes + boiling wax crayon/pastel + paper grain).

The user prefers native **C++** with a reliable modern shader pipeline, zero manual texture drawing (hybrid agentic art pipeline), and rigorous automated TDD/CI discipline. Inspection of the local Windows machine confirmed **MSVC 14.51 (`cl.exe`)**, **CMake**, **Ninja** (via Visual Studio 18 BuildTools), and the **Windows 10/11 SDK DirectX Shader Compiler (`dxc.exe`)** are already installed.

## Decision
1. **Language & Build:** **C++20** built via **CMake 3.25+ + Ninja + MSVC** (`CMakePresets.json`), with `/W4 /WX` warnings-as-errors and an AddressSanitizer (`windows-debug-asan`) preset.
2. **Graphics & Platform:** **SDL3 (`release-3.4.0` via CMake `FetchContent`)** using the modern **`SDL_GPU`** render-pass/command-buffer API (targeting D3D12 on Windows, Vulkan/Metal cross-platform) instead of legacy OpenGL 4.6.
3. **Shader Compilation & Hot Reload:** Author all 5 shader passes in clean **HLSL** (`game/shaders/*.hlsl`), compiled cleanly via the machine's built-in Windows SDK **`dxc.exe`** into DXIL (and SPIR-V when needed), with a runtime **`F5` hot-reload** hook in Debug builds. *(Avoids a 45-minute source build of LLVM/DXC via vcpkg while keeping full modern HLSL power!)*
4. **Architecture Split:**
   - `dorian_core` (static library): Sparse-Set ECS, fixed `60 Hz` timestep, oblique `(x,y,z)` physics, survival simulation, Dhurwin AI, narrative state machine, save/load. **Zero `<SDL3/...>` dependencies.**
   - `dorian_gpu` (static library): RAII `SDL_GPU` wrappers, zero-alloc sprite batcher, 5-pass shader pipeline, and `--capture-scene` headless PNG capture for closed-loop visual QA.
   - `henry_dorian` (executable): Game scenes, shaders, audio (`miniaudio`), and Debug-only Dear ImGui overlay.
5. **Testing & Audio:** **`doctest` (v2.4.11)** for sub-second vertical-slice TDD; **`miniaudio`** (single-header) for procedural snow/wind/fire DSP + adaptive music stems; **`nlohmann/json`** + **`stb_image`/`stb_image_write`** for data/assets/screenshots.

## Consequences
- **Positive:** Fast native builds with zero global package manager setup (`vcpkg` optional, not required); deterministic headless unit testing in milliseconds; future-proof modern GPU API; native offscreen PNG screenshots enable multimodal agentic visual verification.
- **Trade-offs:** `SDL_GPU` requires explicit pipeline state setup compared to immediate-mode wrappers—mitigated by clean RAII wrappers inside `dorian_gpu` and strict Ponytail YAGNI discipline so we only wrap what our 5 shader passes actually need.
