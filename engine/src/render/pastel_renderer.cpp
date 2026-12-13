#include "dorian/render/pastel_renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

#ifdef _MSC_VER
#pragma warning(push, 0)
#endif
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include <stb_image.h>
#include <stb_image_write.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif

namespace dorian::render {

namespace {

constexpr std::size_t kMaxPngFileBytes = 32U * 1024U * 1024U;
constexpr int kMaxTextureDim = 8192;

struct SkyUniforms {
    float time_parallax[4];
    float mist_color[4];
    float shadow_tint[4];
    float midtone_tint[4];
    float highlight_tint[4];
};

struct SpriteVertUniforms {
    float viewport[4];
};

struct CrayonUniforms {
    float params[4];
    float fire_pos[4];
    float dhurwin_pos[4];
    float canvas[4];
};

struct GradeUniforms {
    float shadow_tint[4];
    float midtone_tint[4];
    float highlight_tint[4];
    float warm_center[4];
};

struct PaperUniforms {
    float paper[4];
    float survival[4];
};

struct BlitUniforms {
    float tint_fade[4];
};

static_assert(sizeof(SkyUniforms) == 80);
static_assert(sizeof(SpriteVertUniforms) == 16);
static_assert(sizeof(CrayonUniforms) == 64);
static_assert(sizeof(GradeUniforms) == 64);
static_assert(sizeof(PaperUniforms) == 32);
static_assert(sizeof(BlitUniforms) == 16);

GradeUniforms palette_uniforms_for(ActPalette pal, const FrameParams& params) noexcept {
    GradeUniforms g{};
    g.warm_center[0] = params.fire_screen_px.x / static_cast<float>(kInternalWidth);
    g.warm_center[1] = params.fire_screen_px.y / static_cast<float>(kInternalHeight);
    g.warm_center[2] = 0.42f;
    g.warm_center[3] = params.fire_intensity;

    switch (pal) {
        case ActPalette::PrologueMonet:
            // Silver-lined dark Monet midnight blues
            g.shadow_tint[0] = 0.72f; g.shadow_tint[1] = 0.78f; g.shadow_tint[2] = 0.96f; g.shadow_tint[3] = 0.45f;
            g.midtone_tint[0] = 0.80f; g.midtone_tint[1] = 0.86f; g.midtone_tint[2] = 0.98f; g.midtone_tint[3] = 0.88f;
            g.highlight_tint[0] = 0.90f; g.highlight_tint[1] = 0.94f; g.highlight_tint[2] = 1.00f; g.highlight_tint[3] = 0.10f;
            g.warm_center[3] *= 0.45f;
            break;
        case ActPalette::Act1WhiteExpanse:
            // Stark glacial isolation: cold indigo shadows, restrained desaturated snow
            g.shadow_tint[0] = 0.76f; g.shadow_tint[1] = 0.84f; g.shadow_tint[2] = 0.98f; g.shadow_tint[3] = 0.38f;
            g.midtone_tint[0] = 0.88f; g.midtone_tint[1] = 0.92f; g.midtone_tint[2] = 0.98f; g.midtone_tint[3] = 0.78f;
            g.highlight_tint[0] = 0.96f; g.highlight_tint[1] = 0.96f; g.highlight_tint[2] = 0.98f; g.highlight_tint[3] = 0.08f;
            g.warm_center[3] *= 0.35f;
            break;
        case ActPalette::Act5EpilogueDawn:
            // Dawn Rose, Aged Parchment, Quiet Gold
            g.shadow_tint[0] = 0.94f; g.shadow_tint[1] = 0.84f; g.shadow_tint[2] = 0.86f; g.shadow_tint[3] = 0.34f;
            g.midtone_tint[0] = 1.00f; g.midtone_tint[1] = 0.92f; g.midtone_tint[2] = 0.88f; g.midtone_tint[3] = 1.02f;
            g.highlight_tint[0] = 1.02f; g.highlight_tint[1] = 0.96f; g.highlight_tint[2] = 0.86f; g.highlight_tint[3] = 0.18f;
            break;
        case ActPalette::Act23DhurwinPastel:
        default:
            // Cool alpine shadow contrast + warm apricot/ochre hearth pastel bloom
            g.shadow_tint[0] = 0.86f; g.shadow_tint[1] = 0.88f; g.shadow_tint[2] = 0.98f; g.shadow_tint[3] = 0.24f;
            g.midtone_tint[0] = 0.96f; g.midtone_tint[1] = 0.95f; g.midtone_tint[2] = 0.94f; g.midtone_tint[3] = 1.05f;
            g.highlight_tint[0] = 1.00f; g.highlight_tint[1] = 0.97f; g.highlight_tint[2] = 0.92f; g.highlight_tint[3] = 0.22f;
            break;
    }
    return g;
}

GpuTexture create_render_target(SDL_GPUDevice* device,
                                std::uint32_t width,
                                std::uint32_t height,
                                SDL_GPUTextureFormat format,
                                std::string& out_error) {
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;

    SDL_GPUTexture* tex = SDL_CreateGPUTexture(device, &info);
    if (tex == nullptr) {
        out_error = std::string("SDL_CreateGPUTexture (target) failed: ") + SDL_GetError();
        return {};
    }
    return GpuTexture(device, tex);
}

GpuTexture load_png_texture(SDL_GPUDevice* device,
                            const std::filesystem::path& path,
                            std::string& out_error) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        out_error = "Failed to open PNG texture: " + path.string();
        return {};
    }
    const std::streamsize file_size = ifs.tellg();
    if (file_size <= 0 || static_cast<std::size_t>(file_size) > kMaxPngFileBytes) {
        out_error = "PNG file size out of safe bounds: " + path.string();
        return {};
    }
    ifs.seekg(0, std::ios::beg);
    std::vector<std::uint8_t> encoded(static_cast<std::size_t>(file_size));
    if (!ifs.read(reinterpret_cast<char*>(encoded.data()), file_size)) {
        out_error = "Failed reading PNG bytes: " + path.string();
        return {};
    }

