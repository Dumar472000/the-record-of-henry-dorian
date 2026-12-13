---
name: cpp-engine-discipline
description: >-
  Use whenever writing, modifying, or debugging C++20 engine code, SDL3 SDL_GPU
  renderers, HLSL shaders, CMakeLists.txt, or doctest unit tests in this repository.
---

# C++20 & SDL3 (`SDL_GPU`) Engine Discipline

## Core Rules
1. **Headless Core Boundary:** Code under `engine/include/dorian/core`, `ecs`, `math`, `input`, `narrative`, `persistence` and `game/src/systems` MUST NOT include `<SDL3/...>`. Graphics/windowing/audio backends live strictly in `dorian_gpu` / platform adapters.
2. **Modern C++20 Safety:**
   - Use `std::span`, `std::string_view`, `std::optional`, `std::unique_ptr`, and C++20 concepts instead of raw owning pointers or C-style arrays.
   - Wrap every `SDL_GPU*` handle (`SDL_GPUDevice`, `SDL_GPUGraphicsPipeline`, `SDL_GPUTexture`, `SDL_GPUBuffer`) in a move-only RAII wrapper so destruction order is guaranteed.
   - Compile cleanly under `/W4 /WX` (zero warnings) and pass AddressSanitizer (`/fsanitize=address`).
3. **Zero-Allocation Frame Loop:**
   - Pre-reserve ECS component arrays, sprite batch staging vectors, and particle pools at init/scene load.
   - Never call `std::string` construction, `new`, or `std::unordered_map` string lookups inside `fixed_update()` or `render()`.
4. **SDL3 `SDL_GPU` & HLSL Shaders:**
   - Write all shaders in HLSL (`game/shaders/*.vert.hlsl` and `*.frag.hlsl`).
   - Compile via Windows SDK `dxc.exe` (DXIL for D3D12, SPIR-V for Vulkan) using CMake custom commands or runtime hot-reload (`F5`).
   - Validate shader changes by compiling shaders AND running `--capture-scene`.
5. **Vertical-Slice TDD (`doctest`):**
   - Write one failing behavior test in `engine/tests/` through public APIs.
   - Implement the smallest correct code (Ponytail YAGNI rule) to pass.
   - Refactor cleanly; run `.\scripts\build.ps1 -Test` and verify 0 failures before committing.
