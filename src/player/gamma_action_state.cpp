#include "player/gamma_action_state.hpp"

namespace sadx::gamma_action_state {
namespace {
// MD_E102 modes this transition names (SADXEnumsNew.h MD_E102).
constexpr std::uint8_t kGroundRun = 0x1f; // MD_E102_GRUN
constexpr std::uint8_t kWaterRun = 0x21;  // MD_E102_WRUN
constexpr std::uint8_t kTimeOver = 0x31;  // MD_E102_TIMEOVER1
constexpr std::uint8_t kKill = 0x33;      // MD_E102_KILL
// PL_ACTION ids selected from the prior mode.
constexpr std::uint16_t kGroundRunTimeOverAction = 0x46;
constexpr std::uint16_t kWaterRunTimeOverAction = 0x47;
constexpr std::uint16_t kOtherTimeOverAction = 0x45;
// The source declines task id three; its role beyond this guard is unestablished.
constexpr std::uint8_t kExcludedTaskId = 3;
constexpr std::int16_t kGeneralTimerThreshold = 0x3c;
constexpr std::uint8_t kLaserLocked = 3;
constexpr std::uint8_t kLaserRelease = 4;
constexpr std::int32_t kTimeOverTone = 0x5a1;
} // namespace

bool update(TaskState &task, SourceState &extra, std::uint16_t &requested_action,
            const Flags &flags, Services &services) {
    if (!flags.time_hud_enabled)
        return false;
    if (task.mode == kTimeOver)
        return false;
    if (task.mode == kKill)
        return false;
    if (!flags.time_zero)
        return false;
    // Signed source comparisons: a positive beam count or a general timer below
    // sixty declines the transition.
    if (extra.beam_num > 0)
        return false;
    if (extra.general_timer < kGeneralTimerThreshold)
        return false;
    if (services.event_cancel() == 1)
        return false;
    if (task.task_id == kExcludedTaskId)
        return false;

    if (task.mode == kGroundRun)
        requested_action = kGroundRunTimeOverAction;
    else if (task.mode == kWaterRun)
        requested_action = kWaterRunTimeOverAction;
    else
        requested_action = kOtherTimeOverAction;
    task.mode = kTimeOver;
    services.kill_player(task.player_index);
    services.stop_task_sounds();
    if (flags.event_enabled)
        services.play_time_over_sound(kTimeOverTone);
    if (extra.laser_mode == kLaserLocked)
        extra.laser_mode = kLaserRelease;
    return true;
}
} // namespace sadx::gamma_action_state
