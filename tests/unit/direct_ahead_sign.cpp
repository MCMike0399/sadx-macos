// Direct-ahead target yaw sign: SubAngle 0x4383a0 is int16(second - first) and
// every direct-ahead source site negates the sign-extended result with a
// 32-bit NEG. Sonic, Knuckles, Amy and Big had the flipped operand order, so
// the target yaw was aim - facing instead of facing - aim; Miles used the
// negation helper, which diverges only at the -32768 boundary. These cases pin
// the source formula, including the half-turn boundary that only the outer NEG
// makes positive.
#include "player/amy_selection_core.hpp"
#include "player/big_selection_core.hpp"
#include "player/knuckles_selection_core.hpp"
#include "player/miles_selection_core.hpp"
#include "player/player_initialization.hpp"
#include "player/sonic_model.hpp"

#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

// Shared value set for every character: a generic non-zero delta and the two
// sides of the 0x8000 half-turn wrap.
constexpr std::int32_t kFacing = 0x1000;
constexpr std::int32_t kAimGeneric = 0x4000;   // SubAngle = +0x3000, target -0x3000
constexpr std::int32_t kAimBoundary = 0x9000;  // SubAngle = -0x8000, target +0x8000
constexpr std::int32_t kAimBelow = 0x9001;     // SubAngle = -0x7fff, target +0x7fff

struct Expectations {
    std::int32_t generic;
    std::int32_t boundary;
    std::int32_t below;
};

constexpr Expectations kExpectations{-0x3000, 0x8000, 0x7fff};

TaskHandle make_task(TaskScheduler &scheduler, const std::shared_ptr<TaskWorkArena> &arena) {
    require(static_cast<bool>(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{})),
            "source pool");
    const auto created = scheduler.create_element(2, 3, nullptr);
    require(static_cast<bool>(created), "direct-ahead task");
    const auto task = created.task;
    player_initialization::establish_zeroed_primary(scheduler, task);
    auto view = player_initialization::bind_primary_view(task);
    view.player_index = 1;
    view.mode = 1;
    return task;
}

// Run the callback once; later sensor/position service calls may stop at their
// own boundary, but the target yaw store happens before them.
template <class Fn> void run_until_stored(const Fn &fn) {
    try {
        fn();
    } catch (const std::exception &) {
        // The target-yaw store precedes the sensor services.
    }
}

struct SonicCalls final : sonic_model::DirectAheadCalls {
    std::int32_t facing = kFacing, aim = kAimGeneric;
    std::array<std::int32_t, 3> angles{};
    sonic_model::DirectAheadPlayer player(std::uint8_t) override { return {true, facing, aim}; }
    std::uint8_t event_flag(std::uint8_t) override { return 0; }
    std::array<std::int32_t, 3> &object_angles(sonic_model::ObjectId) override { return angles; }
    sonic_model::ObjectId action_model() override { return 0; }
};

struct KnucklesCalls final : knuckles_selection::DirectAheadCalls {
    std::int32_t facing = kFacing, aim = kAimGeneric;
    std::array<std::int32_t, 3> angles{};
    knuckles_selection::DirectAheadPlayer player(std::uint8_t) override {
        return {true, facing, aim};
    }
    std::uint8_t event_flag(std::uint8_t) override { return 0; }
    std::array<std::int32_t, 3> &object_angles(character_pack::ResourceId) override {
        return angles;
    }
    [[noreturn]] void unrecovered(std::uint8_t) override { throw std::runtime_error("mode"); }
};

struct AmyCalls final : amy_selection::DirectAheadCalls {
    std::int32_t facing = kFacing, aim = kAimGeneric;
    std::array<std::int32_t, 3> angles{};
    amy_selection::DirectAheadPlayer player(std::uint8_t) override { return {true, facing, aim}; }
    std::uint8_t event_flag(std::uint8_t) override { return 0; }
    std::array<std::int32_t, 3> &object_angles(character_pack::ResourceId) override {
        return angles;
    }
};

