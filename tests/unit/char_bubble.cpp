#include "cpu/crt_integer.hpp"
#include "player/char_bubble.hpp"
#include "player/char_bubble_table.hpp"

#include <cstring>
#include <fstream>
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
    std::optional<char_bubble::Player> registered = char_bubble::Player{0};
    std::uint16_t character_id_value = 0;
    bool character_unknown = false;
    std::optional<std::uint8_t> secondary = 0;
    std::optional<std::uint32_t> shadow = 0;
    std::optional<float> frame = 0;
    std::uint32_t next_random = 0;
    std::uint32_t random_calls = 0;
    std::int32_t ticks = 0;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> blends;
    std::vector<char_bubble::Sprite> sprites;
    X87Context fp{0x7f};

    std::uint16_t character_id() override {
        if (character_unknown)
            throw char_bubble::Error(char_bubble::Boundary::Registry);
        return character_id_value;
    }
    std::optional<char_bubble::Player> player(std::int32_t index) override {
        if (!registered || index < 0)
            return std::nullopt;
        return registered;
    }
    std::uint8_t secondary_mode(char_bubble::Player) override {
        if (!secondary)
            throw char_bubble::Error(char_bubble::Boundary::SecondaryMode);
        return *secondary;
    }
    std::uint32_t shadow_attributes_top(char_bubble::Player) override {
        if (!shadow)
            throw char_bubble::Error(char_bubble::Boundary::Spawn);
        return *shadow;
    }
    float animation_frame(char_bubble::Player) override {
        if (!frame)
            throw char_bubble::Error(char_bubble::Boundary::AnimationFrame);
        return *frame;
    }
    std::uint32_t random() override {
        ++random_calls;
        return next_random;
    }
    std::int32_t pending_logic_ticks() override { return ticks; }
    std::uint32_t truncate_index(float encoded) override {
        return crt_ftol_low32(fp.from_float(encoded), fp);
    }
    void set_blend(std::uint32_t target, std::uint32_t mode) override {
        blends.emplace_back(target, mode);
    }
    void draw_sprite(const char_bubble::Sprite &sprite, unsigned, std::uint32_t) override {
        sprites.push_back(sprite);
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
    void initialize(const char_bubble::Table *table = nullptr) {
        char_bubble::initialize(scheduler, task,
                                table ? table : &char_bubble::character_bubble_table(),
                                services, kCallbacks);
        require(static_cast<bool>(char_bubble::bind_work(task)), "work attached");
    }
    std::shared_ptr<char_bubble::Work> work() { return char_bubble::bind_work(task); }
    void update() { char_bubble::update(scheduler, task, services); }
    void add_node(float factor, float scale, std::int16_t angle) {
        auto node = arena->allocate(52).work;
        require(static_cast<bool>(node), "node allocation");
        require(static_cast<bool>(arena->fill(node, 0, 0, 52)), "node zero");
        const NinjaVector position{1, 2, 3};
        require(static_cast<bool>(arena->write(node, 4, &position, sizeof(position))),
                "node position");
        require(static_cast<bool>(arena->write(node, 0x20, &factor, sizeof(factor))),
                "node factor");
        require(static_cast<bool>(arena->write(node, 0x24, &scale, sizeof(scale))),
                "node scale");
        require(static_cast<bool>(arena->write(node, 0x1c, &angle, sizeof(angle))),
                "node angle");
        nodes.push_back(node);
    }
    void link_nodes() {
        if (nodes.empty())
            return;
        require(static_cast<bool>(arena->set_reference(task->primary_work, 0x10, nodes[0])),
                "list head");
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            require(static_cast<bool>(arena->set_reference(
                        nodes[i], 0x2c, i ? nodes[i - 1] : TaskWorkHandle{})),
                    "node previous");
            require(static_cast<bool>(arena->set_reference(
                        nodes[i], 0x30, i + 1 < nodes.size() ? nodes[i + 1] : TaskWorkHandle{})),
                    "node next");
        }
    }
    std::vector<TaskWorkHandle> nodes;
};

void groups_and_callbacks() {
    for (const auto &[character, group] : std::vector<std::pair<std::uint16_t, std::uint8_t>>{
             {0, 2}, {2, 0}, {7, 1}, {3, 3}, {5, 4}, {6, 255}}) {
        Fixture fixture;
        fixture.services.character_id_value = character;
        fixture.initialize();
        const auto work = fixture.work();
        require(work->selection.has_value(), "selection established");
        if (group != 255) {
            require(work->selection->table != nullptr, "selection row");
            require(work->selection->table->character(work->selection->group) == character,
                    "group selection");
            require(work->selection->group == group, "group index");
        } else {
            require(!work->selection->table, "gamma has no row");
        }
        require(fixture.task->exec == &callback, "exec callback");
        require(fixture.task->display == &callback, "display callback");
        require(fixture.task->destructor == &callback, "destructor callback");
    }
    Fixture fixture;
    fixture.services.character_unknown = true;
    bool stopped = false;
    try {
        fixture.initialize();
    } catch (const char_bubble::Error &error) {
        require(error.boundary == char_bubble::Boundary::Registry, "unknown registration");
        stopped = true;
    }
    require(stopped, "unknown registration stops");
}