    int w = 0;
    int h = 0;
    int comp = 0;
    unsigned char* pixels = stbi_load_from_memory(encoded.data(),
                                                  static_cast<int>(encoded.size()),
                                                  &w,
                                                  &h,
                                                  &comp,
                                                  4);
    if (pixels == nullptr) {
        out_error = "stb_image failed to decode " + path.string() + ": " +
                    (stbi_failure_reason() != nullptr ? stbi_failure_reason() : "unknown");
        return {};
    }

    if (w <= 0 || h <= 0 || w > kMaxTextureDim || h > kMaxTextureDim) {
        stbi_image_free(pixels);
        out_error = "PNG dimensions out of safe bounds: " + path.string();
        return {};
    }

    SDL_GPUTextureCreateInfo tex_info{};
    tex_info.type = SDL_GPU_TEXTURETYPE_2D;
    tex_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    tex_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    tex_info.width = static_cast<Uint32>(w);
    tex_info.height = static_cast<Uint32>(h);
    tex_info.layer_count_or_depth = 1;
    tex_info.num_levels = 1;
    tex_info.sample_count = SDL_GPU_SAMPLECOUNT_1;

    GpuTexture tex(device, SDL_CreateGPUTexture(device, &tex_info));
    if (!tex) {
        stbi_image_free(pixels);
        out_error = std::string("SDL_CreateGPUTexture failed: ") + SDL_GetError();
        return {};
    }

    const Uint32 byte_count = static_cast<Uint32>(w) * static_cast<Uint32>(h) * 4U;
    SDL_GPUTransferBufferCreateInfo tb_info{};
    tb_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tb_info.size = byte_count;
    GpuTransferBuffer tb(device, SDL_CreateGPUTransferBuffer(device, &tb_info));
    if (!tb) {
        stbi_image_free(pixels);
        out_error = std::string("SDL_CreateGPUTransferBuffer failed: ") + SDL_GetError();
        return {};
    }

    void* mapped = SDL_MapGPUTransferBuffer(device, tb.get(), false);
    if (mapped == nullptr) {
        stbi_image_free(pixels);
        out_error = std::string("SDL_MapGPUTransferBuffer failed: ") + SDL_GetError();
        return {};
    }
    std::memcpy(mapped, pixels, byte_count);
    SDL_UnmapGPUTransferBuffer(device, tb.get());
    stbi_image_free(pixels);

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    if (cmd == nullptr) {
        out_error = std::string("SDL_AcquireGPUCommandBuffer failed: ") + SDL_GetError();
        return {};
    }
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo src{};
    src.transfer_buffer = tb.get();
    src.offset = 0;
    SDL_GPUTextureRegion dst{};
    dst.texture = tex.get();
    dst.w = static_cast<Uint32>(w);
    dst.h = static_cast<Uint32>(h);
    dst.d = 1;
    SDL_UploadToGPUTexture(copy, &src, &dst, false);
    SDL_EndGPUCopyPass(copy);

    if (!SDL_SubmitGPUCommandBuffer(cmd)) {
        out_error = std::string("SDL_SubmitGPUCommandBuffer (texture upload) failed: ") +
                    SDL_GetError();
        return {};
    }
    return tex;
}

GpuSampler create_sampler(SDL_GPUDevice* device,
                          SDL_GPUFilter filter,
                          SDL_GPUSamplerAddressMode address_mode,
                          std::string& out_error) {
    SDL_GPUSamplerCreateInfo info{};
    info.min_filter = filter;
    info.mag_filter = filter;
    info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    info.address_mode_u = address_mode;
    info.address_mode_v = address_mode;
    info.address_mode_w = address_mode;

    SDL_GPUSampler* s = SDL_CreateGPUSampler(device, &info);
    if (s == nullptr) {
        out_error = std::string("SDL_CreateGPUSampler failed: ") + SDL_GetError();
        return {};
    }
    return GpuSampler(device, s);
}

GpuShader create_dxil_shader(SDL_GPUDevice* device,
                             const ShaderPaths& paths,
                             std::string_view stem,
                             ShaderStage stage,
                             Uint32 num_samplers,
                             Uint32 num_uniform_buffers,
                             bool force_recompile,
                             std::string& out_error) {
    auto bytecode = load_or_compile_dxil(paths, stem, stage, force_recompile, out_error);
    if (!bytecode.has_value()) {
        return {};
    }

    SDL_GPUShaderCreateInfo info{};
    info.code_size = bytecode->size();
    info.code = bytecode->data();
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_DXIL;
    info.stage =
        (stage == ShaderStage::Vertex) ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.num_samplers = num_samplers;
    info.num_uniform_buffers = num_uniform_buffers;

    SDL_GPUShader* shader = SDL_CreateGPUShader(device, &info);
    if (shader == nullptr) {
        out_error = "SDL_CreateGPUShader failed for " + std::string(stem) + ": " + SDL_GetError();
        return {};
    }
    return GpuShader(device, shader);
}

GpuGraphicsPipeline create_fullscreen_pipeline(SDL_GPUDevice* device,
                                               SDL_GPUShader* vs,
                                               SDL_GPUShader* fs,
                                               SDL_GPUTextureFormat target_format,
                                               std::string& out_error) {
    SDL_GPUColorTargetDescription color_desc{};
    color_desc.format = target_format;
    color_desc.blend_state.enable_blend = false;

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    info.target_info.color_target_descriptions = &color_desc;
    info.target_info.num_color_targets = 1;

    SDL_GPUGraphicsPipeline* pipe = SDL_CreateGPUGraphicsPipeline(device, &info);
    if (pipe == nullptr) {
        out_error = std::string("SDL_CreateGPUGraphicsPipeline (fullscreen) failed: ") +
                    SDL_GetError();
        return {};
    }
    return GpuGraphicsPipeline(device, pipe);
}

