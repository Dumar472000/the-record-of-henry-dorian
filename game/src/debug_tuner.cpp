#include "debug_tuner.hpp"

#ifdef DORIAN_ENABLE_IMGUI
#ifdef _MSC_VER
#pragma warning(push, 0)
#endif
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#endif

namespace dorian::game {

DebugTuner::~DebugTuner() {
    shutdown();
}

bool DebugTuner::init(const render::GpuContext& gpu, SDL_GPUTextureFormat swapchain_format) {
#ifdef DORIAN_ENABLE_IMGUI
    if (initialized_ || gpu.device() == nullptr || gpu.window() == nullptr) {
        return initialized_;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    if (!ImGui_ImplSDL3_InitForSDLGPU(gpu.window())) {
        ImGui::DestroyContext();
        return false;
    }

    ImGui_ImplSDLGPU3_InitInfo init_info{};
    init_info.Device = gpu.device();
    init_info.ColorTargetFormat = swapchain_format;
    init_info.MSAASamples = SDL_GPU_SAMPLECOUNT_1;
    if (!ImGui_ImplSDLGPU3_Init(&init_info)) {
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        return false;
    }

    device_ = gpu.device();
    initialized_ = true;
    return true;
#else
    (void)gpu;
    (void)swapchain_format;
    return false;
#endif
}

void DebugTuner::shutdown() noexcept {
#ifdef DORIAN_ENABLE_IMGUI
    if (initialized_) {
        if (device_ != nullptr) {
            SDL_WaitForGPUIdle(device_);
        }
        ImGui_ImplSDLGPU3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        device_ = nullptr;
        initialized_ = false;
    }
#endif
}

void DebugTuner::process_event(const SDL_Event& ev) noexcept {
#ifdef DORIAN_ENABLE_IMGUI
    if (initialized_) {
        ImGui_ImplSDL3_ProcessEvent(&ev);
    }
#else
    (void)ev;
#endif
}

bool DebugTuner::wants_keyboard() const noexcept {
#ifdef DORIAN_ENABLE_IMGUI
    return initialized_ && visible_ && ImGui::GetIO().WantCaptureKeyboard;
#else
    return false;
#endif
}

void DebugTuner::render_overlay(
    SDL_GPUCommandBuffer* cmd,
    SDL_GPUTexture* swapchain_tex,
    gameplay::SceneManager& scene_mgr,
    render::FrameParams& frame_params,
    float& master_volume,
    bool& out_reload_shaders_requested,
    bool& out_reset_requested,
    std::optional<gameplay::SceneId>& out_jump_scene_requested) noexcept {
#ifdef DORIAN_ENABLE_IMGUI
    if (!initialized_ || !visible_ || cmd == nullptr || swapchain_tex == nullptr) {
        return;
    }

    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(325.0f, 470.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Dorian Live Tuner (F1)", &visible_)) {
        if (ImGui::CollapsingHeader("Scene Director (Phase 4A)", ImGuiTreeNodeFlags_DefaultOpen)) {
            const auto cur = scene_mgr.active_scene();
            ImGui::Text("Active: %s | Journal entries: %zu",
                        std::string(gameplay::scene_id_name(cur)).c_str(),
                        scene_mgr.narrative().journal().size());
            if (ImGui::Button("Prologue")) {
                out_jump_scene_requested = gameplay::SceneId::PrologueMonetNight;
            }
            ImGui::SameLine();
            if (ImGui::Button("Act I: Hollow")) {
                out_jump_scene_requested = gameplay::SceneId::Act1HollowRavens;
            }
            ImGui::SameLine();
            if (ImGui::Button("Act II: Day 5")) {
                out_jump_scene_requested = gameplay::SceneId::Act2Day5Hint;
            }
        }

        if (scene_mgr.active_scene() == gameplay::SceneId::PrologueMonetNight) {
            const auto& p = scene_mgr.prologue();
            if (ImGui::CollapsingHeader("Prologue State", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("Tires: front=%d rear=%d | Breath=%d",
                            p.inspected_front_tire() ? 1 : 0,
                            p.inspected_rear_tire() ? 1 : 0,
                            p.monet_breath_done() ? 1 : 0);
                ImGui::Text("Trunk items: %d/3 | Dread: %.1f", p.trunk_items_found(), p.dread());
                ImGui::Text("Henry: (%.0f, %.0f)", p.henry_pos().x, p.henry_pos().y);
            }
        } else if (scene_mgr.active_scene() == gameplay::SceneId::Act1HollowRavens) {
            auto& a1 = scene_mgr.act1();
            auto& s = a1.survival();
            auto& t = a1.tuning();
            if (ImGui::CollapsingHeader("Act I Survival State", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::SliderFloat("Warmth", &s.warmth, 0.0f, 100.0f);
                ImGui::SliderFloat("Stamina", &s.stamina, 0.0f, 100.0f);
                ImGui::SliderFloat("Hunger", &s.hunger, 0.0f, 100.0f);
                ImGui::SliderFloat("Dread", &s.dread, 0.0f, 100.0f);
                ImGui::Text("Wraps=%d | Rabbit=%d | ColdFlint=%d",
                            a1.has_wraps() ? 1 : 0,
                            a1.rabbit_harvested() ? 1 : 0,
                            a1.failed_fire_attempted() ? 1 : 0);
                ImGui::Text("Henry: (%.0f, %.0f, z=%.0f)",
                            a1.henry_pos().x,
                            a1.henry_pos().y,
                            a1.henry_pos().z);
            }
            if (ImGui::CollapsingHeader("True Frost Curves")) {
                ImGui::SliderFloat("Base Cold /s", &t.base_cold_drain, 0.1f, 3.0f);
                ImGui::SliderFloat("Bare Cold x", &t.bare_state_cold_mult, 1.0f, 3.0f);
                ImGui::SliderFloat("Ridge Windchill x", &t.exposed_windchill_mult, 1.0f, 4.0f);
                ImGui::SliderFloat("Isolation Dread /s", &t.isolation_dread_rate, 0.0f, 5.0f);
            }
        } else {
            auto& slice = scene_mgr.day5();
            auto& s = slice.survival();
            auto& t = slice.tuning();
            if (ImGui::CollapsingHeader("Survival State (Diegetic)", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::SliderFloat("Warmth", &s.warmth, 0.0f, 100.0f);
                ImGui::SliderFloat("Stamina", &s.stamina, 0.0f, 100.0f);
                ImGui::SliderFloat("Hunger", &s.hunger, 0.0f, 100.0f);
                ImGui::SliderFloat("Dread", &s.dread, 0.0f, 100.0f);
                ImGui::Text("Bark: %d | Twigs: %d | Collapses: %u",
                            slice.inventory().birch_bark,
                            slice.inventory().deadfall_twigs,
                            s.collapse_count);
                ImGui::Text("Henry: (%.0f, %.0f, z=%.0f) | Hints: %d/3",
                            slice.henry_pos().x,
                            slice.henry_pos().y,
                            slice.henry_pos().z,
                            slice.companion().hints_discovered);
            }
            if (ImGui::CollapsingHeader("True Frost Curves")) {
                ImGui::SliderFloat("Base Cold /s", &t.base_cold_drain, 0.1f, 3.0f);
                ImGui::SliderFloat("Ridge Windchill x", &t.exposed_windchill_mult, 1.0f, 4.0f);
                ImGui::SliderFloat("Fire Warmth /s", &t.fire_warmth_rate, 4.0f, 35.0f);
                ImGui::SliderFloat("Isolation Dread /s", &t.isolation_dread_rate, 0.0f, 5.0f);
                ImGui::SliderFloat("Breath Calm /s", &t.deep_breath_dread_calm, 4.0f, 35.0f);
            }
        }

        if (ImGui::CollapsingHeader("Tactile Pixel-Pastel Shaders", ImGuiTreeNodeFlags_DefaultOpen)) {
            int pal = static_cast<int>(frame_params.palette);
            const char* kPalNames[] = {
                "Prologue: Monet Night",
                "Act I: White Expanse",
                "Acts II-III: Dhurwin Pastel",
                "Act V: Epilogue Dawn",
            };
            if (ImGui::Combo("Act LUT", &pal, kPalNames, 4)) {
                frame_params.palette = static_cast<render::ActPalette>(pal);
            }
            ImGui::SliderFloat("Paper Opacity", &frame_params.paper_opacity, 0.06f, 0.24f);
            ImGui::SliderFloat("Crayon Boil", &frame_params.crayon_jitter_scale, 0.0f, 1.5f);
            ImGui::SliderFloat("Master Audio", &master_volume, 0.0f, 1.0f);
            if (ImGui::Button("Reload HLSL (F5)")) {
                out_reload_shaders_requested = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("Reset Scene")) {
                out_reset_requested = true;
            }
        }
    }
    ImGui::End();

    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    ImGui_ImplSDLGPU3_PrepareDrawData(draw_data, cmd);

    SDL_GPUColorTargetInfo target{};
    target.texture = swapchain_tex;
    target.load_op = SDL_GPU_LOADOP_LOAD;
    target.store_op = SDL_GPU_STOREOP_STORE;

    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
    ImGui_ImplSDLGPU3_RenderDrawData(draw_data, cmd, pass);
    SDL_EndGPURenderPass(pass);
#else
    (void)cmd;
    (void)swapchain_tex;
    (void)scene_mgr;
    (void)frame_params;
    (void)master_volume;
    (void)out_reload_shaders_requested;
    (void)out_reset_requested;
    (void)out_jump_scene_requested;
#endif
}

} // namespace dorian::game