struct BigCalls final : big_selection::DirectAheadCalls {
    std::int32_t facing = kFacing, aim = kAimGeneric;
    std::array<std::int32_t, 3> angles{};
    std::array<float, 3> position{};
    big_selection::DirectAheadPlayer player(std::uint8_t) override { return {true, facing, aim}; }
    std::uint8_t event_flag(std::uint8_t) override { return 0; }
    std::array<std::int32_t, 3> &object_angles(character_pack::ResourceId) override {
        return angles;
    }
    std::array<float, 3> &object_position(character_pack::ResourceId) override { return position; }
    NinjaMatrixPrimitives &matrix_primitives() override {
        throw std::runtime_error("matrix");
    }
    fidelity::Context &arithmetic() override { throw std::runtime_error("arithmetic"); }
};

struct MilesCalls final : miles_selection::AuxiliaryCalls {
    std::int32_t facing = kFacing, aim = kAimGeneric;
    std::array<std::int32_t, 3> rotation_value{};
    std::array<float, 3> position_value{};
    miles_selection::AuxiliaryPlayer player(std::uint8_t) override {
        return {true, facing, aim, 0.0f};
    }
    std::uint8_t event_flag(std::uint8_t) override { return 0; }
    std::array<std::int32_t, 3> &rotation(character_pack::ResourceId) override {
        return rotation_value;
    }
    std::array<float, 3> &position(character_pack::ResourceId) override { return position_value; }
    void push_unit_matrix() override { throw std::runtime_error("matrix"); }
    void set_unit_matrix() override { throw std::runtime_error("matrix"); }
    void pop_matrix() override { throw std::runtime_error("matrix"); }
    void rotate_z(std::int32_t) override { throw std::runtime_error("matrix"); }
    void rotate_y(std::int32_t) override { throw std::runtime_error("matrix"); }
    NinjaVector calculate_vector(const NinjaVector &) override {
        throw std::runtime_error("matrix");
    }
    fidelity::ExactFloat vector_length(const NinjaVector &) override {
        throw std::runtime_error("matrix");
    }
    void normalize(NinjaVector &) override { throw std::runtime_error("matrix"); }
    NinjaVector line_plane_intersection(const NinjaVector &, const NinjaVector &,
                                        const NinjaVector &, const NinjaVector &) override {
        throw std::runtime_error("matrix");
    }
    [[noreturn]] void unrecovered(std::uint8_t) override { throw std::runtime_error("mode"); }
};

void check(const char *name, std::int32_t actual, std::int32_t expected) {
    if (actual != expected)
        throw std::runtime_error(std::string(name) + ": " +
                                 std::to_string(actual) + " != " + std::to_string(expected));
}

} // namespace

