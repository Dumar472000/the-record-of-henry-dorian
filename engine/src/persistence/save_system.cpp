#include "dorian/persistence/save_system.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <limits>
#include <unordered_set>

namespace dorian::persistence {

namespace {

constexpr std::size_t kMaxSlotNameLen = 32;
constexpr std::size_t kMaxTextLen = 2048;

bool is_valid_stat(float value) noexcept {
    return std::isfinite(value) && value >= 0.0f && value <= 100.0f;
}

bool is_valid_act(std::int64_t raw_act) noexcept {
    return raw_act >= static_cast<std::int64_t>(narrative::StoryAct::Prologue) &&
           raw_act <= static_cast<std::int64_t>(narrative::StoryAct::ActV_TheRecord);
}

bool read_exact_i64(const nlohmann::json& val, std::int64_t& out) noexcept {
    if (val.is_number_unsigned()) {
        const auto u = val.get<std::uint64_t>();
        if (u > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
            return false;
        }
        out = static_cast<std::int64_t>(u);
        return true;
    }
    if (val.is_number_integer()) {
        out = val.get<std::int64_t>();
        return true;
    }
    return false;
}

} // namespace

bool is_safe_slot_name(std::string_view slot_name) noexcept {
    if (slot_name.empty() || slot_name.size() > kMaxSlotNameLen) {
        return false;
    }
    for (const char c : slot_name) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                        (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!ok) {
            return false;
        }
    }
    return true;
}

std::string serialize_save(const SaveSnapshot& snapshot) {
    nlohmann::json j;
    j["schema_version"] = snapshot.schema_version;
    j["act"] = static_cast<int>(snapshot.act);
    j["player_pos"] = {snapshot.player_pos.x, snapshot.player_pos.y, snapshot.player_pos.z};
    j["warmth"] = snapshot.warmth;
    j["stamina"] = snapshot.stamina;
    j["hunger"] = snapshot.hunger;
    j["dread"] = snapshot.dread;
    j["rng_state"] = snapshot.rng_state;
    j["rng_inc"] = snapshot.rng_inc;
    j["flags"] = snapshot.flags;

    nlohmann::json journal_arr = nlohmann::json::array();
    for (const auto& entry : snapshot.journal) {
        journal_arr.push_back({
            {"id", entry.id},
            {"act", static_cast<int>(entry.act)},
            {"title", entry.title},
            {"body", entry.body},
            {"is_foreshadowing_clue", entry.is_foreshadowing_clue},
        });
    }
    j["journal"] = std::move(journal_arr);
    return j.dump();
}

