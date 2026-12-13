cmake_minimum_required(VERSION 3.25)
project(TheRecordOfHenryDorian VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(DORIAN_BUILD_TESTS "Build headless doctest unit tests" ON)
option(DORIAN_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(DORIAN_ENABLE_IMGUI "Enable Debug-only Dear ImGui live tuner" ON)

# Helper interface for strict warnings on project-owned targets only
add_library(dorian_warnings INTERFACE)
if(MSVC)
    target_compile_options(dorian_warnings INTERFACE /W4 /WX /permissive- /utf-8 /external:anglebrackets /external:W0)
    if(DORIAN_ENABLE_ASAN)
        target_compile_options(dorian_warnings INTERFACE /fsanitize=address)
        target_link_options(dorian_warnings INTERFACE /INCREMENTAL:NO)
    endif()
else()
    target_compile_options(dorian_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror)
    if(DORIAN_ENABLE_ASAN)
        target_compile_options(dorian_warnings INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dorian_warnings INTERFACE -fsanitize=address,undefined)
    endif()
endif()

# Pinned FetchContent dependencies (immutable release tags only)
include(FetchContent)

set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.4.0
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.4.11
    GIT_SHALLOW    TRUE
)

set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)

# Pinned immutable commit SHA for header-only stb_image / stb_image_write
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        21866938dc8288aec83f31bb02e655a0d3847cd7
)

# Pinned immutable release tag for single-header miniaudio procedural DSP engine
FetchContent_Declare(
    miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG        0.11.25
    GIT_SHALLOW    TRUE
)

# Pinned immutable release tag for Debug-only Dear ImGui (SDL3 + SDL_GPU backend)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.92.9
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(SDL3 nlohmann_json stb miniaudio)
add_library(stb_headers INTERFACE)
target_include_directories(stb_headers SYSTEM INTERFACE ${stb_SOURCE_DIR})
add_library(miniaudio_headers INTERFACE)
target_include_directories(miniaudio_headers SYSTEM INTERFACE ${miniaudio_SOURCE_DIR})

