cmake_minimum_required(VERSION 3.25)
project(TheRecordOfHenryDorian VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(DORIAN_BUILD_TESTS "Build headless doctest unit tests" ON)
option(DORIAN_ENABLE_ASAN "Enable AddressSanitizer" OFF)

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

FetchContent_MakeAvailable(SDL3 nlohmann_json)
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
    engine/src/core/fixed_timestep.cpp
    engine/src/core/rng.cpp
    engine/src/input/input_state.cpp
    engine/src/narrative/narrative_state.cpp
    engine/src/persistence/save_system.cpp
    engine/src/physics/oblique_world.cpp
)
target_include_directories(dorian_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/include
)
target_link_libraries(dorian_core
    PUBLIC  nlohmann_json::nlohmann_json
    PRIVATE dorian_warnings
)

# --- 2. GPU & Platform Shell (SDL3 + SDL_GPU) ---
add_library(dorian_gpu STATIC
    engine/src/render/gpu_context.cpp
)
target_include_directories(dorian_gpu PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/include
)
target_link_libraries(dorian_gpu
    PUBLIC  dorian_core SDL3::SDL3-static
    PRIVATE dorian_warnings
)

# --- 3. Game Executable: The Record of Henry Dorian ---
add_executable(henry_dorian
    game/src/main.cpp
)
target_link_libraries(henry_dorian
    PRIVATE dorian_gpu dorian_warnings
)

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
    )
    target_link_libraries(dorian_core_tests
        PRIVATE dorian_core doctest::doctest dorian_warnings
    )
    add_test(NAME dorian_core_tests COMMAND dorian_core_tests)
endif()
