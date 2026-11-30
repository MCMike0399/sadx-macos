#pragma once

#include "cpu/crt_asin.hpp"
#include "cpu/fidelity_float.hpp"
#include "player/player_acceleration.hpp"
#include "player/player_coordinates.hpp"
#include "player/player_input.hpp"
#include "player/player_motion.hpp"
#include "player/player_physics.hpp"
#include "player/player_rotation.hpp"
#include "player/player_state.hpp"
#include "player/player_task.hpp"

namespace sadx {
// NOTSA: the borrowed owners one ground-physics step consumes. The task,
// motion, player, parameters and coordinates are live source owners; gravity
// and input are borrowed views over their session owners.
struct PlayerGroundPhysics {
    PlayerTaskState &task;
    PlayerMotionState &world;
    PlayerPhysicsState &player;
    PlayerParameters &parameters;
    PlayerCoordinates &coordinates;
    const PlayerInputRuntime &input;
    NinjaVector gravity;
    ForcedInputAngleConversion forced_angle;
};

PlayerRotationResult ground_rotate_passive(PlayerGroundPhysics &, fidelity::Context &);
PlayerRotationResult ground_rotate_regular(PlayerGroundPhysics &, std::int32_t target,
                                           fidelity::Context &);
PlayerRotationResult ground_rotate_blended(PlayerGroundPhysics &, std::int32_t target,
                                           fidelity::Context &);
PlayerRotationResult ground_rotate_attribute(PlayerGroundPhysics &, fidelity::Context &);
// NOTSA: the shared PGetAcceleration composition. Installs the rotation owners
// for this call only; without them the maintained native unit seams remain.
PlayerAccelerationResult ground_calculate_acceleration(PlayerGroundPhysics &, fidelity::Context &);
} // namespace sadx
