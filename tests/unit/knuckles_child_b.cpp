// Knuckles_ChildTaskB: source model-swap selector, spring core and its regions.
#include "player/knuckles_selection_core.hpp"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct FakeTrig final : knuckles_selection::ChildBTrig {
    float value = 1.0f;
    std::int32_t last = 0;
    float cosine(std::int32_t angle) override {
        last = angle;
        return value;
    }
};
struct FakeCalls final : knuckles_selection::ChildBCalls {
    knuckles_selection::ChildBPlayer value{};
    int deform_calls = 0;
    int deformed_sets = 0;
    int original_sets = 0;
    knuckles_selection::ChildBSource last_source = knuckles_selection::ChildBSource::none;
    std::int32_t last_angle = 0;
    FakeTrig trig_;
    X87Context fp{0x37f};
    knuckles_selection::ChildBPlayer player(std::uint8_t) override { return value; }
    void deform(knuckles_selection::ChildBSource source, std::int32_t angle) override {
        ++deform_calls;
        last_source = source;
        last_angle = angle;
    }
    void set_models_deformed() override { ++deformed_sets; }
    void set_models_original() override { ++original_sets; }
    knuckles_selection::ChildBTrig &trig() override { return trig_; }
    fidelity::Context &arithmetic() override { return fp; }
};
struct Fixture {
    TaskScheduler scheduler;
    std::shared_ptr<TaskWorkArena> arena = std::make_shared<TaskWorkArena>();
    TaskHandle task;
    std::shared_ptr<FakeCalls> calls = std::make_shared<FakeCalls>();
    Fixture() {
        require(static_cast<bool>(scheduler.initialize_source_pool(arena, {})), "source pool");
        const auto created = scheduler.create_element(3, 3, knuckles_selection::child_b_task);
        require(static_cast<bool>(created), "child task");
        task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).player_index = 0;
        auto work = std::make_shared<knuckles_selection::ChildBTaskWork>();
        work->calls = calls;
        task->auxiliary_native_work = work;
    }
    void tick() { task->exec(scheduler, task); }
    knuckles_selection::Primary view() {
        return player_initialization::bind_primary_view(task);
    }
};
std::uint32_t bits(float value) {
    std::uint32_t result;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}
