#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace dorian::assets {

using SpriteId = std::uint32_t;
inline constexpr SpriteId kInvalidSprite = std::numeric_limits<SpriteId>::max();

struct SpriteRegion {
    int width{0};
    int height{0};
    float u0{0.0f};
    float v0{0.0f};
    float u1{1.0f};
    float v1{1.0f};
};

/// Loads pack_atlas.py JSON manifests into integer-indexed SpriteRegions.
/// Name lookups happen only at load time; render loops index by SpriteId in O(1).
class SpriteAtlas {
public:
    static constexpr std::size_t kMaxSprites = 4096U;
    static constexpr int kMaxAtlasDim = 8192;

    [[nodiscard]] static std::optional<SpriteAtlas> load_from_json(std::string_view json_text,
                                                                   std::string& out_error);
    [[nodiscard]] static std::optional<SpriteAtlas> load_from_file(std::string_view file_path,
                                                                   std::string& out_error);

    /// Load-time lookup only (never call inside fixed_update() or render()).
    [[nodiscard]] SpriteId find(std::string_view name) const noexcept;

    [[nodiscard]] const SpriteRegion& get(SpriteId id) const noexcept { return regions_[id]; }
    [[nodiscard]] bool valid(SpriteId id) const noexcept { return id < regions_.size(); }

    [[nodiscard]] int atlas_width() const noexcept { return atlas_width_; }
    [[nodiscard]] int atlas_height() const noexcept { return atlas_height_; }
    [[nodiscard]] std::size_t count() const noexcept { return regions_.size(); }

private:
    int atlas_width_{0};
    int atlas_height_{0};
    std::vector<SpriteRegion> regions_;
    std::unordered_map<std::string, SpriteId> name_to_id_;
};

} // namespace dorian::assets