GpuGraphicsPipeline create_sprite_pipeline(SDL_GPUDevice* device,
                                           SDL_GPUShader* vs,
                                           SDL_GPUShader* fs,
                                           SDL_GPUTextureFormat target_format,
                                           std::string& out_error) {
    SDL_GPUVertexBufferDescription vb_desc{};
    vb_desc.slot = 0;
    vb_desc.pitch = sizeof(SpriteVertex);
    vb_desc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

    const std::array<SDL_GPUVertexAttribute, 4> attrs{{
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, static_cast<Uint32>(offsetof(SpriteVertex, x))},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, static_cast<Uint32>(offsetof(SpriteVertex, u))},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, static_cast<Uint32>(offsetof(SpriteVertex, r))},
        {3,
         0,
         SDL_GPU_VERTEXELEMENTFORMAT_FLOAT,
         static_cast<Uint32>(offsetof(SpriteVertex, effect_tag))},
    }};

    SDL_GPUColorTargetDescription color_desc{};
    color_desc.format = target_format;
    color_desc.blend_state.enable_blend = true;
    color_desc.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    color_desc.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    color_desc.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
    color_desc.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    color_desc.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    color_desc.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.vertex_input_state.vertex_buffer_descriptions = &vb_desc;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attrs.data();
    info.vertex_input_state.num_vertex_attributes = static_cast<Uint32>(attrs.size());
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    info.target_info.color_target_descriptions = &color_desc;
    info.target_info.num_color_targets = 1;

    SDL_GPUGraphicsPipeline* pipe = SDL_CreateGPUGraphicsPipeline(device, &info);
    if (pipe == nullptr) {
        out_error = std::string("SDL_CreateGPUGraphicsPipeline (sprite) failed: ") + SDL_GetError();
        return {};
    }
    return GpuGraphicsPipeline(device, pipe);
}

} // namespace

std::optional<PastelRenderer> PastelRenderer::create(const GpuContext& gpu,
                                                     const PastelAssetPaths& assets,
                                                     std::string& out_error) {
    if (gpu.device() == nullptr || gpu.window() == nullptr) {
        out_error = "PastelRenderer::create requires a valid GpuContext";
        return std::nullopt;
    }

    PastelRenderer r;
    r.device_ = gpu.device();
    r.window_ = gpu.window();
    r.swapchain_format_ = SDL_GetGPUSwapchainTextureFormat(r.device_, r.window_);
    r.shader_paths_ = discover_shader_paths();

    constexpr auto kInternalFmt = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    constexpr std::uint32_t kSkyTargetW = static_cast<std::uint32_t>(kInternalWidth * 2);
    constexpr std::uint32_t kSkyTargetH = static_cast<std::uint32_t>(kInternalHeight * 2);
    r.sky_target_ = create_render_target(r.device_, kSkyTargetW, kSkyTargetH, kInternalFmt, out_error);
    if (!r.sky_target_) return std::nullopt;

    int win_w = kInternalWidth * 2;
    int win_h = kInternalHeight * 2;
    (void)SDL_GetWindowSizeInPixels(r.window_, &win_w, &win_h);
    const ViewportRect initial_vp = compute_integer_viewport(win_w, win_h);
    if (!r.ensure_target_scale(initial_vp.scale, out_error)) {
        return std::nullopt;
    }

    r.atlas_tex_ = load_png_texture(r.device_, assets.sprite_atlas_png, out_error);
    if (!r.atlas_tex_) return std::nullopt;
    r.sky_tex_ = load_png_texture(r.device_, assets.watercolor_sky_png, out_error);
    if (!r.sky_tex_) return std::nullopt;
    r.paper_albedo_tex_ = load_png_texture(r.device_, assets.paper_albedo_png, out_error);
    if (!r.paper_albedo_tex_) return std::nullopt;
    r.paper_tooth_tex_ = load_png_texture(r.device_, assets.paper_tooth_png, out_error);
    if (!r.paper_tooth_tex_) return std::nullopt;
    if (!assets.journal_spread_png.empty() && std::filesystem::exists(assets.journal_spread_png)) {
        r.journal_spread_tex_ = load_png_texture(r.device_, assets.journal_spread_png, out_error);
        if (!r.journal_spread_tex_) return std::nullopt;
    }

    r.point_clamp_ = create_sampler(
        r.device_, SDL_GPU_FILTER_NEAREST, SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, out_error);
    if (!r.point_clamp_) return std::nullopt;
    r.linear_clamp_ = create_sampler(
        r.device_, SDL_GPU_FILTER_LINEAR, SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, out_error);
    if (!r.linear_clamp_) return std::nullopt;
    r.linear_wrap_ = create_sampler(
        r.device_, SDL_GPU_FILTER_LINEAR, SDL_GPU_SAMPLERADDRESSMODE_REPEAT, out_error);
    if (!r.linear_wrap_) return std::nullopt;

    // Pre-allocate GPU buffers once (zero heap allocations inside render loop!)
    r.max_vertex_bytes_ = kMaxBatchSprites * 4U * static_cast<std::uint32_t>(sizeof(SpriteVertex));
    r.max_index_bytes_ = kMaxBatchSprites * 6U * static_cast<std::uint32_t>(sizeof(std::uint32_t));

    SDL_GPUBufferCreateInfo vb_info{};
    vb_info.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    vb_info.size = r.max_vertex_bytes_;
    r.vertex_buffer_ = GpuBuffer(r.device_, SDL_CreateGPUBuffer(r.device_, &vb_info));
    if (!r.vertex_buffer_) {
        out_error = std::string("SDL_CreateGPUBuffer (vertex) failed: ") + SDL_GetError();
        return std::nullopt;
    }

    SDL_GPUBufferCreateInfo ib_info{};
    ib_info.usage = SDL_GPU_BUFFERUSAGE_INDEX;
    ib_info.size = r.max_index_bytes_;
    r.index_buffer_ = GpuBuffer(r.device_, SDL_CreateGPUBuffer(r.device_, &ib_info));
    if (!r.index_buffer_) {
        out_error = std::string("SDL_CreateGPUBuffer (index) failed: ") + SDL_GetError();
        return std::nullopt;
    }

    SDL_GPUTransferBufferCreateInfo tb_info{};
    tb_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tb_info.size = r.max_vertex_bytes_ + r.max_index_bytes_;
    r.upload_transfer_ =
        GpuTransferBuffer(r.device_, SDL_CreateGPUTransferBuffer(r.device_, &tb_info));
    if (!r.upload_transfer_) {
        out_error = std::string("SDL_CreateGPUTransferBuffer (batch) failed: ") + SDL_GetError();
        return std::nullopt;
    }

    if (!r.build_pipelines(false, r.pipelines_, out_error)) {
        return std::nullopt;
    }

    return r;
}

