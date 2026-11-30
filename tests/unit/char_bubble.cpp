#include "player/char_bubble.hpp"

#include <cmath>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
void callback(TaskScheduler &, const TaskHandle &) {}
const char_bubble::Callbacks kCallbacks{&callback, &callback, &callback};

struct FakeServices final : char_bubble::Services {
    std::optional<char_bubble::PlayerFacts> facts;
    std::uint16_t fallback_character = 0;
    std::uint32_t next_random = 0;
    std::uint32_t random_calls = 0;
    std::int32_t ticks = 0;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> blends;
    std::optional<std::uint8_t> last_index;
    std::optional<char_bubble::PlayerFacts> player(std::uint8_t index) override {
        last_index = index;
        return facts;
    }
    std::uint16_t current_character() override { return fallback_character; }
    std::uint32_t random() override {
        ++random_calls;
        return next_random;
    }
    std::int32_t pending_logic_ticks() override { return ticks; }
    void set_blend(std::uint32_t target, std::uint32_t mode) override {
        blends.emplace_back(target, mode);
    }
};

struct Fixture {
    TaskScheduler scheduler;
    std::shared_ptr<TaskWorkArena> arena = std::make_shared<TaskWorkArena>();
    TaskHandle task;
    FakeServices services;

    Fixture() {
        require(static_cast<bool>(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{})),
                "source pool");
        const auto created = scheduler.create_element(2, 2, &callback);
        require(static_cast<bool>(created), "task");
        task = created.task;
        require(static_cast<bool>(arena->fill(task->primary_work, 0, 0, 64)), "zero work");
        float index = 0;
        require(static_cast<bool>(arena->write(task->primary_work, 52, &index, sizeof(index))),
                "index store");
    }
    void store_index(float index) {
        require(static_cast<bool>(arena->write(task->primary_work, 52, &index, sizeof(index))),
                "index store");
    }
    void initialize() {
        char_bubble::initialize(scheduler, task, services, kCallbacks);
        require(static_cast<bool>(char_bubble::bind_work(task)), "work attached");
    }
    std::shared_ptr<char_bubble::Work> work() { return char_bubble::bind_work(task); }
    void update() { char_bubble::update(scheduler, task, services); }
};

char_bubble::PlayerFacts swimmer(std::uint8_t character = 0) {
    char_bubble::PlayerFacts facts{};
    facts.character_id = character;
    facts.secondary_mode = 0;
    facts.animation_frame = 0;
    facts.shadow_prior_attributes_top = 0;
    return facts;
}

void groups_and_callbacks() {
    for (const auto &[character, group] : std::vector<std::pair<std::uint8_t, std::uint8_t>>{
             {0, 2}, {2, 0}, {7, 1}, {3, 3}, {5, 4}, {6, 255}}) {
        Fixture fixture;
        fixture.services.facts = swimmer(character);
        fixture.initialize();
        const auto work = fixture.work();
        require(work->group.has_value() == (group != 255), "group presence");
        if (work->group)
            require(*work->group == group, "group selection");
        require(fixture.task->exec == &callback, "exec callback");
        require(fixture.task->display == &callback, "display callback");
        require(fixture.task->destructor == &callback, "destructor callback");
    }
    Fixture fixture;
    fixture.services.facts = std::nullopt;
    fixture.services.fallback_character = 7;
    fixture.initialize();
    require(fixture.work()->group && *fixture.work()->group == 1, "current-character fallback");
    Fixture index;
    index.store_index(3.0f);
    index.services.facts = swimmer(0);
    index.initialize();
    require(index.work()->player_index == 3.0f, "player index store");
}

void first_update_sets_state_and_stops_at_chain() {
    Fixture fixture;
    fixture.services.facts = swimmer(0);
    fixture.initialize();
    bool stopped = false;
    try {
        fixture.update();
    } catch (const char_bubble::Error &error) {
        require(error.boundary == char_bubble::Boundary::BubbleChain, "chain boundary");
        stopped = true;
    }
    require(stopped, "chain stop");
    const auto work = fixture.work();
    require(work->state == 1 && work->wait == 40 && work->variant == 0, "first update stores");
    require(fixture.services.random_calls == 0, "no roll before the spawn state");
    require(fixture.services.blends.size() == 2, "blend count");
    require(fixture.services.blends[0] == std::make_pair(0U, 8U), "blend 0/8");
    require(fixture.services.blends[1] == std::make_pair(1U, 10U), "blend 1/10");
}

void missed_ticks_returns_after_display() {
    Fixture fixture;
    fixture.services.facts = swimmer(0);
    fixture.services.ticks = 1;
    fixture.initialize();
    fixture.update();
    require(fixture.work()->state == 1 && fixture.work()->wait == 40, "state under missed ticks");
    require(fixture.services.blends.empty(), "display suppressed by missed ticks");
}

void wait_counts_before_the_chain_update() {
    Fixture fixture;
    fixture.services.facts = swimmer(0);
    fixture.initialize();
    auto work = fixture.work();
    work->state = 1;
    work->wait = 5;
    fixture.services.ticks = 1;
    fixture.update();
    require(work->wait == 4, "wait decrement");
    work->wait = 0;
    fixture.services.ticks = 0;
    bool stopped = false;
    try {
        fixture.update();
    } catch (const char_bubble::Error &error) {
        require(error.boundary == char_bubble::Boundary::BubbleChain, "zero wait chain");
        stopped = true;
    }
    require(stopped, "zero wait stop");
    require(work->state == 0 && work->wait == 0xffff, "zero wait wraps before the increment");
}

