#include "dorian/core/rng.hpp"
#include "dorian/narrative/narrative_state.hpp"
#include "dorian/persistence/save_system.hpp"
#include "dorian/physics/oblique_world.hpp"

#include <doctest/doctest.h>

TEST_CASE("NarrativeState loads dialogue JSON, filters gated choices, sets flags, and records Journal entries once") {
    constexpr const char* kDialogueJson = R"({
      "nodes": [
        {
          "id": "day5_fire",
          "speaker": "Dhurwin Mulyall",
          "line": "Cup your palms around the spark, Henry. Do not blow it out.",
          "choices": [
            {
              "text": "Ask about the single track in the snow.",
              "next_node_id": "single_track_reply",
              "required_flag": "noticed_single_track",
              "set_flag": "asked_about_tracks"
            },
            {
              "text": "Steady your hands and strike the flint.",
              "next_node_id": "",
              "set_flag": "lit_first_fire"
            }
          ]
        },
        {
          "id": "single_track_reply",
          "speaker": "Dhurwin Mulyall",
          "line": "Wind covers light steps quickly up here.",
          "choices": []
        }
      ]
    })";

    dorian::narrative::NarrativeState state;
    state.set_act(dorian::narrative::StoryAct::ActII_TheHint);

    std::string err;
    REQUIRE(state.load_dialogue_json(kDialogueJson, err));
    REQUIRE(state.start_dialogue("day5_fire"));
    REQUIRE(state.current_node() != nullptr);
    CHECK(state.current_node()->speaker == "Dhurwin Mulyall");

    // Gated choice hidden before flag is set
    CHECK(state.available_choices().size() == 1);

    // Enable foreshadowing observation flag -> both choices now visible
    state.set_flag("noticed_single_track", true);
    CHECK(state.available_choices().size() == 2);

    REQUIRE(state.choose(0));
    CHECK(state.get_flag("asked_about_tracks"));
    REQUIRE(state.current_node() != nullptr);
    CHECK(state.current_node()->id == "single_track_reply");

    // Journal entries are idempotent by ID
    dorian::narrative::JournalEntry clue{
        "clue_single_tracks",
        dorian::narrative::StoryAct::ActIII_LongCrossing,
        "Tracks in the Pine Basin",
        "Behind us, only my own boots broke the crust.",
        true,
    };
    CHECK(state.record_journal_entry(clue));
    CHECK_FALSE(state.record_journal_entry(clue));
    CHECK(state.has_journal_entry("clue_single_tracks"));
    CHECK(state.journal().size() == 1);
}