bool PastelRenderer::build_pipelines(bool force_recompile,
                                     PipelineSet& out_set,
                                     std::string& out_error) {
    constexpr auto kInternalFmt = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

    auto fs_vs = create_dxil_shader(
        device_, shader_paths_, "fullscreen", ShaderStage::Vertex, 0, 0, force_recompile, out_error);
    if (!fs_vs) return false;
    auto sprite_vs = create_dxil_shader(device_,
                                        shader_paths_,
                                        "sprite_batch",
                                        ShaderStage::Vertex,
                                        0,
                                        1,
                                        force_recompile,
                                        out_error);
    if (!sprite_vs) return false;

    auto sky_fs = create_dxil_shader(device_,
                                     shader_paths_,
                                     "watercolor_sky",
                                     ShaderStage::Fragment,
                                     2,
                                     1,
                                     force_recompile,
                                     out_error);
    if (!sky_fs) return false;
    auto sprite_fs = create_dxil_shader(device_,
                                        shader_paths_,
                                        "sprite_batch",
                                        ShaderStage::Fragment,
                                        1,
                                        0,
                                        force_recompile,
                                        out_error);
    if (!sprite_fs) return false;
    auto crayon_fs = create_dxil_shader(device_,
                                        shader_paths_,
                                        "crayon_pastel",
                                        ShaderStage::Fragment,
                                        3,
                                        1,
                                        force_recompile,
                                        out_error);
    if (!crayon_fs) return false;
    auto grade_fs = create_dxil_shader(device_,
                                       shader_paths_,
                                       "palette_grade",
                                       ShaderStage::Fragment,
                                       1,
                                       1,
                                       force_recompile,
                                       out_error);
    if (!grade_fs) return false;
    auto blit_fs = create_dxil_shader(device_,
                                      shader_paths_,
                                      "texture_blit",
                                      ShaderStage::Fragment,
                                      1,
                                      1,
                                      force_recompile,
                                      out_error);
    if (!blit_fs) return false;
    auto paper_fs = create_dxil_shader(device_,
                                       shader_paths_,
                                       "paper_composite",
                                       ShaderStage::Fragment,
                                       4,
                                       1,
                                       force_recompile,
                                       out_error);
    if (!paper_fs) return false;

    PipelineSet next{};
    next.sky = create_fullscreen_pipeline(device_, fs_vs.get(), sky_fs.get(), kInternalFmt, out_error);
    if (!next.sky) return false;
    next.world_sprites =
        create_sprite_pipeline(device_, sprite_vs.get(), sprite_fs.get(), kInternalFmt, out_error);
    if (!next.world_sprites) return false;
    next.crayon_sprites =
        create_sprite_pipeline(device_, sprite_vs.get(), sprite_fs.get(), kInternalFmt, out_error);
    if (!next.crayon_sprites) return false;
    next.crayon_composite =
        create_fullscreen_pipeline(device_, fs_vs.get(), crayon_fs.get(), kInternalFmt, out_error);
    if (!next.crayon_composite) return false;
    next.palette_grade =
        create_fullscreen_pipeline(device_, fs_vs.get(), grade_fs.get(), kInternalFmt, out_error);
    if (!next.palette_grade) return false;
    next.texture_blit =
        create_fullscreen_pipeline(device_, fs_vs.get(), blit_fs.get(), kInternalFmt, out_error);
    if (!next.texture_blit) return false;
    next.paper_present = create_fullscreen_pipeline(
        device_, fs_vs.get(), paper_fs.get(), swapchain_format_, out_error);
    if (!next.paper_present) return false;
    next.paper_capture =
        create_fullscreen_pipeline(device_, fs_vs.get(), paper_fs.get(), kInternalFmt, out_error);
    if (!next.paper_capture) return false;
    next.ui_present = create_sprite_pipeline(
        device_, sprite_vs.get(), sprite_fs.get(), swapchain_format_, out_error);
    if (!next.ui_present) return false;
    next.ui_capture =
        create_sprite_pipeline(device_, sprite_vs.get(), sprite_fs.get(), kInternalFmt, out_error);
    if (!next.ui_capture) return false;

    out_set = std::move(next);
    return true;
}

bool PastelRenderer::ensure_target_scale(int desired_scale, std::string& out_error) {
    const int clamped = std::clamp(desired_scale, 1, kMaxRenderScale);
    if (clamped == target_scale_ && world_target_ && crayon_target_ && crayon_comp_target_ &&
        graded_target_) {
        return true;
    }
    constexpr auto kInternalFmt = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    const auto w = static_cast<std::uint32_t>(kInternalWidth * clamped);
    const auto h = static_cast<std::uint32_t>(kInternalHeight * clamped);

    auto next_world = create_render_target(device_, w, h, kInternalFmt, out_error);
    if (!next_world) return false;
    auto next_crayon = create_render_target(device_, w, h, kInternalFmt, out_error);
    if (!next_crayon) return false;
    auto next_comp = create_render_target(device_, w, h, kInternalFmt, out_error);
    if (!next_comp) return false;
    auto next_graded = create_render_target(device_, w, h, kInternalFmt, out_error);
    if (!next_graded) return false;

    if (target_scale_ > 0) {
        SDL_WaitForGPUIdle(device_);
    }
    world_target_ = std::move(next_world);
    crayon_target_ = std::move(next_crayon);
    crayon_comp_target_ = std::move(next_comp);
    graded_target_ = std::move(next_graded);
    target_scale_ = clamped;
    return true;
}

