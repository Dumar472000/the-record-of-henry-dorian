#include "dorian/assets/sprite_atlas.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <sstream>

namespace dorian::assets {

namespace {

bool is_valid_uv(float v) noexcept {
    return std::isfinite(v) && v >= 0.0f && v <= 1.0f;
}

} // namespace

std::optional<SpriteAtlas> SpriteAtlas::load_from_json(std::string_view json_text,
                                                       std::string& out_error) {
    out_error.clear();

    nlohmann::json doc;
    try {
        doc = nlohmann::json::parse(json_text);
    } catch (const nlohmann::json::exception& ex) {
        out_error = std::string("SpriteAtlas JSON parse failed: ") + ex.what();
        return std::nullopt;
    }

    if (!doc.is_object()) {
        out_error = "SpriteAtlas root must be a JSON object";
        return std::nullopt;
    }

    const int atlas_w = doc.value("atlasWidth", 0);
    const int atlas_h = doc.value("atlasHeight", 0);
    if (atlas_w <= 0 || atlas_h <= 0 || atlas_w > kMaxAtlasDim || atlas_h > kMaxAtlasDim) {
        out_error = "SpriteAtlas atlasWidth/atlasHeight out of valid bounds (1..8192)";
        return std::nullopt;
    }

    const auto sprites_it = doc.find("sprites");
    if (sprites_it == doc.end() || !sprites_it->is_object()) {
        out_error = "SpriteAtlas missing 'sprites' object";
        return std::nullopt;
    }

    if (sprites_it->size() > kMaxSprites) {
        out_error = "SpriteAtlas exceeds maximum sprite count";
        return std::nullopt;
    }

    SpriteAtlas atlas;
    atlas.atlas_width_ = atlas_w;
    atlas.atlas_height_ = atlas_h;
    atlas.regions_.reserve(sprites_it->size());
    atlas.name_to_id_.reserve(sprites_it->size());

    for (const auto& [name, entry] : sprites_it->items()) {
        if (!entry.is_object()) {
            out_error = "Sprite entry '" + name + "' is not an object";
            return std::nullopt;
        }
        const int w = entry.value("w", 0);
        const int h = entry.value("h", 0);
        const float u0 = entry.value("u0", -1.0f);
        const float v0 = entry.value("v0", -1.0f);
        const float u1 = entry.value("u1", -1.0f);
        const float v1 = entry.value("v1", -1.0f);

        if (w <= 0 || h <= 0 || w > atlas_w || h > atlas_h) {
            out_error = "Sprite '" + name + "' has invalid dimensions";
            return std::nullopt;
        }
        if (!is_valid_uv(u0) || !is_valid_uv(v0) || !is_valid_uv(u1) || !is_valid_uv(v1) ||
            u0 >= u1 || v0 >= v1) {
            out_error = "Sprite '" + name + "' has invalid UV coordinates";
            return std::nullopt;
        }

        const auto id = static_cast<SpriteId>(atlas.regions_.size());
        atlas.regions_.push_back(SpriteRegion{w, h, u0, v0, u1, v1});
        atlas.name_to_id_.emplace(name, id);
    }

    return atlas;
}

std::optional<SpriteAtlas> SpriteAtlas::load_from_file(std::string_view file_path,
                                                       std::string& out_error) {
    std::ifstream ifs(std::string(file_path), std::ios::binary);
    if (!ifs.is_open()) {
        out_error = "Failed to open SpriteAtlas manifest: " + std::string(file_path);
        return std::nullopt;
    }
    std::ostringstream ss;
    ss << ifs.rdbuf();
    return load_from_json(ss.str(), out_error);
}

SpriteId SpriteAtlas::find(std::string_view name) const noexcept {
    // Load-time only helper; constructing key string here is outside the frame loop.
    const auto it = name_to_id_.find(std::string(name));
    return it != name_to_id_.end() ? it->second : kInvalidSprite;
}

} // namespace dorian::assets