void first_update_stores_state_and_walks_the_empty_chain() {
    Fixture fixture;
    fixture.initialize();
    fixture.update();
    const auto work = fixture.work();
    require(work->state == 1 && work->variant == 0, "first update stores");
    // The start trigger stores 40, then the completed empty-list chain reaches
    // the source wait increment at 0x4a29e3.
    require(work->wait == 41, "first update wait after chain increment");
    require(fixture.services.random_calls == 0, "no roll before the spawn state");
    require(fixture.services.blends.size() == 2, "blend count");
    require(fixture.services.blends[0] == std::make_pair(0U, 8U), "blend 0/8");
    require(fixture.services.blends[1] == std::make_pair(1U, 10U), "blend 1/10");
    require(fixture.services.sprites.empty(), "empty chain draws nothing");
}

void missed_ticks_returns_after_display() {
    Fixture fixture;
    fixture.services.ticks = 1;
    fixture.initialize();
    fixture.update();
    require(fixture.work()->state == 1 && fixture.work()->wait == 40, "state under missed ticks");
    require(fixture.services.blends.empty(), "display suppressed by missed ticks");
}

void wait_counts_before_the_chain_update() {
    Fixture fixture;
    fixture.initialize();
    auto work = fixture.work();
    work->state = 1;
    work->wait = 5;
    fixture.services.ticks = 1;
    fixture.update();
    require(work->wait == 4, "wait decrement");
    work->wait = 0;
    fixture.services.ticks = 0;
    fixture.update();
    // The zero wait decrements to 0xffff, clears the state, then the chain
    // walk reaches the source increment and wraps back to zero.
    require(work->state == 0 && work->wait == 0, "zero wait wraps before the increment");
}

void absent_player_frees_the_task() {
    Fixture fixture;
    fixture.initialize();
    fixture.services.registered = std::nullopt;
    fixture.update();
    require(fixture.task->exec == &TaskScheduler::destroy_callback, "source free-task scheduling");
}

void absent_group_frees_before_the_secondary_mode_read() {
    Fixture fixture;
    fixture.services.character_id_value = 6;
    fixture.initialize();
    require(fixture.work()->selection && !fixture.work()->selection->table, "gamma has no row");
    fixture.update();
    require(fixture.task->exec == &TaskScheduler::destroy_callback, "null row free-task");
}

