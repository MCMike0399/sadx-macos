// player/big_selection_core: BigHud_DrawWeightAndLife's guard prefix.
// 0x46fb00 returns before any sprite submission on the Twinkle Circuit board,
// on a missed frame (loop_count / MissedFrames), while HideHud is negative, or
// in the fishing global mode when an event/mission-clear status is active.
#include "player/big_selection_core.hpp"

#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
sadx::big_selection::HudDrawOutcome run(std::int32_t missed_frames, std::int8_t hide_hud,
                                        std::int32_t global_mode, bool twinkle,
                                        bool mission_clear) {
    sadx::big_selection::HudGuardState state;
    state.missed_frames = missed_frames;
    state.hide_hud = hide_hud;
    state.global_mode = global_mode;
    state.twinkle_circuit = twinkle;
    state.mission_clear = mission_clear;
    return sadx::big_selection::hud_draw_guards(state);
}
} // namespace

int main() {
    try {
        using sadx::big_selection::HudDrawOutcome;
        require(run(0, 0, 0, false, false) == HudDrawOutcome::draw, "clear state draws");
        require(run(0, 0, 0, true, false) == HudDrawOutcome::inactive,
                "Twinkle Circuit hides the HUD");
        require(run(1, 0, 0, false, false) == HudDrawOutcome::inactive,
                "a missed frame hides the HUD");
        require(run(0, -1, 0, false, false) == HudDrawOutcome::inactive,
                "negative HideHud hides the HUD");
        require(run(0, 0, 10, false, true) == HudDrawOutcome::inactive,
                "fishing mode with mission clear hides the HUD");
        require(run(0, 0, 10, false, false) == HudDrawOutcome::draw,
                "fishing mode without mission clear draws");
        require(run(0, 0, 9, false, true) == HudDrawOutcome::draw,
                "mission clear outside fishing mode draws");
        require(run(0, 0, 0, false, false) == HudDrawOutcome::draw,
                "preview guard state draws the body only if the task exists");
        std::cout << "Big HUD guards: Twinkle, missed frame, HideHud and fishing "
                     "mission-clear gates in source order\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