void absent_player_frees_the_task() {
    Fixture fixture;
    fixture.services.facts = swimmer(0);
    fixture.initialize();
    fixture.services.facts = std::nullopt;
    fixture.update();
    require(fixture.task->exec == &TaskScheduler::destroy_callback, "source free-task scheduling");
}

void absent_group_frees_before_the_secondary_mode_read() {
    Fixture fixture;
    fixture.services.facts = swimmer(6);
    fixture.initialize();
    require(!fixture.work()->group, "gamma has no group");
    fixture.update();
    require(fixture.task->exec == &TaskScheduler::destroy_callback, "null row free-task");
}

void rolling_spawn_paths_and_the_water_gate() {
    auto run = [](std::uint8_t secondary, std::uint32_t random_value, std::uint32_t attributes,
                  std::uint8_t state) {
        Fixture fixture;
        auto facts = swimmer(0);
        facts.secondary_mode = secondary;
        facts.shadow_prior_attributes_top = attributes;
        fixture.services.facts = facts;
        fixture.services.next_random = random_value;
        fixture.initialize();
        fixture.work()->state = state;
        std::optional<char_bubble::Boundary> boundary;
        try {
            fixture.update();
        } catch (const char_bubble::Error &error) {
            boundary = error.boundary;
        }
        return std::make_tuple(boundary, fixture.services.random_calls, fixture.work()->variant);
    };
    const auto spawn_gate = static_cast<std::uint32_t>(2);
    // Variant zero rolls at 0.1: random 3276 is below, 3277 is above.
    require(std::get<0>(run(0, 3276, spawn_gate, 1)) == char_bubble::Boundary::BubbleSpawn,
            "variant zero roll below threshold");
    require(std::get<0>(run(0, 3277, spawn_gate, 1)) == char_bubble::Boundary::BubbleChain,
            "variant zero roll above threshold");
    require(std::get<0>(run(0, 3276, 0, 1)) == char_bubble::Boundary::BubbleChain,
            "dry player rejects the bubble node");
    // Variant two rolls at 0.4: 13107 is below, 13108 is above.
    require(std::get<0>(run(39, 13107, spawn_gate, 0)) == char_bubble::Boundary::BubbleSpawn,
            "variant two roll below threshold");
    require(std::get<0>(run(39, 13108, spawn_gate, 0)) == char_bubble::Boundary::BubbleChain,
            "variant two roll above threshold");
    // Variant one is the non-zero rolling variant when the state is live, but
    // that path spawns without a roll.
    require(std::get<0>(run(39, 0, spawn_gate, 1)) == char_bubble::Boundary::BubbleSpawn,
            "variant one unconditional spawn");
    require(std::get<0>(run(39, 0, spawn_gate, 1)) == char_bubble::Boundary::BubbleSpawn,
            "variant one ignores the random draw");
}

void display_and_cleanup_boundaries() {
    Fixture fixture;
    fixture.services.facts = swimmer(0);
    fixture.initialize();
    char_bubble::display(fixture.scheduler, fixture.task, fixture.services);
    require(fixture.services.blends.size() == 2, "empty display blends");
    fixture.services.blends.clear();
    fixture.services.ticks = 1;
    char_bubble::display(fixture.scheduler, fixture.task, fixture.services);
    require(fixture.services.blends.empty(), "missed display returns");
    fixture.services.ticks = 0;
    fixture.work()->has_bubbles = true;
    bool sprite = false;
    try {
        char_bubble::display(fixture.scheduler, fixture.task, fixture.services);
    } catch (const char_bubble::Error &error) {
        require(error.boundary == char_bubble::Boundary::BubbleSprite, "sprite boundary");
        sprite = true;
    }
    require(sprite, "node display stops");
    fixture.work()->has_bubbles = false;
    char_bubble::destroy(fixture.scheduler, fixture.task);
    Fixture cleanup;
    cleanup.services.facts = swimmer(0);
    cleanup.initialize();
    cleanup.work()->has_bubbles = true;
    bool cleanup_stopped = false;
    try {
        char_bubble::destroy(cleanup.scheduler, cleanup.task);
    } catch (const char_bubble::Error &error) {
        require(error.boundary == char_bubble::Boundary::BubbleCleanup, "cleanup boundary");
        cleanup_stopped = true;
    }
    require(cleanup_stopped, "node cleanup stops");
}

void thin_arithmetic_boundaries() {
    Fixture fixture;
    fixture.services.facts = swimmer(0);
    fixture.initialize();
    // PInitialize stores an exact integral player index in scale.y.
    fixture.store_index(3.0f);
    fixture.services.ticks = 1;
    fixture.update();
    require(fixture.services.last_index && *fixture.services.last_index == 3, "exact index");
    Fixture negative;
    negative.services.facts = swimmer(0);
    negative.initialize();
    negative.store_index(-1.5f);
    bool boundary = false;
    try {
        negative.update();
    } catch (const char_bubble::Error &error) {
        require(error.boundary == char_bubble::Boundary::PlayerIndex, "negative index");
        boundary = true;
    }
    require(boundary, "negative index stops");
}
} // namespace

int main() {
    try {
        groups_and_callbacks();
        first_update_sets_state_and_stops_at_chain();
        missed_ticks_returns_after_display();
        wait_counts_before_the_chain_update();
        absent_player_frees_the_task();
        absent_group_frees_before_the_secondary_mode_read();
        rolling_spawn_paths_and_the_water_gate();
        display_and_cleanup_boundaries();
        thin_arithmetic_boundaries();
    } catch (const char_bubble::Error &error) {
        std::cerr << "char_bubble boundary " << static_cast<int>(error.boundary) << '\n';
        return 1;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "CharBubble init/update/display/destroy: groups, state, roll gates and "
                 "explicit chain/sprite/cleanup boundaries passed.\n";
    return 0;
}
