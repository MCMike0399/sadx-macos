#include "player/gamma_action_state.hpp"
#include <cstdint>

namespace {
struct Recorder final : sadx::gamma_action_state::Services {
    std::int32_t cancel_result = 0;
    std::int32_t kill_arg = 0;
    std::int32_t play_tone = 0;
    unsigned cancel_calls = 0, kill_calls = 0, stop_calls = 0, play_calls = 0;
    std::int32_t event_cancel() override {
        ++cancel_calls;
        return cancel_result;
    }
    void kill_player(std::uint8_t player_index) override {
        ++kill_calls;
        kill_arg = player_index;
    }
    void stop_task_sounds() override { ++stop_calls; }
    void play_time_over_sound(std::int32_t tone) override {
        ++play_calls;
        play_tone = tone;
    }
};
} // namespace

// Input words: mode, task_id, player_index, hud, time_zero, event_cached,
// cancel_result, laser_mode, beam_num (sign-extended), general_timer
// (sign-extended), requested_action, stop_token.
// Output words: acted, mode, laser_mode, requested_action, cancel_calls,
// kill_calls, kill_arg, stop_calls, stop_token, play_calls, play_tone.
extern "C" int sadx_native_gamma_action_state(const std::uint32_t *input, std::uint32_t *output) {
    std::uint8_t mode = static_cast<std::uint8_t>(input[0]);
    std::uint8_t laser_mode = static_cast<std::uint8_t>(input[7]);
    std::uint16_t requested = static_cast<std::uint16_t>(input[10]);
    sadx::gamma_action_state::TaskState task{mode, static_cast<std::uint8_t>(input[1]),
                                             static_cast<std::uint8_t>(input[2])};
    sadx::gamma_action_state::SourceState extra{laser_mode, static_cast<std::int8_t>(input[8]),
                                                static_cast<std::int16_t>(input[9])};
    sadx::gamma_action_state::Flags flags{input[3] != 0, input[4] != 0, input[5] != 0};
    Recorder recorder;
    recorder.cancel_result = static_cast<std::int32_t>(input[6]);
    const bool acted = sadx::gamma_action_state::update(task, extra, requested, flags, recorder);
    output[0] = acted ? 1u : 0u;
    output[1] = task.mode;
    output[2] = extra.laser_mode;
    output[3] = requested;
    output[4] = recorder.cancel_calls;
    output[5] = recorder.kill_calls;
    output[6] = static_cast<std::uint32_t>(recorder.kill_arg);
    output[7] = recorder.stop_calls;
    output[8] = recorder.stop_calls ? input[11] : 0;
    output[9] = recorder.play_calls;
    output[10] = static_cast<std::uint32_t>(recorder.play_tone);
    return 1;
}
