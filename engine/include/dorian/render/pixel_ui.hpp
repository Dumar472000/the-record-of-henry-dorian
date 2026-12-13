#pragma once

#include "dorian/gameplay/firecraft.hpp"
#include "dorian/narrative/narrative_state.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <string_view>
#include <vector>

namespace dorian::render {

/// Crisp 5x7 bitmap pixel UI helpers emitting screen-space quads on the 480x270 grid.
/// Zero SDL/GPU dependencies; never outputs pure #000000 or #FFFFFF.
namespace pixel_ui {

inline constexpr ColorRGBA kSepiaInk{59.0f / 255.0f, 47.0f / 255.0f, 47.0f / 255.0f, 1.0f};
inline constexpr ColorRGBA kPrussianInk{24.0f / 255.0f, 28.0f / 255.0f, 50.0f / 255.0f, 0.92f};
inline constexpr ColorRGBA kParchment{239.0f / 255.0f, 229.0f / 255.0f, 209.0f / 255.0f, 0.96f};
inline constexpr ColorRGBA kColdCream{237.0f / 255.0f, 234.0f / 255.0f, 225.0f / 255.0f, 1.0f};
inline constexpr ColorRGBA kLanternOchre{217.0f / 255.0f, 167.0f / 255.0f, 96.0f / 255.0f, 1.0f};
inline constexpr ColorRGBA kEmberApricot{232.0f / 255.0f, 155.0f / 255.0f, 124.0f / 255.0f, 1.0f};
inline constexpr ColorRGBA kCandleWax{247.0f / 255.0f, 227.0f / 255.0f, 190.0f / 255.0f, 1.0f};
inline constexpr ColorRGBA kAlpineBlue{74.0f / 255.0f, 93.0f / 255.0f, 122.0f / 255.0f, 1.0f};

void push_rect(SpriteBatchQueue& batch,
               float x,
               float y,
               float w,
               float h,
               ColorRGBA color) noexcept;

void push_text(SpriteBatchQueue& batch,
               float x,
               float y,
               std::string_view text,
               ColorRGBA color,
               int scale = 1) noexcept;

float push_wrapped_text(SpriteBatchQueue& batch,
                        float x,
                        float y,
                        float max_width_px,
                        std::string_view text,
                        ColorRGBA color,
                        int line_height_px = 10) noexcept;

/// Renders an Undertale / A Short Hike style 1-2 line parchment speech slip at bottom center.
void push_dialogue_slip(SpriteBatchQueue& batch,
                        std::string_view speaker,
                        std::string_view line) noexcept;

/// Renders a subtle diegetic prompt strip along the bottom edge.
void push_context_prompt(SpriteBatchQueue& batch, std::string_view prompt) noexcept;

/// Renders the diegetic Breath-and-Spark ember rhythm bar right above Henry while fire-starting.
void push_firecraft_rhythm(SpriteBatchQueue& batch,
                           float screen_x,
                           float screen_y,
                           const gameplay::FirecraftState& fire,
                           bool dhurwin_guiding) noexcept;

/// Renders Henry's dated Record entries cleanly onto the open Aged Parchment spread.
void push_journal_pages(SpriteBatchQueue& batch,
                        const std::vector<narrative::JournalEntry>& entries) noexcept;

} // namespace pixel_ui
} // namespace dorian::render
