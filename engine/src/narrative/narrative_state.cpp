#include "dorian/narrative/narrative_state.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>

namespace dorian::narrative {

namespace {
constexpr std::size_t kMaxStringLen = 2048;

bool read_bounded_string(const nlohmann::json& obj, const char* key, std::string& out,
                         bool required, std::string& out_error) {
    if (!obj.contains(key)) {
        if (required) {
            out_error = std::string("Missing required string field: ") + key;
            return false;
        }
        out.clear();
        return true;
    }
    if (!obj[key].is_string()) {
        out_error = std::string("Expected string field: ") + key;
        return false;
    }
    out = obj[key].get<std::string>();
    if (out.size() > kMaxStringLen) {
        out_error = std::string("String exceeds max length for field: ") + key;
        return false;
    }
    return true;
}
} // namespace

void NarrativeState::set_flag(std::string_view key, bool value) {
    if (auto it = flags_.find(key); it != flags_.end()) {
        it->second = value;
    } else {
        flags_.emplace(std::string(key), value);
    }
}

bool NarrativeState::get_flag(std::string_view key) const noexcept {
    const auto it = flags_.find(key);
    return it != flags_.end() && it->second;
}

bool NarrativeState::record_journal_entry(JournalEntry entry) {
    if (entry.id.empty() || has_journal_entry(entry.id)) {
        return false;
    }
    journal_.push_back(std::move(entry));
    return true;
}

bool NarrativeState::has_journal_entry(std::string_view id) const noexcept {
    return std::any_of(journal_.begin(), journal_.end(),
                       [id](const JournalEntry& e) { return e.id == id; });
}

bool NarrativeState::load_dialogue_json(std::string_view json_text, std::string& out_error) {
    const auto parsed = nlohmann::json::parse(json_text.begin(), json_text.end(), nullptr, false);
    if (parsed.is_discarded() || !parsed.is_object() || !parsed.contains("nodes") ||
        !parsed["nodes"].is_array()) {
        out_error = "Invalid dialogue JSON: expected object with 'nodes' array";
        return false;
    }

    const auto& raw_nodes = parsed["nodes"];
    if (raw_nodes.size() > kMaxDialogueNodes) {
        out_error = "Dialogue graph exceeds maximum node limit";
        return false;
    }

    std::unordered_map<std::string, DialogueNode, TransparentStringHash, std::equal_to<>> loaded;
    loaded.reserve(raw_nodes.size());

    for (const auto& item : raw_nodes) {
        if (!item.is_object()) {
            out_error = "Dialogue node must be a JSON object";
            return false;
        }
        DialogueNode node{};
        if (!read_bounded_string(item, "id", node.id, true, out_error) || node.id.empty()) {
            if (out_error.empty()) {
                out_error = "Dialogue node id cannot be empty";
            }
            return false;
        }
        if (loaded.contains(node.id)) {
            out_error = "Duplicate dialogue node id: " + node.id;
            return false;
        }
        if (!read_bounded_string(item, "speaker", node.speaker, true, out_error) ||
            !read_bounded_string(item, "line", node.line, true, out_error)) {
            return false;
        }

        if (item.contains("choices")) {
            if (!item["choices"].is_array() || item["choices"].size() > kMaxChoicesPerNode) {
                out_error = "Invalid choices array in node: " + node.id;
                return false;
            }
            for (const auto& raw_choice : item["choices"]) {
                if (!raw_choice.is_object()) {
                    out_error = "Choice must be a JSON object";
                    return false;
                }
                DialogueChoice choice{};
                if (!read_bounded_string(raw_choice, "text", choice.text, true, out_error) ||
                    !read_bounded_string(raw_choice, "next_node_id", choice.next_node_id, false,
                                         out_error) ||
                    !read_bounded_string(raw_choice, "required_flag", choice.required_flag, false,
                                         out_error) ||
                    !read_bounded_string(raw_choice, "set_flag", choice.set_flag, false,
                                         out_error) ||
                    !read_bounded_string(raw_choice, "journal_entry_id", choice.journal_entry_id,
                                         false, out_error)) {
                    return false;
                }
                node.choices.push_back(std::move(choice));
            }
        }
        loaded.emplace(node.id, std::move(node));
    }

    // Referential integrity check: every non-empty next_node_id must exist in loaded graph
    for (const auto& [id, node] : loaded) {
        for (const auto& choice : node.choices) {
            if (!choice.next_node_id.empty() && !loaded.contains(choice.next_node_id)) {
                out_error = "Dangling next_node_id '" + choice.next_node_id + "' in node '" + id +
                            "'";
                return false;
            }
        }
    }

    nodes_ = std::move(loaded);
    active_node_id_.clear();
    last_journal_unlock_.clear();
    return true;
}

bool NarrativeState::start_dialogue(std::string_view node_id) {
    if (!nodes_.contains(node_id)) {
        return false;
    }
    active_node_id_.assign(node_id);
    last_journal_unlock_.clear();
    return true;
}

const DialogueNode* NarrativeState::current_node() const noexcept {
    if (active_node_id_.empty()) {
        return nullptr;
    }
    const auto it = nodes_.find(active_node_id_);
    return it != nodes_.end() ? &it->second : nullptr;
}

std::vector<const DialogueChoice*> NarrativeState::available_choices() const {
    std::vector<const DialogueChoice*> visible;
    const auto* node = current_node();
    if (node == nullptr) {
        return visible;
    }
    for (const auto& choice : node->choices) {
        if (choice.required_flag.empty() || get_flag(choice.required_flag)) {
            visible.push_back(&choice);
        }
    }
    return visible;
}

bool NarrativeState::choose(std::size_t visible_choice_index) {
    const auto visible = available_choices();
    if (visible_choice_index >= visible.size()) {
        return false;
    }
    const DialogueChoice choice = *visible[visible_choice_index];
    if (!choice.set_flag.empty()) {
        set_flag(choice.set_flag, true);
    }
    last_journal_unlock_ = choice.journal_entry_id;

    if (choice.next_node_id.empty()) {
        active_node_id_.clear();
        return true;
    }
    if (!nodes_.contains(choice.next_node_id)) {
        active_node_id_.clear();
        return false;
    }
    active_node_id_ = choice.next_node_id;
    return true;
}

} // namespace dorian::narrative
