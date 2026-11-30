// KnucklesMaximumHeatAttack_Main: first-tick setup and idle-timer display gate.
#include "player/knuckles_selection_core.hpp"

#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct FakeCalls final : knuckles_selection::HeatAttackCalls {
    bool present = true;
    NinjaVector aura{1.0f, 2.0f, 3.0f};
    std::uint16_t timer = 0xffff;
    std::uint8_t last_index = 0;
    std::vector<float> particles;
    struct Aura {
        NinjaVector position;
        float alpha = 0;
    };
    std::vector<Aura> auras;
    std::vector<std::int32_t> angles;
    float sine = 0.0f;

    knuckles_selection::HeatAttackPlayer player(std::uint8_t index) override {
        last_index = index;
        return {present, aura};
    }
    std::uint16_t &idle_timer(std::uint8_t index) override {
        last_index = index;
        return timer;
    }
    float sin(std::int32_t angle) override {
        angles.push_back(angle);
        return sine;
    }
    void particles_display(float alpha) override { particles.push_back(alpha); }
    void aura_display(const NinjaVector &position, float alpha) override {
        auras.push_back({position, alpha});
    }
};

struct Fixture {
    TaskScheduler scheduler;
    std::shared_ptr<TaskWorkArena> arena = std::make_shared<TaskWorkArena>();
    TaskHandle task;
    std::shared_ptr<FakeCalls> calls = std::make_shared<FakeCalls>();

    Fixture() {
        require(static_cast<bool>(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{})),
                "source pool");
        const auto created = scheduler.create_element(2, 3, knuckles_selection::heat_attack_initialize);
        require(static_cast<bool>(created), "heat attack task");
        task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).player_index = 0;
        auto work = std::make_shared<knuckles_selection::HeatAttackTaskWork>();
        work->calls = calls;
        task->auxiliary_native_work = work;
    }
    void tick() { task->exec(scheduler, task); }
};

void first_tick_installs_source_callbacks() {
    Fixture fixture;
    require(fixture.task->exec == knuckles_selection::heat_attack_initialize, "initializer exec");
    require(fixture.task->display == nullptr, "display callback stays null");
    fixture.tick();
    require(fixture.task->exec == knuckles_selection::heat_attack_task, "main exec installed");
    require(fixture.task->destructor == &TaskScheduler::source_no_op, "null destructor installed");
    require(fixture.task->display == nullptr, "display is still null");
    require(fixture.calls->particles.empty() && fixture.calls->auras.empty(),
            "first tick draws nothing");
}

void idle_timer_gates_the_effects() {
    Fixture fixture;
    fixture.tick();
    fixture.calls->timer = 0xffff;
    fixture.tick();
    require(fixture.calls->particles.empty() && fixture.calls->auras.empty(), "idle timer -1");
    fixture.calls->timer = 0;
    fixture.tick();
    require(fixture.calls->particles.empty(), "timer zero");
    fixture.calls->timer = 4;
    fixture.tick();
    require(fixture.calls->particles.size() == 1, "timer four spawns particles");
    require(std::fabs(fixture.calls->particles[0] - 4.0f / 120.0f) < 1e-6f,
            "particle alpha is timer/120");
    fixture.calls->timer = 5;
    fixture.tick();
    require(fixture.calls->particles.size() == 1, "non-multiple of four draws nothing");
    fixture.calls->timer = 0x77;
    fixture.tick();
    require(fixture.calls->particles.size() == 1, "below clamp draws only at multiples");
}

void clamp_tick_draws_the_aura() {
    Fixture fixture;
    fixture.tick();
    fixture.calls->timer = 0x78;
    fixture.calls->sine = 0.75f;
    fixture.tick();
    require(fixture.calls->auras.size() == 1, "clamp tick draws the aura");
    require(fixture.calls->particles.empty(), "clamp tick draws no particles");
    const auto expected_angle = static_cast<std::int32_t>(1) << 10;
    require(fixture.calls->angles.size() == 1 && fixture.calls->angles[0] == expected_angle,
            "aura angle is the phase byte shifted left ten");
    require(fixture.calls->auras[0].alpha == (0.75f + 1.0f) * 0.5f, "aura alpha sine blur");
    require(fixture.calls->auras[0].position.x == 1.0f &&
                fixture.calls->auras[0].position.y == 2.0f &&
                fixture.calls->auras[0].position.z == 3.0f,
            "aura position is the player collision center");
    fixture.calls->timer = 0x79;
    fixture.tick();
    require(fixture.calls->auras.size() == 1, "above the clamp draws nothing");
}

void absent_player_destroys_the_child() {
    Fixture fixture;
    fixture.tick();
    fixture.calls->present = false;
    fixture.tick();
    require(!fixture.scheduler.active_member(fixture.task), "absent player destroys the task");
}
} // namespace

int main() {
    try {
        first_tick_installs_source_callbacks();
        idle_timer_gates_the_effects();
        clamp_tick_draws_the_aura();
        absent_player_destroys_the_child();
        std::cout << "Knuckles heat attack: setup, particle gate, aura tick and destruction\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Knuckles heat attack: " << error.what() << '\n';
        return 1;
    }
}
