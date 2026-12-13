#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dorian::render {

enum class ShaderStage : std::uint8_t {
    Vertex = 0,
    Fragment = 1,
};

struct ShaderPaths {
    std::filesystem::path hlsl_dir;
    std::filesystem::path dxil_cache_dir;
    std::filesystem::path dxc_executable;
};

/// Resolves game/shaders, build shader cache, and Windows SDK dxc.exe.
[[nodiscard]] ShaderPaths discover_shader_paths();

/// Loads precompiled DXIL or compiles HLSL via dxc.exe (always recompiles when force_recompile=true).
[[nodiscard]] std::optional<std::vector<std::uint8_t>> load_or_compile_dxil(
    const ShaderPaths& paths,
    std::string_view shader_stem,
    ShaderStage stage,
    bool force_recompile,
    std::string& out_error);

} // namespace dorian::render
