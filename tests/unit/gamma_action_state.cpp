#include "player/gamma_action_state.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct World {
    std::uint8_t mode = 0x1f, task_id = 1, player = 2;
    std::uint8_t laser = 3;
    std::int8_t beam = 0;
    std::int16_t general = 60;
    std::uint16_t requested = 0x1234;
    bool hud = true, zero = true, cached = true;
    std::int32_t cancel = 0;
    unsigned cancel_calls = 0, kill_calls = 0, stop_calls = 0, play_calls = 0;
    std::int32_t kill_arg = -1, tone = -1;
    std::vector<int> log;

    bool run() {
        struct Recorder final : sadx::gamma_action_state::Services {
            World &world;
            explicit Recorder(World &world) : world(world) {}
            std::int32_t event_cancel() override {
                ++world.cancel_calls;
                world.log.push_back(1);
                return world.cancel;
            }
            void kill_player(std::uint8_t player_index) override {
                ++world.kill_calls;
                world.kill_arg = player_index;
                world.log.push_back(2);
            }
            void stop_task_sounds() override {
                ++world.stop_calls;
                world.log.push_back(3);
            }
            void play_time_over_sound(std::int32_t value) override {
                ++world.play_calls;
                world.tone = value;
                world.log.push_back(4);
            }
        } recorder(*this);
        sadx::gamma_action_state::TaskState task{mode, task_id, player};
        sadx::gamma_action_state::SourceState extra{laser, beam, general};
        sadx::gamma_action_state::Flags flags{hud, zero, cached};
        return sadx::gamma_action_state::update(task, extra, requested, flags, recorder);
    }
};
} // namespace

int main() {
    {
        World world;
        require(world.run(), "the valid time-over case runs");
        require(world.mode == 0x31, "the task enters MD_E102_TIMEOVER1");
        require(world.requested == 0x46, "ground run requests its time-over action");
        require(world.laser == 4, "a locked laser is released");
        require(world.kill_calls == 1 && world.kill_arg == 2, "the player index reaches KillHimP");
        require(world.stop_calls == 1, "the task sounds are stopped");
        require(world.play_calls == 1 && world.tone == 0x5a1, "the time-over tone is played");
        require(world.cancel_calls == 1, "the live event guard is called once");
        require(world.log == std::vector<int>({1, 2, 3, 4}), "callee order matches the source");
    }
    {
        World world;
        world.hud = false;
        require(!world.run(), "a hidden HUD timer declines");
        require(world.mode == 0x1f && world.laser == 3 && world.requested == 0x1234,
                "a declined case writes nothing");
        require(world.cancel_calls == 0, "a hidden HUD timer never calls the event guard");
    }
    for (std::uint8_t mode : {std::uint8_t{0x31}, std::uint8_t{0x33}}) {
        World world;
        world.mode = mode;
        require(!world.run(), "the existing time-over and kill modes decline");
        require(world.cancel_calls == 0, "the mode guard precedes the event call");
    }
    {
        World world;
        world.zero = false;
        require(!world.run(), "a running course clock declines");
        require(world.cancel_calls == 0, "the clock guard precedes the event call");
    }
    {
        World world;
        world.beam = 1;
        require(!world.run(), "a beam in flight declines");
        World released;
        released.beam = -1;
        require(released.run(), "a negative beam byte passes the signed guard");
    }
    {
        World world;
        world.general = 59;
        require(!world.run(), "a general timer below sixty declines");
        World ready;
        ready.general = 60;
        require(ready.run(), "exactly sixty general-timer ticks pass");
    }
    {
        World world;
        world.cancel = 1;
        require(!world.run(), "a cancellable event declines");
        require(world.cancel_calls == 1 && world.kill_calls == 0,
                "the event guard is the last decline");
    }
    {
        World world;
        world.task_id = 3;
        require(!world.run(), "task id three declines");
        require(world.cancel_calls == 1, "the id guard follows the event call");
    }
    {
        World world;
        world.mode = 0x21;
        require(world.run() && world.requested == 0x47, "water run requests its time-over action");
        World other;
        other.mode = 0x20;
        require(other.run() && other.requested == 0x45,
                "every other mode requests the default action");
    }
    {
        World world;
        world.cached = false;
        require(world.run(), "a cancelled event still runs the transition");
        require(world.kill_calls == 1 && world.stop_calls == 1, "kill and stop are unconditional");
        require(world.play_calls == 0, "the cached event flag gates only the tone");
    }
    {
        World world;
        world.laser = 2;
        require(world.run() && world.laser == 2, "a non-locked laser is left alone");
        World seven;
        seven.player = 7;
        require(seven.run() && seven.kill_arg == 7, "the actual player index is forwarded");
    }
    std::printf("gamma_action_state: ok\n");
    return 0;
}