set(DORIAN_USE_IMGUI OFF)
if(DORIAN_ENABLE_IMGUI AND NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    FetchContent_MakeAvailable(imgui)
    add_library(imgui_sdl3 STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlgpu3.cpp
    )
    target_include_directories(imgui_sdl3 SYSTEM PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )
    target_link_libraries(imgui_sdl3 PUBLIC SDL3::SDL3-static)
    set(DORIAN_USE_IMGUI ON)
endif()
if(DORIAN_BUILD_TESTS)
    # doctest v2.4.11 declares cmake_minimum_required(VERSION 3.0); allow CMake 4.x compatibility
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    FetchContent_MakeAvailable(doctest)
endif()

# Locate Windows SDK DirectX Shader Compiler (dxc) for HLSL passes
find_program(DXC_EXECUTABLE
    NAMES dxc dxc.exe
    HINTS
        "C:/Program Files (x86)/Windows Kits/10/bin/10.0.26100.0/x64"
        "C:/Program Files (x86)/Windows Kits/10/bin/10.0.22621.0/x64"
)
if(DXC_EXECUTABLE)
    message(STATUS "Found HLSL shader compiler (DXC): ${DXC_EXECUTABLE}")
else()
    message(WARNING "DXC not found on PATH; HLSL shader compilation will require Windows SDK DXC.")
endif()

# --- 1. Headless Engine Core (ZERO SDL3 / GPU dependencies) ---
add_library(dorian_core STATIC
    engine/src/assets/sprite_atlas.cpp
    engine/src/core/fixed_timestep.cpp
    engine/src/core/rng.cpp
    engine/src/gameplay/act1_hollow_scene.cpp
    engine/src/gameplay/companion.cpp
    engine/src/gameplay/day5_slice.cpp
    engine/src/gameplay/firecraft.cpp
    engine/src/gameplay/prologue_scene.cpp
    engine/src/gameplay/scene_manager.cpp
    engine/src/gameplay/survival.cpp
    engine/src/input/input_state.cpp
    engine/src/narrative/narrative_state.cpp
    engine/src/persistence/save_system.cpp
    engine/src/physics/oblique_world.cpp
    engine/src/render/pixel_ui.cpp
    engine/src/render/sprite_batch.cpp
)
target_include_directories(dorian_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/include
)
target_link_libraries(dorian_core
    PUBLIC  nlohmann_json::nlohmann_json
    PRIVATE dorian_warnings
)

# --- 2. GPU & Platform Shell (SDL3 + SDL_GPU + miniaudio) ---
add_library(dorian_gpu STATIC
    engine/src/audio/audio_engine.cpp
    engine/src/render/gpu_context.cpp
    engine/src/render/pastel_renderer.cpp
    engine/src/render/shader_compiler.cpp
    engine/src/render/stb_impl.cpp
)
target_include_directories(dorian_gpu PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/include
)
target_link_libraries(dorian_gpu
    PUBLIC  dorian_core SDL3::SDL3-static
    PRIVATE stb_headers miniaudio_headers dorian_warnings
)
target_compile_definitions(dorian_gpu PRIVATE
    DORIAN_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    $<$<BOOL:${DXC_EXECUTABLE}>:DORIAN_DXC_PATH="${DXC_EXECUTABLE}">
)

# --- 2b. Build-Time HLSL -> DXIL Shader Compilation (Windows SDK DXC) ---
set(DORIAN_SHADER_SOURCES
    game/shaders/fullscreen.vert.hlsl
    game/shaders/sprite_batch.vert.hlsl
    game/shaders/sprite_batch.frag.hlsl
    game/shaders/watercolor_sky.frag.hlsl
    game/shaders/crayon_pastel.frag.hlsl
    game/shaders/palette_grade.frag.hlsl
    game/shaders/texture_blit.frag.hlsl
    game/shaders/paper_composite.frag.hlsl
)
set(DORIAN_SHADER_OUTPUTS "")
if(DXC_EXECUTABLE)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    foreach(SHADER_REL ${DORIAN_SHADER_SOURCES})
        get_filename_component(SHADER_NAME "${SHADER_REL}" NAME)
        string(REGEX REPLACE "\\.hlsl$" ".dxil" SHADER_DXIL_NAME "${SHADER_NAME}")
        set(SHADER_SRC "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_REL}")
        set(SHADER_OUT "${CMAKE_CURRENT_BINARY_DIR}/shaders/${SHADER_DXIL_NAME}")
        if(SHADER_NAME MATCHES "\\.vert\\.hlsl$")
            set(SHADER_PROFILE "vs_6_0")
        else()
            set(SHADER_PROFILE "ps_6_0")
        endif()
        add_custom_command(
            OUTPUT "${SHADER_OUT}"
            COMMAND "${DXC_EXECUTABLE}" -T ${SHADER_PROFILE} -E main -WX -Fo "${SHADER_OUT}" "${SHADER_SRC}"
            DEPENDS "${SHADER_SRC}"
            COMMENT "Compiling HLSL shader ${SHADER_NAME} (${SHADER_PROFILE})"
            VERBATIM
        )
        list(APPEND DORIAN_SHADER_OUTPUTS "${SHADER_OUT}")
    endforeach()
    add_custom_target(dorian_shaders ALL DEPENDS ${DORIAN_SHADER_OUTPUTS})
endif()

# --- 3. Game Executable: The Record of Henry Dorian ---
add_executable(henry_dorian
    game/src/act1_presenter.cpp
    game/src/day5_presenter.cpp
    game/src/debug_tuner.cpp
    game/src/main.cpp
    game/src/prologue_presenter.cpp
)
target_link_libraries(henry_dorian
    PRIVATE dorian_gpu dorian_warnings
)
if(DORIAN_USE_IMGUI)
    target_link_libraries(henry_dorian PRIVATE imgui_sdl3)
    target_compile_definitions(henry_dorian PRIVATE DORIAN_ENABLE_IMGUI=1)
endif()
target_compile_definitions(henry_dorian PRIVATE
    DORIAN_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
if(TARGET dorian_shaders)
    add_dependencies(henry_dorian dorian_shaders)
endif()

# --- 4. Headless Unit Tests (doctest + ctest) ---
if(DORIAN_BUILD_TESTS)
    enable_testing()
    add_executable(dorian_core_tests
        engine/tests/test_main.cpp
        engine/tests/test_fixed_timestep.cpp
        engine/tests/test_rng_and_math.cpp
        engine/tests/test_ecs.cpp
        engine/tests/test_oblique_world.cpp
        engine/tests/test_input_and_events.cpp
        engine/tests/test_narrative_and_save.cpp
        engine/tests/test_sprite_batch.cpp
        engine/tests/test_survival.cpp
        engine/tests/test_firecraft_and_companion.cpp
        engine/tests/test_day5_slice.cpp
        engine/tests/test_phase4a_scenes.cpp
    )
    target_link_libraries(dorian_core_tests
        PRIVATE dorian_core doctest::doctest dorian_warnings
    )
    add_test(NAME dorian_core_tests COMMAND dorian_core_tests)
endif()
