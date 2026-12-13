#include "dorian/render/pixel_ui.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>

namespace dorian::render::pixel_ui {

namespace {

// Minimal clean 5x7 uppercase + lowercase + digit + punctuation bitmap glyphs (5 bits wide x 7 rows)
struct Glyph5x7 {
    std::uint8_t rows[7];
};

Glyph5x7 lookup_glyph(char raw_ch) noexcept {
    const unsigned char c = static_cast<unsigned char>(std::toupper(static_cast<unsigned char>(raw_ch)));
    switch (c) {
        case 'A': return {{0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}};
        case 'B': return {{0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}};
        case 'C': return {{0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}};
        case 'D': return {{0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}};
        case 'E': return {{0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}};
        case 'F': return {{0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}};
        case 'G': return {{0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}};
        case 'H': return {{0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}};
        case 'I': return {{0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}};
        case 'J': return {{0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}};
        case 'K': return {{0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}};
        case 'L': return {{0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}};
        case 'M': return {{0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}};
        case 'N': return {{0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}};
        case 'O': return {{0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}};
        case 'P': return {{0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}};
        case 'Q': return {{0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}};
        case 'R': return {{0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}};
        case 'S': return {{0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}};
        case 'T': return {{0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}};
        case 'U': return {{0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}};
        case 'V': return {{0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}};
        case 'W': return {{0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}};
        case 'X': return {{0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}};
        case 'Y': return {{0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}};
        case 'Z': return {{0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}};
        case '0': return {{0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}};
        case '1': return {{0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}};
        case '2': return {{0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F}};
        case '3': return {{0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}};
        case '4': return {{0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}};
        case '5': return {{0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}};
        case '6': return {{0x0E, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x0E}};
        case '7': return {{0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}};
        case '8': return {{0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}};
        case '9': return {{0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E}};
        case '.': return {{0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x06}};
        case ',': return {{0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08}};
        case '!': return {{0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}};
        case '?': return {{0x0E, 0x11, 0x01, 0x06, 0x04, 0x00, 0x04}};
        case ':': return {{0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}};
        case '-': return {{0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}};
        case '\'': return {{0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00}};
        case '[': return {{0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E}};
        case ']': return {{0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E}};
        case '/': return {{0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}};
        case '&': return {{0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D}};
        default:  return {{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}};
    }
}

} // namespace

void push_rect(SpriteBatchQueue& batch,
               float x,
               float y,
               float w,
               float h,
               ColorRGBA color) noexcept {
    SpriteDrawCommand cmd{};
    cmd.world_pos = {x, y, 0.0f};
    cmd.anchor_x = 0.0f;
    cmd.anchor_y = 0.0f;
    cmd.custom_width = w;
    cmd.custom_height = h;
    cmd.tint = color;
    cmd.layer = RenderLayer::Ui;
    cmd.effect_tag = kEffectSolidTint;
    batch.push(cmd);
}

void push_text(SpriteBatchQueue& batch,
               float x,
               float y,
               std::string_view text,
               ColorRGBA color,
               int scale) noexcept {
    const float s = static_cast<float>(std::max(1, scale));
    float cx = x;
    for (char ch : text) {
        if (ch == ' ') {
            cx += 6.0f * s;
            continue;
        }
        const Glyph5x7 g = lookup_glyph(ch);
        for (int row = 0; row < 7; ++row) {
            const std::uint8_t bits = g.rows[row];
            if (bits == 0U) continue;
            int col = 0;
            while (col < 5) {
                if ((bits & (1U << (4 - col))) == 0U) {
                    ++col;
                    continue;
                }
                const int run_start = col;
                while (col < 5 && (bits & (1U << (4 - col))) != 0U) {
                    ++col;
                }
                push_rect(batch,
                          cx + static_cast<float>(run_start) * s,
                          y + static_cast<float>(row) * s,
                          static_cast<float>(col - run_start) * s,
                          s,
                          color);
            }
        }
        cx += 6.0f * s;
    }
}

void push_wrapped_text(SpriteBatchQueue& batch,
                       float x,
                       float y,
                       float max_width_px,
                       std::string_view text,
                       ColorRGBA color,
                       int line_height_px) noexcept {
    const std::size_t max_chars = std::max<std::size_t>(8U, static_cast<std::size_t>(max_width_px / 6.0f));
    float cy = y;
    std::size_t pos = 0;

    while (pos < text.size()) {
        while (pos < text.size() && text[pos] == ' ') {
            ++pos;
        }
        if (pos >= text.size()) break;

        std::size_t end = std::min(text.size(), pos + max_chars);
        if (end < text.size() && text[end] != ' ') {
            const std::size_t last_space = text.rfind(' ', end);
            if (last_space != std::string_view::npos && last_space > pos) {
                end = last_space;
            }
        }

        push_text(batch, x, cy, text.substr(pos, end - pos), color, 1);
        cy += static_cast<float>(line_height_px);
        pos = end;
    }
}

void push_dialogue_slip(SpriteBatchQueue& batch,
                        std::string_view speaker,
                        std::string_view line) noexcept {
    if (line.empty()) return;

    constexpr float kBoxW = 356.0f;
    constexpr float kBoxH = 42.0f;
    constexpr float kBoxX = (static_cast<float>(kInternalWidth) - kBoxW) * 0.5f;
    constexpr float kBoxY = 204.0f;

    // Subtle soft drop shadow + Aged Parchment slip + 1px Sepia Quill frame
    push_rect(batch, kBoxX + 2.0f, kBoxY + 2.0f, kBoxW, kBoxH, ColorRGBA{0.12f, 0.14f, 0.22f, 0.45f});
    push_rect(batch, kBoxX, kBoxY, kBoxW, kBoxH, kSepiaInk);
    push_rect(batch, kBoxX + 1.0f, kBoxY + 1.0f, kBoxW - 2.0f, kBoxH - 2.0f, kParchment);

    const ColorRGBA name_col = (speaker == "Dhurwin") ? kEmberApricot : kAlpineBlue;
    push_rect(batch, kBoxX + 1.0f, kBoxY + 1.0f, 3.0f, kBoxH - 2.0f, name_col);

    if (!speaker.empty()) {
        push_text(batch, kBoxX + 10.0f, kBoxY + 6.0f, speaker, name_col, 1);
    }
    push_wrapped_text(batch, kBoxX + 10.0f, kBoxY + 17.0f, kBoxW - 20.0f, line, kSepiaInk, 10);
}

void push_context_prompt(SpriteBatchQueue& batch, std::string_view prompt) noexcept {
    if (prompt.empty()) return;
    const float w = static_cast<float>(prompt.size()) * 6.0f + 12.0f;
    const float x = (static_cast<float>(kInternalWidth) - w) * 0.5f;
    const float y = 252.0f;
    push_rect(batch, x, y, w, 13.0f, kPrussianInk);
    push_text(batch, x + 6.0f, y + 3.0f, prompt, kCandleWax, 1);
}

void push_firecraft_rhythm(SpriteBatchQueue& batch,
                           float screen_x,
                           float screen_y,
                           const gameplay::FirecraftState& fire,
                           bool dhurwin_guiding) noexcept {
    if (!fire.active) return;

    constexpr float kBarW = 76.0f;
    constexpr float kBarH = 10.0f;
    const float bx = std::clamp(screen_x - kBarW * 0.5f, 8.0f, static_cast<float>(kInternalWidth) - kBarW - 8.0f);
    const float by = std::clamp(screen_y - 36.0f, 12.0f, 190.0f);

    // Outer frame + dark ink track
    push_rect(batch, bx - 1.0f, by - 1.0f, kBarW + 2.0f, kBarH + 2.0f, kParchment);
    push_rect(batch, bx, by, kBarW, kBarH, kPrussianInk);

    // Sweet-spot warm ember zone (wider & golden-pastel when Dhurwin guides Henry!)
    const float zone_w = std::max(6.0f, fire.target_half_width * 2.0f * kBarW);
    const float zone_x = bx + (kBarW - zone_w) * 0.5f;
    push_rect(batch, zone_x, by + 1.0f, zone_w, kBarH - 2.0f, dhurwin_guiding ? kLanternOchre : kEmberApricot);

    // Moving spark cursor pip
    const float cx = bx + fire.cursor_pos * (kBarW - 4.0f);
    push_rect(batch, cx, by - 1.0f, 4.0f, kBarH + 2.0f, kCandleWax);

    // 3 ember progress pips beneath bar
    for (int i = 0; i < gameplay::FirecraftState::kSparksRequired; ++i) {
        const float px = bx + kBarW * 0.5f - 14.0f + static_cast<float>(i) * 11.0f;
        const bool lit = i < fire.steady_sparks;
        push_rect(batch, px, by + kBarH + 4.0f, 6.0f, 4.0f, lit ? kCandleWax : kAlpineBlue);
    }
}

void push_journal_pages(SpriteBatchQueue& batch,
                        const std::vector<narrative::JournalEntry>& entries) noexcept {
    // Left page header
    push_text(batch, 42.0f, 26.0f, "THE RECORD OF", kSepiaInk, 1);
    push_text(batch, 42.0f, 36.0f, "HENRY DORIAN", kAlpineBlue, 1);
    push_rect(batch, 42.0f, 47.0f, 148.0f, 1.0f, kLanternOchre);

    // Place up to 2 entries on left page, remaining entries below the right-page compass rose
    float left_y = 58.0f;
    float right_y = 94.0f;

    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        const bool on_left = (i < 2U);
        const float px = on_left ? 42.0f : 262.0f;
        float& py = on_left ? left_y : right_y;

        push_text(batch, px, py, e.title, e.is_foreshadowing_clue ? kEmberApricot : kAlpineBlue, 1);
        py += 10.0f;
        push_rect(batch, px, py - 2.0f, 120.0f, 1.0f, kLanternOchre);
        push_wrapped_text(batch, px, py + 2.0f, 174.0f, e.body, kSepiaInk, 10);
        // Advance vertically based on line count estimate
        const std::size_t lines = (e.body.size() / 26U) + 2U;
        py += static_cast<float>(lines * 10U + 10U);
    }

    push_context_prompt(batch, "[Tab] Close Record");
}

} // namespace dorian::render::pixel_ui