int PastelRenderer::sync_target_scale() noexcept {
    if (device_ == nullptr || window_ == nullptr) {
        return std::max(1, target_scale_);
    }
    int win_w = 0;
    int win_h = 0;
    if (SDL_GetWindowSizeInPixels(window_, &win_w, &win_h) && win_w > 0 && win_h > 0) {
        const ViewportRect vp = compute_integer_viewport(win_w, win_h);
        const int desired = std::clamp(vp.scale, 1, kMaxRenderScale);
        if (desired != target_scale_) {
            std::string ignored_err;
            (void)ensure_target_scale(desired, ignored_err);
        }
    }
    return std::max(1, target_scale_);
}

bool PastelRenderer::reload_shaders(std::string& out_error) {
    PipelineSet rebuilt{};
    if (!build_pipelines(true, rebuilt, out_error)) {
        return false; // Keep previous working pipelines untouched on HLSL error
    }
    SDL_WaitForGPUIdle(device_);
    pipelines_ = std::move(rebuilt);
    return true;
}

bool PastelRenderer::set_scene_textures(const std::filesystem::path& sprite_atlas_png,
                                        const std::filesystem::path& watercolor_sky_png,
                                        std::string& out_error) {
    auto next_atlas = load_png_texture(device_, sprite_atlas_png, out_error);
    if (!next_atlas) {
        return false;
    }
    auto next_sky = load_png_texture(device_, watercolor_sky_png, out_error);
    if (!next_sky) {
        return false;
    }
    SDL_WaitForGPUIdle(device_);
    atlas_tex_ = std::move(next_atlas);
    sky_tex_ = std::move(next_sky);
    return true;
}