int main() {
    try {
        {
            TaskScheduler scheduler;
            auto arena = std::make_shared<TaskWorkArena>();
            const auto task = make_task(scheduler, arena);
            auto calls = std::make_shared<SonicCalls>();
            auto work = std::make_shared<sonic_model::CollisionTaskWork>();
            work->calls = calls;
            task->auxiliary_native_work = work;
            calls->aim = kAimGeneric;
            run_until_stored([&] { sonic_model::collision_task(scheduler, task); });
            check("sonic generic", work->state.target_yaw, kExpectations.generic);
            calls->aim = kAimBoundary;
            run_until_stored([&] { sonic_model::collision_task(scheduler, task); });
            check("sonic boundary", work->state.target_yaw, kExpectations.boundary);
            calls->aim = kAimBelow;
            run_until_stored([&] { sonic_model::collision_task(scheduler, task); });
            check("sonic below", work->state.target_yaw, kExpectations.below);
        }
        {
            TaskScheduler scheduler;
            auto arena = std::make_shared<TaskWorkArena>();
            const auto task = make_task(scheduler, arena);
            auto calls = std::make_shared<KnucklesCalls>();
            auto work = std::make_shared<knuckles_selection::CollisionTaskWork>();
            work->calls = calls;
            task->auxiliary_native_work = work;
            calls->aim = kAimGeneric;
            run_until_stored([&] { knuckles_selection::collision_task(scheduler, task); });
            check("knuckles generic", work->state.target_yaw, kExpectations.generic);
            calls->aim = kAimBoundary;
            run_until_stored([&] { knuckles_selection::collision_task(scheduler, task); });
            check("knuckles boundary", work->state.target_yaw, kExpectations.boundary);
            calls->aim = kAimBelow;
            run_until_stored([&] { knuckles_selection::collision_task(scheduler, task); });
            check("knuckles below", work->state.target_yaw, kExpectations.below);
        }
        {
            TaskScheduler scheduler;
            auto arena = std::make_shared<TaskWorkArena>();
            const auto task = make_task(scheduler, arena);
            auto calls = std::make_shared<AmyCalls>();
            auto work = std::make_shared<amy_selection::DirectAheadWork>();
            work->calls = calls;
            task->auxiliary_native_work = work;
            calls->aim = kAimGeneric;
            run_until_stored([&] { amy_selection::direct_ahead_task(scheduler, task); });
            check("amy generic", work->state.target_yaw, kExpectations.generic);
            calls->aim = kAimBoundary;
            run_until_stored([&] { amy_selection::direct_ahead_task(scheduler, task); });
            check("amy boundary", work->state.target_yaw, kExpectations.boundary);
            calls->aim = kAimBelow;
            run_until_stored([&] { amy_selection::direct_ahead_task(scheduler, task); });
            check("amy below", work->state.target_yaw, kExpectations.below);
        }
        {
            TaskScheduler scheduler;
            auto arena = std::make_shared<TaskWorkArena>();
            const auto task = make_task(scheduler, arena);
            auto calls = std::make_shared<BigCalls>();
            auto work = std::make_shared<big_selection::DirectAheadWork>();
            work->calls = calls;
            task->auxiliary_native_work = work;
            calls->aim = kAimGeneric;
            run_until_stored([&] { big_selection::direct_ahead_task(scheduler, task); });
            check("big generic", work->state.target_yaw, kExpectations.generic);
            calls->aim = kAimBoundary;
            run_until_stored([&] { big_selection::direct_ahead_task(scheduler, task); });
            check("big boundary", work->state.target_yaw, kExpectations.boundary);
            calls->aim = kAimBelow;
            run_until_stored([&] { big_selection::direct_ahead_task(scheduler, task); });
            check("big below", work->state.target_yaw, kExpectations.below);
        }
        {
            TaskScheduler scheduler;
            auto arena = std::make_shared<TaskWorkArena>();
            const auto task = make_task(scheduler, arena);
            auto calls = std::make_shared<MilesCalls>();
            auto work = std::make_shared<miles_selection::AuxiliarySensorWork>();
            work->calls = calls;
            task->auxiliary_native_work = work;
            calls->aim = kAimGeneric;
            run_until_stored([&] { miles_selection::auxiliary_a_task(scheduler, task); });
            check("miles generic", work->state.target_yaw, kExpectations.generic);
            calls->aim = kAimBoundary;
            run_until_stored([&] { miles_selection::auxiliary_a_task(scheduler, task); });
            check("miles boundary", work->state.target_yaw, kExpectations.boundary);
            calls->aim = kAimBelow;
            run_until_stored([&] { miles_selection::auxiliary_a_task(scheduler, task); });
            check("miles below", work->state.target_yaw, kExpectations.below);
        }
        std::cout << "Direct-ahead target yaw: SubAngle sign, half-turn boundary and wrap all match "
                     "the source for Sonic, Knuckles, Amy, Big and Miles\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "direct-ahead sign: " << error.what() << '\n';
        return 1;
    }
}