std::optional<SaveSnapshot> deserialize_save(std::string_view json_text, std::string& out_error) {
    const auto j = nlohmann::json::parse(json_text.begin(), json_text.end(), nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        out_error = "Malformed save JSON";
        return std::nullopt;
    }

    std::int64_t parsed_schema = -1;
    if (!j.contains("schema_version") || !read_exact_i64(j["schema_version"], parsed_schema) ||
        parsed_schema != static_cast<std::int64_t>(kCurrentSaveSchemaVersion)) {
        out_error = "Unsupported or missing save schema_version";
        return std::nullopt;
    }

    std::int64_t parsed_act = -1;
    if (!j.contains("act") || !read_exact_i64(j["act"], parsed_act) || !is_valid_act(parsed_act)) {
        out_error = "Invalid StoryAct in save snapshot";
        return std::nullopt;
    }

    if (!j.contains("player_pos") || !j["player_pos"].is_array() || j["player_pos"].size() != 3) {
        out_error = "Invalid player_pos array";
        return std::nullopt;
    }

    SaveSnapshot snap{};
    snap.schema_version = kCurrentSaveSchemaVersion;
    snap.act = static_cast<narrative::StoryAct>(parsed_act);

    for (std::size_t i = 0; i < 3; ++i) {
        if (!j["player_pos"][i].is_number()) {
            out_error = "Non-numeric coordinate in player_pos";
            return std::nullopt;
        }
    }
    snap.player_pos = {
        j["player_pos"][0].get<float>(),
        j["player_pos"][1].get<float>(),
        j["player_pos"][2].get<float>(),
    };
    if (!std::isfinite(snap.player_pos.x) || !std::isfinite(snap.player_pos.y) ||
        !std::isfinite(snap.player_pos.z)) {
        out_error = "Non-finite player_pos coordinate";
        return std::nullopt;
    }

    auto read_stat = [&](const char* key, float& target) -> bool {
        if (!j.contains(key) || !j[key].is_number()) {
            out_error = std::string("Missing numeric survival stat: ") + key;
            return false;
        }
        target = j[key].get<float>();
        if (!is_valid_stat(target)) {
            out_error = std::string("Out-of-range survival stat: ") + key;
            return false;
        }
        return true;
    };

    if (!read_stat("warmth", snap.warmth) || !read_stat("stamina", snap.stamina) ||
        !read_stat("hunger", snap.hunger) || !read_stat("dread", snap.dread)) {
        return std::nullopt;
    }

    if (!j.contains("rng_state") || !j["rng_state"].is_number_unsigned() ||
        !j.contains("rng_inc") || !j["rng_inc"].is_number_unsigned()) {
        out_error = "Invalid RNG state in save snapshot";
        return std::nullopt;
    }
    snap.rng_state = j["rng_state"].get<std::uint64_t>();
    snap.rng_inc = j["rng_inc"].get<std::uint64_t>();

    if (!j.contains("flags") || !j["flags"].is_object() || j["flags"].size() > kMaxSaveFlags) {
        out_error = "Invalid or oversized flags object";
        return std::nullopt;
    }
    for (const auto& [key, val] : j["flags"].items()) {
        if (key.size() > kMaxTextLen || !val.is_boolean()) {
            out_error = "Invalid flag entry in save snapshot";
            return std::nullopt;
        }
        snap.flags.emplace(key, val.get<bool>());
    }

    if (!j.contains("journal") || !j["journal"].is_array() ||
        j["journal"].size() > kMaxSaveJournalEntries) {
        out_error = "Invalid or oversized journal array";
        return std::nullopt;
    }
    std::unordered_set<std::string> seen_journal_ids;
    seen_journal_ids.reserve(j["journal"].size());
    for (const auto& item : j["journal"]) {
        std::int64_t entry_act = -1;
        if (!item.is_object() || !item.contains("id") || !item["id"].is_string() ||
            !item.contains("act") || !read_exact_i64(item["act"], entry_act) ||
            !is_valid_act(entry_act) || !item.contains("title") || !item["title"].is_string() ||
            !item.contains("body") || !item["body"].is_string() ||
            !item.contains("is_foreshadowing_clue") ||
            !item["is_foreshadowing_clue"].is_boolean()) {
            out_error = "Malformed journal entry in save snapshot";
            return std::nullopt;
        }
        narrative::JournalEntry entry{
            item["id"].get<std::string>(),
            static_cast<narrative::StoryAct>(entry_act),
            item["title"].get<std::string>(),
            item["body"].get<std::string>(),
            item["is_foreshadowing_clue"].get<bool>(),
        };
        if (entry.id.empty() || entry.id.size() > kMaxTextLen || entry.title.size() > kMaxTextLen ||
            entry.body.size() > kMaxTextLen) {
            out_error = "Journal entry string exceeds bounds";
            return std::nullopt;
        }
        if (!seen_journal_ids.insert(entry.id).second) {
            out_error = "Duplicate journal entry id in save snapshot";
            return std::nullopt;
        }
        snap.journal.push_back(std::move(entry));
    }

    return snap;
}

std::string InputReplayLog::to_json() const {
    nlohmann::json j;
    j["seed"] = seed;
    j["frames"] = frames;
    return j.dump();
}

std::optional<InputReplayLog> InputReplayLog::from_json(std::string_view json_text,
                                                        std::string& out_error) {
    const auto j = nlohmann::json::parse(json_text.begin(), json_text.end(), nullptr, false);
    if (j.is_discarded() || !j.is_object() || !j.contains("seed") ||
        !j["seed"].is_number_unsigned() || !j.contains("frames") || !j["frames"].is_array()) {
        out_error = "Malformed InputReplayLog JSON";
        return std::nullopt;
    }
    if (j["frames"].size() > kMaxReplayFrames) {
        out_error = "Replay log exceeds maximum frame count";
        return std::nullopt;
    }

    InputReplayLog log{};
    log.seed = j["seed"].get<std::uint64_t>();
    log.frames.reserve(j["frames"].size());
    for (const auto& f : j["frames"]) {
        if (!f.is_number_unsigned()) {
            out_error = "Invalid action mask in replay log";
            return std::nullopt;
        }
        const auto raw_mask = f.get<std::uint64_t>();
        if (raw_mask > static_cast<std::uint64_t>(std::numeric_limits<input::ActionMask>::max())) {
            out_error = "Action mask overflows uint32_t in replay log";
            return std::nullopt;
        }
        log.frames.push_back(static_cast<input::ActionMask>(raw_mask));
    }
    return log;
}

} // namespace dorian::persistence