void PastelRenderer::encode_scene_passes(SDL_GPUCommandBuffer* cmd,
                                         const SpriteBatchQueue& batch,
                                         const FrameParams& params) noexcept {
    // 0. Upload batched vertices and indices (zero per-frame heap allocation)
    const auto& verts = batch.vertices();
    const auto& idxs = batch.indices();
    const std::size_t max_quads = kMaxBatchSprites;
    const std::size_t safe_verts = std::min(verts.size(), max_quads * 4U);
    const std::size_t safe_indices = std::min(idxs.size(), (safe_verts / 4U) * 6U);
    const std::uint32_t vb_bytes =
        static_cast<std::uint32_t>(safe_verts * sizeof(SpriteVertex));
    const std::uint32_t ib_bytes =
        static_cast<std::uint32_t>(safe_indices * sizeof(std::uint32_t));
    const auto uploaded_index_count = static_cast<std::uint32_t>(safe_indices);

    auto draw_clamped_span = [&](SDL_GPURenderPass* pass, BatchSpan span) noexcept {
        if (vb_bytes == 0U || span.first_index >= uploaded_index_count) {
            return;
        }
        const std::uint32_t avail = uploaded_index_count - span.first_index;
        const std::uint32_t count = std::min(span.index_count, avail);
        if (count > 0U) {
            SDL_DrawGPUIndexedPrimitives(pass, count, 1, span.first_index, 0, 0);
        }
    };

    if (vb_bytes > 0U && ib_bytes > 0U) {
        auto* mapped = static_cast<std::uint8_t*>(
            SDL_MapGPUTransferBuffer(device_, upload_transfer_.get(), true));
        if (mapped != nullptr) {
            std::memcpy(mapped, verts.data(), vb_bytes);
            std::memcpy(mapped + max_vertex_bytes_, idxs.data(), ib_bytes);
            SDL_UnmapGPUTransferBuffer(device_, upload_transfer_.get());

            SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
            SDL_GPUTransferBufferLocation v_src{upload_transfer_.get(), 0};
            SDL_GPUBufferRegion v_dst{vertex_buffer_.get(), 0, vb_bytes};
            SDL_UploadToGPUBuffer(copy, &v_src, &v_dst, true);

            SDL_GPUTransferBufferLocation i_src{upload_transfer_.get(), max_vertex_bytes_};
            SDL_GPUBufferRegion i_dst{index_buffer_.get(), 0, ib_bytes};
            SDL_UploadToGPUBuffer(copy, &i_src, &i_dst, true);
            SDL_EndGPUCopyPass(copy);
        }
    }

    const SDL_GPUViewport sky_vp{0.0f,
                                 0.0f,
                                 static_cast<float>(kInternalWidth * 2),
                                 static_cast<float>(kInternalHeight * 2),
                                 0.0f,
                                 1.0f};
    const int scale = std::max(1, target_scale_);
    const SDL_GPUViewport world_vp{0.0f,
                                   0.0f,
                                   static_cast<float>(kInternalWidth * scale),
                                   static_cast<float>(kInternalHeight * scale),
                                   0.0f,
                                   1.0f};
    const GradeUniforms grade_cfg = palette_uniforms_for(params.palette, params);

    // Skip world/crayon/weather passes when viewing Henry's full-screen Sketchbook Journal
    if (!(params.journal_open && journal_spread_tex_)) {
    // --- Pass 0: Smooth 960x540 Monet Watercolor Sky -> sky_target_ (continuous camera parallax!) ---
    {
        SDL_GPUColorTargetInfo target{};
        target.texture = sky_target_.get();
        target.load_op = SDL_GPU_LOADOP_DONT_CARE;
        target.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(pass, pipelines_.sky.get());
        SDL_SetGPUViewport(pass, &sky_vp);

        const std::array<SDL_GPUTextureSamplerBinding, 2> bindings{{
            {sky_tex_.get(), linear_clamp_.get()},
            {paper_tooth_tex_.get(), linear_wrap_.get()},
        }};
        SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(), static_cast<Uint32>(bindings.size()));

        const SkyUniforms u_sky{
            {params.time_sec, params.camera_pos.x, params.camera_pos.y, 0.008f},
            {210.0f / 255.0f, 218.0f / 255.0f, 224.0f / 255.0f, 0.24f},
            {grade_cfg.shadow_tint[0],
             grade_cfg.shadow_tint[1],
             grade_cfg.shadow_tint[2],
             grade_cfg.shadow_tint[3]},
            {grade_cfg.midtone_tint[0],
             grade_cfg.midtone_tint[1],
             grade_cfg.midtone_tint[2],
             grade_cfg.midtone_tint[3]},
            {grade_cfg.highlight_tint[0],
             grade_cfg.highlight_tint[1],
             grade_cfg.highlight_tint[2],
             grade_cfg.highlight_tint[3]},
        };
        SDL_PushGPUFragmentUniformData(cmd, 0, &u_sky, sizeof(u_sky));
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
    }

    // --- Pass 1a: Crisp Oblique Pixel-Art World -> world_target_ (480*S x 270*S transparent alpha) ---
    {
        SDL_GPUColorTargetInfo target{};
        target.texture = world_target_.get();
        target.clear_color = SDL_FColor{0.0f, 0.0f, 0.0f, 0.0f};
        target.load_op = SDL_GPU_LOADOP_CLEAR;
        target.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
        const auto world_span = batch.world_span();
        if (world_span.index_count > 0U && vb_bytes > 0U) {
            SDL_BindGPUGraphicsPipeline(pass, pipelines_.world_sprites.get());
            SDL_SetGPUViewport(pass, &world_vp);
            const SpriteVertUniforms u_vp{{static_cast<float>(kInternalWidth),
                                           static_cast<float>(kInternalHeight),
                                           0.0f,
                                           0.0f}};
            SDL_PushGPUVertexUniformData(cmd, 0, &u_vp, sizeof(u_vp));

            const SDL_GPUBufferBinding vb{vertex_buffer_.get(), 0};
            const SDL_GPUBufferBinding ib{index_buffer_.get(), 0};
            SDL_BindGPUVertexBuffers(pass, 0, &vb, 1);
            SDL_BindGPUIndexBuffer(pass, &ib, SDL_GPU_INDEXELEMENTSIZE_32BIT);

            const SDL_GPUTextureSamplerBinding atlas_bind{atlas_tex_.get(), point_clamp_.get()};
            SDL_BindGPUFragmentSamplers(pass, 0, &atlas_bind, 1);

            draw_clamped_span(pass, world_span);
        }
        SDL_EndGPURenderPass(pass);
    }

    // --- Pass 1b: Crayon / Pastel Mask Layer -> crayon_target_ ---
    {
        SDL_GPUColorTargetInfo target{};
        target.texture = crayon_target_.get();
        target.clear_color = SDL_FColor{0.0f, 0.0f, 0.0f, 0.0f};
        target.load_op = SDL_GPU_LOADOP_CLEAR;
        target.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
        const auto crayon_span = batch.crayon_span();
        if (crayon_span.index_count > 0U && vb_bytes > 0U) {
            SDL_BindGPUGraphicsPipeline(pass, pipelines_.crayon_sprites.get());
            SDL_SetGPUViewport(pass, &world_vp);

            const SpriteVertUniforms u_vp{{static_cast<float>(kInternalWidth),
                                           static_cast<float>(kInternalHeight),
                                           0.0f,
                                           0.0f}};
            SDL_PushGPUVertexUniformData(cmd, 0, &u_vp, sizeof(u_vp));

            const SDL_GPUBufferBinding vb{vertex_buffer_.get(), 0};
            const SDL_GPUBufferBinding ib{index_buffer_.get(), 0};
            SDL_BindGPUVertexBuffers(pass, 0, &vb, 1);
            SDL_BindGPUIndexBuffer(pass, &ib, SDL_GPU_INDEXELEMENTSIZE_32BIT);

            const SDL_GPUTextureSamplerBinding atlas_bind{atlas_tex_.get(), point_clamp_.get()};
            SDL_BindGPUFragmentSamplers(pass, 0, &atlas_bind, 1);

            draw_clamped_span(pass, crayon_span);
        }
        SDL_EndGPURenderPass(pass);
    }

    // --- Pass 2: Boiling Crayon/Pastel + Wax-Tooth + Bayer 4x4 Dither + Falling Snow ---
    {
        SDL_GPUColorTargetInfo target{};
        target.texture = crayon_comp_target_.get();
        target.load_op = SDL_GPU_LOADOP_DONT_CARE;
        target.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(pass, pipelines_.crayon_composite.get());
        SDL_SetGPUViewport(pass, &world_vp);

        const std::array<SDL_GPUTextureSamplerBinding, 3> bindings{{
            {world_target_.get(), point_clamp_.get()},
            {crayon_target_.get(), point_clamp_.get()},
            {paper_tooth_tex_.get(), linear_wrap_.get()},
        }};
        SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(), static_cast<Uint32>(bindings.size()));

        const CrayonUniforms u_crayon{
            {params.time_sec, 7.0f, params.crayon_jitter_scale, 0.65f},
            {params.fire_screen_px.x,
             params.fire_screen_px.y,
             params.fire_radius_px,
             params.fire_intensity},
            {params.dhurwin_screen_px.x,
             params.dhurwin_screen_px.y,
             params.dhurwin_radius_px,
             params.call_dhurwin_pulse},
            {static_cast<float>(kInternalWidth),
             static_cast<float>(kInternalHeight),
             params.camera_pos.x,
             params.camera_pos.y},
        };
        SDL_PushGPUFragmentUniformData(cmd, 0, &u_crayon, sizeof(u_crayon));
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);

        // Draw crisp pixel falling snow & floating embers over the scene
        const auto weather_span = batch.weather_span();
        if (weather_span.index_count > 0U && vb_bytes > 0U) {
            SDL_BindGPUGraphicsPipeline(pass, pipelines_.world_sprites.get());
            const SpriteVertUniforms u_vp{{static_cast<float>(kInternalWidth),
                                           static_cast<float>(kInternalHeight),
                                           0.0f,
                                           0.0f}};
            SDL_PushGPUVertexUniformData(cmd, 0, &u_vp, sizeof(u_vp));

            const SDL_GPUBufferBinding vb{vertex_buffer_.get(), 0};
            const SDL_GPUBufferBinding ib{index_buffer_.get(), 0};
            SDL_BindGPUVertexBuffers(pass, 0, &vb, 1);
            SDL_BindGPUIndexBuffer(pass, &ib, SDL_GPU_INDEXELEMENTSIZE_32BIT);

            const SDL_GPUTextureSamplerBinding atlas_bind{atlas_tex_.get(), point_clamp_.get()};
            SDL_BindGPUFragmentSamplers(pass, 0, &atlas_bind, 1);

            draw_clamped_span(pass, weather_span);
        }

        SDL_EndGPURenderPass(pass);
    }
    } // end if (!(params.journal_open && journal_spread_tex_))

    // --- Pass 3: Emotional Palette LUT & Warmth Grading -> graded_target_ ---
    {
        SDL_GPUColorTargetInfo target{};
        target.texture = graded_target_.get();
        target.load_op = SDL_GPU_LOADOP_DONT_CARE;
        target.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
        SDL_SetGPUViewport(pass, &world_vp);

        if (params.journal_open && journal_spread_tex_) {
            SDL_BindGPUGraphicsPipeline(pass, pipelines_.texture_blit.get());
            const SDL_GPUTextureSamplerBinding j_bind{journal_spread_tex_.get(), linear_clamp_.get()};
            SDL_BindGPUFragmentSamplers(pass, 0, &j_bind, 1);
            const BlitUniforms u_blit{{1.0f, 1.0f, 1.0f, 0.0f}};
            SDL_PushGPUFragmentUniformData(cmd, 0, &u_blit, sizeof(u_blit));
            SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        } else {
            SDL_BindGPUGraphicsPipeline(pass, pipelines_.palette_grade.get());
            const SDL_GPUTextureSamplerBinding scene_bind{crayon_comp_target_.get(), point_clamp_.get()};
            SDL_BindGPUFragmentSamplers(pass, 0, &scene_bind, 1);
            SDL_PushGPUFragmentUniformData(cmd, 0, &grade_cfg, sizeof(grade_cfg));
            SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        }
        SDL_EndGPURenderPass(pass);
    }
}