void rolling_spawn_paths_and_the_water_gate() {
    auto run = [](std::uint16_t character, std::uint8_t secondary, std::uint32_t random_value,
                  std::uint32_t attributes, std::uint8_t state) {
        Fixture fixture;
        fixture.services.character_id_value = character;
        fixture.services.secondary = secondary;
        fixture.services.shadow = attributes;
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
    require(std::get<0>(run(0, 0, 3276, spawn_gate, 1)) == char_bubble::Boundary::Spawn,
            "variant zero roll below threshold");
    require(!std::get<0>(run(0, 0, 3277, spawn_gate, 1)),
            "variant zero roll above threshold");
    require(!std::get<0>(run(0, 0, 3276, 0, 1)),
            "dry player rejects the bubble node");
    // Variant two rolls at 0.4 for Sonic: 13107 is below, 13108 is above.
    require(std::get<0>(run(0, 39, 13107, spawn_gate, 0)) == char_bubble::Boundary::Spawn,
            "variant two roll below threshold");
    require(!std::get<0>(run(0, 39, 13108, spawn_gate, 0)),
            "variant two roll above threshold");
    // Amy's group four row is the source 0.3 variant: 9830 is below, 9831 above.
    require(std::get<0>(run(5, 39, 9830, spawn_gate, 0)) == char_bubble::Boundary::Spawn,
            "Amy variant two roll below 0.3");
    require(!std::get<0>(run(5, 39, 9831, spawn_gate, 0)),
            "Amy variant two roll above 0.3");
    // 12000 is above Amy's 0.3 but below Sonic's 0.4.
    require(!std::get<0>(run(5, 39, 12000, spawn_gate, 0)),
            "Amy does not roll at 0.4");
    require(std::get<0>(run(0, 39, 12000, spawn_gate, 0)) == char_bubble::Boundary::Spawn,
            "Sonic still rolls at 0.4");
    // Variant one is the non-zero rolling variant when the state is live, but
    // that path spawns without a roll.
    require(std::get<0>(run(0, 39, 0, spawn_gate, 1)) == char_bubble::Boundary::Spawn,
            "variant one unconditional spawn");
    require(std::get<2>(run(0, 39, 0, spawn_gate, 1)) == 1, "variant one stores");
}

void nonempty_chain_stops_at_the_node_body() {
    Fixture fixture;
    fixture.initialize();
    fixture.add_node(0.5F, 2.0F, -123);
    fixture.link_nodes();
    fixture.work()->state = 1;
    fixture.work()->wait = 5;
    bool stopped = false;
    try {
        fixture.update();
    } catch (const char_bubble::Error &error) {
        require(error.boundary == char_bubble::Boundary::Chain, "node body boundary");
        stopped = true;
    }
    require(stopped, "nonempty chain node body is an explicit boundary");
    require(fixture.services.sprites.size() == 1, "display still walks the node");
    require(fixture.work()->wait == 4, "node body stops before the chain increment");
}

void display_and_cleanup_boundaries() {
    Fixture fixture;
    fixture.initialize();
    char_bubble::display(fixture.scheduler, fixture.task, fixture.services);
    require(fixture.services.blends.size() == 2, "empty display blends");
    require(fixture.services.sprites.empty(), "empty display draws nothing");
    fixture.services.blends.clear();
    fixture.services.ticks = 1;
    char_bubble::display(fixture.scheduler, fixture.task, fixture.services);
    require(fixture.services.blends.empty(), "missed display returns");
    fixture.services.ticks = 0;
    fixture.add_node(0.5F, 2.0F, -123);
    fixture.link_nodes();
    char_bubble::display(fixture.scheduler, fixture.task, fixture.services);
    require(fixture.services.sprites.size() == 1, "one node drawn");
    require(fixture.services.sprites[0].position.z == 3, "node position");
    require(fixture.services.sprites[0].scale_x == 2, "node scale x");
    require(fixture.services.sprites[0].scale_y == 1, "node scale y");
    require(fixture.services.sprites[0].angle == -123, "node angle");
    char_bubble::destroy(fixture.scheduler, fixture.task);
    require(fixture.nodes[0]->released(), "node released");
}

void thin_arithmetic_boundaries() {
    Fixture fixture;
    fixture.initialize();
    // PInitialize stores an exact integral player index in scale.y.
    fixture.store_index(3.0f);
    fixture.services.ticks = 1;
    fixture.update();
    require(fixture.work()->state == 1, "exact index update");
    Fixture negative;
    negative.initialize();
    negative.store_index(-1.5f);
    negative.update();
    require(negative.task->exec == &TaskScheduler::destroy_callback, "negative index frees");
}

void imported_table_matches_source(const std::array<std::uint8_t, 0x438> &bytes) {
    char_bubble::Table decoded{};
    require(char_bubble::decode_table(bytes.data(), bytes.size(), decoded), "decode table");
    const auto &rendered = char_bubble::character_bubble_table();
    for (std::size_t group = 0; group < decoded.groups.size(); ++group) {
        require(decoded.groups[group].character == rendered.groups[group].character,
                "group character");
        for (std::size_t variant = 0; variant < 3; ++variant)
            require(decoded.groups[group].roll_threshold[variant] ==
                        rendered.groups[group].roll_threshold[variant],
                    "roll threshold");
    }
    // The review's defect: Amy (group 4) rolls variant two at 0.3, not 0.4.
    require(rendered.roll_threshold(4, 2) == 0.3F, "Amy group four threshold");
    require(rendered.roll_threshold(0, 2) == 0.4F, "other groups threshold");
}
} // namespace

int main(int argc, char **argv) {
    try {
        require(argc == 2, "table asset argument");
        std::array<std::uint8_t, 0x438> bytes{};
        std::ifstream file(argv[1], std::ios::binary);
        file.read(reinterpret_cast<char *>(bytes.data()), bytes.size());
        require(file.gcount() == static_cast<std::streamsize>(bytes.size()) && file.peek() == EOF,
                "table asset size");
        imported_table_matches_source(bytes);
        groups_and_callbacks();
        first_update_stores_state_and_walks_the_empty_chain();
        missed_ticks_returns_after_display();
        wait_counts_before_the_chain_update();
        absent_player_frees_the_task();
        absent_group_frees_before_the_secondary_mode_read();
        rolling_spawn_paths_and_the_water_gate();
        nonempty_chain_stops_at_the_node_body();
        display_and_cleanup_boundaries();
        thin_arithmetic_boundaries();
    } catch (const char_bubble::Error &error) {
        std::cerr << "char_bubble boundary " << static_cast<int>(error.boundary) << '\n';
        return 1;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "CharBubble init/update/display/destroy: imported table, groups, state, roll "
                 "gates and explicit chain/sprite/cleanup boundaries passed.\n";
    return 0;
}
