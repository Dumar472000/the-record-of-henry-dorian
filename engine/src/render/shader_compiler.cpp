#include "dorian/render/shader_compiler.hpp"

#include <fstream>
#include <iterator>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace dorian::render {

namespace {

std::optional<std::vector<std::uint8_t>> read_binary_file(const std::filesystem::path& p,
                                                          std::string& out_error) {
    std::ifstream ifs(p, std::ios::binary);
    if (!ifs.is_open()) {
        out_error = "Failed to open shader binary: " + p.string();
        return std::nullopt;
    }
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(ifs)),
                                    std::istreambuf_iterator<char>());
    if (bytes.empty()) {
        out_error = "Shader binary is empty: " + p.string();
        return std::nullopt;
    }
    return bytes;
}

#ifdef _WIN32
bool run_dxc_process(const std::filesystem::path& dxc_exe,
                     const std::filesystem::path& hlsl_path,
                     const std::filesystem::path& dxil_path,
                     ShaderStage stage,
                     std::string& out_error) {
    if (dxc_exe.empty() || !std::filesystem::exists(dxc_exe)) {
        out_error = "dxc.exe not found at: " + dxc_exe.string();
        return false;
    }

    std::error_code ec;
    std::filesystem::create_directories(dxil_path.parent_path(), ec);

    const std::wstring profile = (stage == ShaderStage::Vertex) ? L"vs_6_0" : L"ps_6_0";
    std::wstring cmd = L"\"" + dxc_exe.wstring() + L"\" -T " + profile +
                       L" -E main -WX -Fo \"" + dxil_path.wstring() + L"\" \"" +
                       hlsl_path.wstring() + L"\"";

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE read_pipe = nullptr;
    HANDLE write_pipe = nullptr;
    if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) {
        out_error = "CreatePipe failed while launching dxc.exe";
        return false;
    }
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = write_pipe;
    si.hStdError = write_pipe;
    si.hStdInput = nullptr;

    PROCESS_INFORMATION pi{};
    std::vector<wchar_t> cmd_buf(cmd.begin(), cmd.end());
    cmd_buf.push_back(L'\0');

    const BOOL ok = CreateProcessW(dxc_exe.c_str(),
                                   cmd_buf.data(),
                                   nullptr,
                                   nullptr,
                                   TRUE,
                                   CREATE_NO_WINDOW,
                                   nullptr,
                                   nullptr,
                                   &si,
                                   &pi);
    CloseHandle(write_pipe);

    if (!ok) {
        CloseHandle(read_pipe);
        out_error = "CreateProcessW failed for dxc.exe";
        return false;
    }

    std::string compiler_output;
    char chunk[512];
    DWORD bytes_read = 0;
    while (ReadFile(read_pipe, chunk, sizeof(chunk), &bytes_read, nullptr) && bytes_read > 0) {
        compiler_output.append(chunk, bytes_read);
    }
    CloseHandle(read_pipe);

    WaitForSingleObject(pi.hProcess, 15000);
    DWORD exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if (exit_code != 0) {
        out_error = "DXC failed for " + hlsl_path.filename().string() + ":\n" + compiler_output;
        return false;
    }
    return true;
}
#endif

} // namespace

ShaderPaths discover_shader_paths() {
    ShaderPaths paths{};

    // Prefer relative game/shaders from CWD, fall back to compile-time repo source dir
    if (std::filesystem::exists("game/shaders")) {
        paths.hlsl_dir = std::filesystem::path("game/shaders");
    }
#ifdef DORIAN_SOURCE_DIR
    else if (std::filesystem::exists(std::filesystem::path(DORIAN_SOURCE_DIR) / "game/shaders")) {
        paths.hlsl_dir = std::filesystem::path(DORIAN_SOURCE_DIR) / "game/shaders";
    }
#endif

    // Cache compiled DXIL next to executable when available, else in build/shaders
    if (const char* base = SDL_GetBasePath(); base != nullptr) {
        paths.dxil_cache_dir = std::filesystem::path(base) / "shaders";
    } else {
        paths.dxil_cache_dir = std::filesystem::path("shaders");
    }

#ifdef DORIAN_DXC_PATH
    if (std::filesystem::exists(DORIAN_DXC_PATH)) {
        paths.dxc_executable = std::filesystem::path(DORIAN_DXC_PATH);
    }
#endif
    if (paths.dxc_executable.empty()) {
        const std::filesystem::path sdk_dxc =
            "C:/Program Files (x86)/Windows Kits/10/bin/10.0.26100.0/x64/dxc.exe";
        if (std::filesystem::exists(sdk_dxc)) {
            paths.dxc_executable = sdk_dxc;
        }
    }

    return paths;
}

std::optional<std::vector<std::uint8_t>> load_or_compile_dxil(const ShaderPaths& paths,
                                                              std::string_view shader_stem,
                                                              ShaderStage stage,
                                                              bool force_recompile,
                                                              std::string& out_error) {
    const std::string ext = (stage == ShaderStage::Vertex) ? ".vert" : ".frag";
    const std::filesystem::path hlsl_path = paths.hlsl_dir / (std::string(shader_stem) + ext + ".hlsl");
    const std::filesystem::path dxil_path =
        paths.dxil_cache_dir / (std::string(shader_stem) + ext + ".dxil");

    bool need_compile = force_recompile || !std::filesystem::exists(dxil_path);
    if (!need_compile && std::filesystem::exists(hlsl_path)) {
        std::error_code ec1;
        std::error_code ec2;
        const auto hlsl_time = std::filesystem::last_write_time(hlsl_path, ec1);
        const auto dxil_time = std::filesystem::last_write_time(dxil_path, ec2);
        if (!ec1 && !ec2 && hlsl_time > dxil_time) {
            need_compile = true;
        }
    }

    if (need_compile) {
        if (!std::filesystem::exists(hlsl_path)) {
            out_error = "HLSL source not found: " + hlsl_path.string();
            return std::nullopt;
        }
#ifdef _WIN32
        if (!run_dxc_process(paths.dxc_executable, hlsl_path, dxil_path, stage, out_error)) {
            return std::nullopt;
        }
#else
        out_error = "Runtime DXC compilation is currently implemented on Windows only";
        return std::nullopt;
#endif
    }

    return read_binary_file(dxil_path, out_error);
}

} // namespace dorian::render