void PastelRenderer::encode_paper_pass(SDL_GPUCommandBuffer* cmd,
                                       SDL_GPUTexture* target_tex,
                                       SDL_GPUGraphicsPipeline* pipeline,
                                       SDL_GPUGraphicsPipeline* ui_pipeline,
                                       const SpriteBatchQueue& batch,
                                       const ViewportRect& viewport,
                                       bool clear_letterbox,
                                       const FrameParams& params) noexcept {
    SDL_GPUColorTargetInfo target{};
    target.texture = target_tex;
    // Prussian Midnight (#181C32) letterbox bars — never #000000
    target.clear_color = SDL_FColor{24.0f / 255.0f, 28.0f / 255.0f, 50.0f / 255.0f, 1.0f};
    target.load_op = clear_letterbox ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_DONT_CARE;
    target.store_op = SDL_GPU_STOREOP_STORE;

    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(pass, pipeline);

    const SDL_GPUViewport vp{static_cast<float>(viewport.x),
                             static_cast<float>(viewport.y),
                             static_cast<float>(viewport.width),
                             static_cast<float>(viewport.height),
                             0.0f,
                             1.0f};
    SDL_SetGPUViewport(pass, &vp);

    const std::array<SDL_GPUTextureSamplerBinding, 4> bindings{{
        {graded_target_.get(), point_clamp_.get()},
        {paper_albedo_tex_.get(), linear_wrap_.get()},
        {paper_tooth_tex_.get(), linear_wrap_.get()},
        {sky_target_.get(), linear_clamp_.get()},
    }};
    SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(), static_cast<Uint32>(bindings.size()));

    const PaperUniforms u_paper{
        {params.paper_opacity, params.camera_pos.x, params.camera_pos.y, params.time_sec},
        {params.warmth, params.dread, params.collapse_fade, params.journal_open ? 1.0f : 0.0f},
    };
    SDL_PushGPUFragmentUniformData(cmd, 0, &u_paper, sizeof(u_paper));
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);

    // Draw crisp unshifted 480x270 diegetic Pixel UI directly onto the integer viewport
    const auto ui_span = batch.ui_span();
    const std::size_t safe_verts = std::min(batch.vertices().size(), std::size_t{kMaxBatchSprites} * 4U);
    const auto uploaded_index_count =
        static_cast<std::uint32_t>(std::min(batch.indices().size(), (safe_verts / 4U) * 6U));
    if (ui_pipeline != nullptr && ui_span.index_count > 0U &&
        ui_span.first_index < uploaded_index_count) {
        const std::uint32_t avail = uploaded_index_count - ui_span.first_index;
        const std::uint32_t count = std::min(ui_span.index_count, avail);
        if (count > 0U) {
            SDL_BindGPUGraphicsPipeline(pass, ui_pipeline);
            const SpriteVertUniforms u_vp{{static_cast<float>(kInternalWidth),
                                           static_cast<float>(kInternalHeight),
                                           0.0f,
                                           0.0f}};
            SDL_PushGPUVertexUniformData(cmd, 0, &u_vp, sizeof(u_vp));

            const SDL_GPUBufferBinding vb{vertex_buffer_.get(), 0};
            const SDL_GPUBufferBinding ib{index_buffer_.get(), 0};
            SDL_BindGPUVertexBuffers(pass, 0, &vb, 1);
            SDL_BindGPUIndexBuffer(pass, &ib, SDL_GPU_INDEXELEMENTSIZE_32BIT);

            const SDL_GPUTextureSamplerBinding atlas_bind{atlas_tex_.get(), point_clamp_.get()};
            SDL_BindGPUFragmentSamplers(pass, 0, &atlas_bind, 1);

            SDL_DrawGPUIndexedPrimitives(pass, count, 1, ui_span.first_index, 0, 0);
        }
    }

    SDL_EndGPURenderPass(pass);
}

