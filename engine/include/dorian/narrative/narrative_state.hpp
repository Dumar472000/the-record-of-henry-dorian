#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace dorian::narrative {

struct TransparentStringHash {
    using is_transparent = void;
    [[nodiscard]] std::size_t operator()(std::string_view sv) const noexcept {
        return std::hash<std::string_view>{}(sv);
    }
};

enum class StoryAct : std::uint8_t {
    Prologue = 0,
    ActI_WhiteExpanse = 1,
    ActII_TheHint = 2,
    ActIII_LongCrossing = 3,
    ActIV_WhiteoutAscent = 4,
    ActV_TheRecord = 5,
};

struct JournalEntry {
    std::string id;
    StoryAct act{StoryAct::Prologue};
    std::string title;
    std::string body;
    bool is_foreshadowing_clue{false};
};

struct DialogueChoice {
    std::string text;
    std::string next_node_id; // Empty ends the dialogue
    std::string required_flag;
    std::string set_flag;
    std::string journal_entry_id;
};

struct DialogueNode {
    std::string id;
    std::string speaker;
    std::string line;
    std::vector<DialogueChoice> choices;
};

/// Headless story progression, dialogue graph runner, flags, and Henry's Journal.
class NarrativeState {
public:
    static constexpr std::size_t kMaxDialogueNodes = 256;
    static constexpr std::size_t kMaxChoicesPerNode = 8;

    using FlagMap = std::unordered_map<std::string, bool, TransparentStringHash, std::equal_to<>>;

    void set_act(StoryAct act) noexcept { act_ = act; }
    [[nodiscard]] StoryAct act() const noexcept { return act_; }

    void set_flag(std::string_view key, bool value);
    [[nodiscard]] bool get_flag(std::string_view key) const noexcept;
    [[nodiscard]] const FlagMap& flags() const noexcept { return flags_; }

    /// Records a journal entry once (duplicate IDs are ignored to keep Henry's Record clean).
    bool record_journal_entry(JournalEntry entry);
    [[nodiscard]] bool has_journal_entry(std::string_view id) const noexcept;
    [[nodiscard]] const std::vector<JournalEntry>& journal() const noexcept { return journal_; }

    /// Loads and validates a dialogue graph JSON payload (rejects duplicates & dangling targets).
    bool load_dialogue_json(std::string_view json_text, std::string& out_error);

    bool start_dialogue(std::string_view node_id);
    [[nodiscard]] const DialogueNode* current_node() const noexcept;
    [[nodiscard]] std::vector<const DialogueChoice*> available_choices() const;
    bool choose(std::size_t visible_choice_index);

    /// Returns the journal_entry_id triggered by the most recent choose(), or empty if none.
    [[nodiscard]] std::string_view last_journal_unlock() const noexcept {
        return last_journal_unlock_;
    }

private:
    StoryAct act_{StoryAct::Prologue};
    FlagMap flags_;
    std::vector<JournalEntry> journal_;
    std::unordered_map<std::string, DialogueNode, TransparentStringHash, std::equal_to<>> nodes_;
    std::string active_node_id_;
    std::string last_journal_unlock_;
};

} // namespace dorian::narrative
