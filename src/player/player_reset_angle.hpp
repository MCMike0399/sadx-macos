#pragma once

#include "cpu/fidelity_float.hpp"
#include "player/player_coordinates.hpp"
#include "player/player_motion.hpp"
#include "player/player_physics.hpp"
#include "player/player_state.hpp"
#include <functional>

namespace sadx {

// NOTSA: PResetAngle rotates the player speed into world space through the task
// orientation, nudges the task pitch and roll toward the gravity angle globals
// by a 0x800 step, then rotates the speed back into player space and commits
// it. The work runs unless the equipment word bit 0x8000 is clear and the
// squared speed exceeds the squared dash speed.
struct ResetAngleCallees {
    // NOTSA: PConvertVector_P2G, rotates a player-space vector to world space.
    std::function<CoordinateResult(const PlayerOrientation *, NinjaVector &, fidelity::Context &)>
        player_to_world;
    // NOTSA: PConvertVector_G2P, rotates a world-space vector back to player space.
    std::function<CoordinateResult(const PlayerOrientation &, NinjaVector &, fidelity::Context &)>
        world_to_player;
};
enum class ResetAngleResult {
    skipped,               // squared speed exceeds squared dash speed; no stores
    reset,                 // speed and task angles committed
    unavailable_speed,     // the player speed owner is absent
    unavailable_equipment, // the equipment word (playerwk +0x04 high bit) is absent
    unavailable_transform, // a coordinate transform failed; earlier stores stay
};
// FUNCTION: SONIC 0x443ad0 PResetAngle
ResetAngleResult reset_player_angle(PlayerPhysicsState &, PlayerParameters &,
                                    PlayerOrientation &, std::int32_t gravity_angle_x,
                                    std::int32_t gravity_angle_z, const ResetAngleCallees &,
                                    fidelity::Context &);

} // namespace sadx