bool PastelRenderer::render_to_swapchain(const SpriteBatchQueue& batch,
                                         const FrameParams& params,
                                         const DebugOverlayFn& debug_overlay) noexcept {
    if (device_ == nullptr || window_ == nullptr) {
        return false;
    }

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device_);
    if (cmd == nullptr) {
        return false;
    }

    SDL_GPUTexture* swapchain_tex = nullptr;
    Uint32 swap_w = 0;
    Uint32 swap_h = 0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window_, &swapchain_tex, &swap_w, &swap_h)) {
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

    if (swapchain_tex != nullptr && swap_w > 0U && swap_h > 0U) {
        encode_scene_passes(cmd, batch, params);
        const ViewportRect vp =
            compute_integer_viewport(static_cast<int>(swap_w), static_cast<int>(swap_h));
        encode_paper_pass(cmd,
                          swapchain_tex,
                          pipelines_.paper_present.get(),
                          pipelines_.ui_present.get(),
                          batch,
                          vp,
                          true,
                          params);
        if (debug_overlay) {
            debug_overlay(cmd, swapchain_tex, swap_w, swap_h);
        }
    }

    return SDL_SubmitGPUCommandBuffer(cmd);
}

bool PastelRenderer::capture_to_png(const SpriteBatchQueue& batch,
                                    const FrameParams& params,
                                    std::string_view out_path,
                                    int scale,
                                    std::string& out_error) {
    const int clamped_scale = std::clamp(scale, 1, 8);
    if (!ensure_target_scale(std::clamp(clamped_scale, 1, kMaxRenderScale), out_error)) {
        return false;
    }
    const std::uint32_t cap_w = static_cast<std::uint32_t>(kInternalWidth * clamped_scale);
    const std::uint32_t cap_h = static_cast<std::uint32_t>(kInternalHeight * clamped_scale);

    GpuTexture cap_tex = create_render_target(
        device_, cap_w, cap_h, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, out_error);
    if (!cap_tex) {
        return false;
    }

    const Uint32 total_bytes = cap_w * cap_h * 4U;
    SDL_GPUTransferBufferCreateInfo dl_info{};
    dl_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    dl_info.size = total_bytes;
    GpuTransferBuffer dl_buf(device_, SDL_CreateGPUTransferBuffer(device_, &dl_info));
    if (!dl_buf) {
        out_error = std::string("SDL_CreateGPUTransferBuffer (download) failed: ") + SDL_GetError();
        return false;
    }

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device_);
    if (cmd == nullptr) {
        out_error = std::string("SDL_AcquireGPUCommandBuffer (capture) failed: ") + SDL_GetError();
        return false;
    }

    encode_scene_passes(cmd, batch, params);
    const ViewportRect vp{0, 0, static_cast<int>(cap_w), static_cast<int>(cap_h), clamped_scale};
    encode_paper_pass(cmd,
                      cap_tex.get(),
                      pipelines_.paper_capture.get(),
                      pipelines_.ui_capture.get(),
                      batch,
                      vp,
                      false,
                      params);

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureRegion src_region{};
    src_region.texture = cap_tex.get();
    src_region.w = cap_w;
    src_region.h = cap_h;
    src_region.d = 1;
    SDL_GPUTextureTransferInfo dst_info{};
    dst_info.transfer_buffer = dl_buf.get();
    dst_info.offset = 0;
    SDL_DownloadFromGPUTexture(copy, &src_region, &dst_info);
    SDL_EndGPUCopyPass(copy);

    GpuFence fence(device_, SDL_SubmitGPUCommandBufferAndAcquireFence(cmd));
    if (!fence) {
        out_error =
            std::string("SDL_SubmitGPUCommandBufferAndAcquireFence failed: ") + SDL_GetError();
        return false;
    }

    SDL_GPUFence* raw_fence = fence.get();
    if (!SDL_WaitForGPUFences(device_, true, &raw_fence, 1)) {
        out_error = std::string("SDL_WaitForGPUFences failed: ") + SDL_GetError();
        return false;
    }

    void* mapped = SDL_MapGPUTransferBuffer(device_, dl_buf.get(), false);
    if (mapped == nullptr) {
        out_error = std::string("SDL_MapGPUTransferBuffer (download) failed: ") + SDL_GetError();
        return false;
    }

    const std::filesystem::path target_path(out_path);
    if (target_path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(target_path.parent_path(), ec);
    }

    const int write_ok = stbi_write_png(target_path.string().c_str(),
                                        static_cast<int>(cap_w),
                                        static_cast<int>(cap_h),
                                        4,
                                        mapped,
                                        static_cast<int>(cap_w * 4U));
    SDL_UnmapGPUTransferBuffer(device_, dl_buf.get());

    if (write_ok == 0) {
        out_error = "stbi_write_png failed writing to: " + target_path.string();
        return false;
    }
    return true;
}

} // namespace dorian::render