TEST_CASE("SaveSystem round-trips snapshots and rejects unsafe slots, bad schema versions, and out-of-range stats") {
    using namespace dorian::persistence;

    CHECK(is_safe_slot_name("slot_01"));
    CHECK(is_safe_slot_name("day5-campfire"));
    CHECK_FALSE(is_safe_slot_name(""));
    CHECK_FALSE(is_safe_slot_name("../escape"));
    CHECK_FALSE(is_safe_slot_name("C:\\windows\\system32"));
    CHECK_FALSE(is_safe_slot_name("nested/slot"));

    SaveSnapshot original{};
    original.act = dorian::narrative::StoryAct::ActIII_LongCrossing;
    original.player_pos = {128.5f, 64.25f, 24.0f};
    original.warmth = 62.5f;
    original.stamina = 80.0f;
    original.hunger = 55.0f;
    original.dread = 18.0f;
    original.rng_state = 987654321ULL;
    original.rng_inc = 13579ULL;
    original.flags["met_dhurwin"] = true;
    original.journal.push_back({
        "cabin_log",
        dorian::narrative::StoryAct::ActIII_LongCrossing,
        "Trapper's Logbook",
        "Only one signature on the page.",
        true,
    });

    const std::string encoded = serialize_save(original);
    std::string err;
    const auto decoded = deserialize_save(encoded, err);
    REQUIRE(decoded.has_value());
    CHECK(decoded->act == original.act);
    CHECK(decoded->player_pos.z == doctest::Approx(24.0f));
    CHECK(decoded->warmth == doctest::Approx(62.5f));
    CHECK(decoded->flags.at("met_dhurwin"));
    REQUIRE(decoded->journal.size() == 1);
    CHECK(decoded->journal[0].is_foreshadowing_clue);

    // Reject corrupted version, integer-truncation overflow, or out-of-range survival values
    CHECK_FALSE(deserialize_save(R"({"schema_version": 99})", err).has_value());
    CHECK_FALSE(
        deserialize_save(R"({"schema_version":4294967297,"act":1,"player_pos":[0,0,0],"warmth":50,"stamina":50,"hunger":50,"dread":0,"rng_state":1,"rng_inc":1,"flags":{},"journal":[]})",
                         err)
            .has_value());
    CHECK_FALSE(
        deserialize_save(R"({"schema_version":1,"act":1,"player_pos":[0,0,0],"warmth":500,"stamina":50,"hunger":50,"dread":0,"rng_state":1,"rng_inc":1,"flags":{},"journal":[]})",
                         err)
            .has_value());
    CHECK_FALSE(deserialize_save("{not valid json", err).has_value());

    // Reject dialogue JSON with dangling next_node_id or duplicate node IDs
    dorian::narrative::NarrativeState bad_dialogue;
    CHECK_FALSE(bad_dialogue.load_dialogue_json(
        R"({"nodes":[{"id":"a","speaker":"Henry","line":"Hi","choices":[{"text":"Go","next_node_id":"missing_node"}]}]})",
        err));
    CHECK_FALSE(bad_dialogue.load_dialogue_json(
        R"({"nodes":[{"id":"dup","speaker":"Henry","line":"One"},{"id":"dup","speaker":"Henry","line":"Two"}]})",
        err));

    // Reject replay action masks exceeding uint32_t range (prevent silent truncation)
    CHECK_FALSE(InputReplayLog::from_json(R"({"seed":1,"frames":[4294967297]})", err).has_value());
}

TEST_CASE("InputReplayLog reproduces identical oblique movement and RNG outcomes across two headless runs") {
    using namespace dorian::input;
    using namespace dorian::persistence;
    using namespace dorian::physics;

    InputReplayLog log{};
    log.seed = 1898;
    for (int i = 0; i < 12; ++i) {
        log.frames.push_back(action_bit(Action::MoveRight) | action_bit(Action::Climb));
    }

    const std::string json = log.to_json();
    std::string err;
    const auto parsed = InputReplayLog::from_json(json, err);
    REQUIRE(parsed.has_value());

    auto run_sim = [](const InputReplayLog& replay) {
        ElevationGrid grid(8, 4, 16.0f, 12.0f);
        grid.set_tile(2, 1, 1U);
        grid.set_tile(3, 1, 1U);

        dorian::core::SeededRng rng(replay.seed);
        InputState input;
        dorian::math::Vec3 pos{20.0f, 24.0f, 0.0f};
        std::uint32_t rng_checksum = 0;

        for (ActionMask mask : replay.frames) {
            input.advance_frame(mask, 1.0f / 60.0f);
            const auto axis = input.move_axis();
            const auto res = move_with_elevation(
                grid,
                ObliqueMoveRequest{pos, {4.0f, 4.0f}, axis * 2.0f, input.down(Action::Climb), true});
            pos = res.position;
            rng_checksum ^= rng.next_u32();
        }
        return std::pair{pos, rng_checksum};
    };

    const auto [pos_a, hash_a] = run_sim(log);
    const auto [pos_b, hash_b] = run_sim(*parsed);

    CHECK(pos_a.x == doctest::Approx(pos_b.x));
    CHECK(pos_a.y == doctest::Approx(pos_b.y));
    CHECK(pos_a.z == doctest::Approx(pos_b.z));
    CHECK(pos_a.z == doctest::Approx(12.0f)); // Confirmed climbed onto tier 1 during replay
    CHECK(hash_a == hash_b);
}