void work_layout_matches_the_source_motion_block() {
    require(sizeof(knuckles_selection::ChildBWorkState) == 64, "source work size");
    require(offsetof(knuckles_selection::ChildBWorkState, vertical_speed) == 0x08,
            "spd.y offset");
    require(offsetof(knuckles_selection::ChildBWorkState, phase) == 0x30, "phase offset");
}
void mode_zero_installs_destructor_and_deformed_models() {
    Fixture fixture;
    fixture.calls->value = {true, {0, 0, 0}, knuckles_selection::ChildBSource::first};
    fixture.tick();
    require(fixture.view().mode == 1, "mode advances to one");
    require(fixture.task->destructor == knuckles_selection::child_b_destruct,
            "destructor installed");
    require(fixture.task->display == nullptr, "source display stays null");
    require(fixture.calls->deform_calls == 0, "mode zero does not deform");
    require(fixture.calls->deformed_sets == 1, "mode zero publishes the swapped models");
}
void mode_one_advances_the_spring_and_deforms() {
    Fixture fixture;
    fixture.calls->value = {true, {0.0f, 1.0f, 0.0f}, knuckles_selection::ChildBSource::first};
    fixture.tick();
    fixture.calls->trig_.value = 1.0f;
    fixture.tick();
    require(fixture.calls->deform_calls == 1, "mode one deforms once");
    require(fixture.calls->last_source == knuckles_selection::ChildBSource::first,
            "first action root selects the first source");
    // |spd| is 1, so the spring follows 2, decays by 0.98 to 1.96, and the
    // phase advances by trunc(1.96 * 512) + 0x800 = 1003 + 2048.
    require(bits(fixture.calls->value.speed.y) == bits(1.0f), "speed input unchanged");
    const auto &state = std::static_pointer_cast<knuckles_selection::ChildBTaskWork>(
                            fixture.task->auxiliary_native_work)
                            ->state;
    require(bits(state.vertical_speed) == bits(1.96f), "spring magnitude");
    require(state.phase == 3051, "phase advance");
    require(fixture.calls->trig_.last == 3051, "cosine consumes the new phase");
    require(fixture.view().rotation[2] == fixture.calls->last_angle, "source angle store");
    require(fixture.calls->last_angle != 0, "nonzero angle");
}
void a_zero_speed_speed_matches_keep_the_phase_bias() {
    knuckles_selection::ChildBWorkState state;
    FakeCalls calls;
    const auto result = knuckles_selection::advance_child_b(
        state, {0.0f, 0.0f, 0.0f}, calls.trig_, calls.fp);
    require(bits(result.vertical_speed) == bits(0.0f), "zero spring");
    require(result.phase == 0x800, "bias only");
    require(result.angle == 0, "zero angle");
}
void an_unknown_root_object_returns_before_the_switch() {
    Fixture fixture;
    fixture.calls->value = {true, {0, 1, 0}, knuckles_selection::ChildBSource::none};
    fixture.tick();
    require(fixture.view().mode == 0, "mode untouched");
    require(fixture.task->destructor == nullptr, "destructor untouched");
    require(fixture.calls->deformed_sets == 0, "models untouched");
    require(fixture.calls->deform_calls == 0, "no deformation");
}
void a_missing_player_destroys_the_child() {
    Fixture fixture;
    fixture.calls->value = {false, {}, knuckles_selection::ChildBSource::first};
    fixture.tick();
    require(!fixture.scheduler.active_member(fixture.task), "destroyed child");
    require(fixture.calls->deformed_sets == 0, "no model swap");
}
void an_unknown_mode_destroys_then_republishes_the_copy() {
    Fixture fixture;
    fixture.calls->value = {true, {0, 0, 0}, knuckles_selection::ChildBSource::first};
    fixture.tick();
    fixture.view().mode = 2;
    fixture.tick();
    require(!fixture.scheduler.active_member(fixture.task), "destroyed child");
    require(fixture.calls->deformed_sets == 2, "services survive the destruction");
}
void the_destructor_restores_the_original_models() {
    Fixture fixture;
    fixture.calls->value = {true, {0, 0, 0}, knuckles_selection::ChildBSource::first};
    fixture.tick();
    knuckles_selection::child_b_destruct(fixture.scheduler, fixture.task);
    require(fixture.calls->original_sets == 1, "original models restored");
}
void the_region_cutoffs_follow_the_source_order() {
    FakeCalls calls;
    using knuckles_selection::ChildBRegion;
    const auto nan = std::numeric_limits<float>::quiet_NaN();
    require(knuckles_selection::child_b_region(0, 0.2f, 0, calls.fp) ==
                ChildBRegion::full_angle, "y at the cutoff takes the full angle");
    require(knuckles_selection::child_b_region(0, 0.1999f, 0, calls.fp) ==
                ChildBRegion::none, "inside y range");
    require(knuckles_selection::child_b_region(-2.0f, 0, 0, calls.fp) ==
                ChildBRegion::none, "x at the cutoff is not below");
    require(knuckles_selection::child_b_region(-2.01f, 0, 0, calls.fp) ==
                ChildBRegion::half_angle, "x below -2 takes the half angle");
    require(knuckles_selection::child_b_region(0, 0, 2.0f, calls.fp) ==
                ChildBRegion::none, "|z| at the cutoff is not above");
    require(knuckles_selection::child_b_region(0, 0, -2.01f, calls.fp) ==
                ChildBRegion::quarter_angle, "|z| above 2 takes the quarter angle");
    require(knuckles_selection::child_b_region(0, nan, 0, calls.fp) ==
                ChildBRegion::none, "unordered y takes no region");
}
} // namespace

int main() {
    try {
        work_layout_matches_the_source_motion_block();
        mode_zero_installs_destructor_and_deformed_models();
        mode_one_advances_the_spring_and_deforms();
        a_zero_speed_speed_matches_keep_the_phase_bias();
        an_unknown_root_object_returns_before_the_switch();
        a_missing_player_destroys_the_child();
        an_unknown_mode_destroys_then_republishes_the_copy();
        the_destructor_restores_the_original_models();
        the_region_cutoffs_follow_the_source_order();
        std::cout << "Knuckles_ChildTaskB core passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "knuckles child b: " << error.what() << '\n';
        return 1;
    }
}
