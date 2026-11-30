#pragma once
#include <cstdint>

namespace sadx::gamma_action_state {
// The E102WK bytes this transition reads, named from SADXStructsNew.h E102WK:
// laser_mode +0, beam_num +5, generaltimer +8. Only the laser mode is written.
struct SourceState {
    std::uint8_t &laser_mode;
    std::int8_t beam_num;
    std::int16_t general_timer;
};

// taskwk fields the transition reads; mode +0 is the output store.
struct TaskState {
    std::uint8_t &mode;
    std::uint8_t task_id;      // taskwk +2
    std::uint8_t player_index; // taskwk +8
};

// Cached per-frame facts the caller publishes before the action update. The
// event flag is the cached inverted EV_CheckCansel result, matching the source
// global that the caller writes on entry.
struct Flags {
    bool time_hud_enabled = false;
    bool time_zero = false;
    bool event_enabled = false;
};

// The original callees. EV_CheckCansel is recovered by its own owner; KillHimP,
// dsStop_id and dsPlay_oneshot stay behind this seam so the product and judge
// share one body.
struct Services {
    virtual ~Services() = default;
    virtual std::int32_t event_cancel() = 0;
    virtual void kill_player(std::uint8_t player_index) = 0;
    virtual void stop_task_sounds() = 0;
    virtual void play_time_over_sound(std::int32_t tone) = 0;
};

// Gamma's time-over transition. It declines while the HUD timer is off, while the
// action is already time-over (0x31) or dead (0x33), before the course clock reads
// zero, while a beam is out, before sixty general-timer ticks, while an event can be
// cancelled, or for task id three. Otherwise it requests the time-over animation for
// the prior run mode, enters MD_E102_TIMEOVER1, kills the player, stops that task's
// sounds, plays the time-over effect, and releases a locked laser.
// FUNCTION: SONIC 0x47fb90 GammaUpdateActionState
bool update(TaskState &task, SourceState &extra, std::uint16_t &requested_action,
            const Flags &flags, Services &services);
} // namespace sadx::gamma_action_state
