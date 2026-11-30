#include "player/player_reset_angle.hpp"
#include <iostream>
#include <stdexcept>

namespace {
void require(bool value, const char *message) {
    if (!value)
        throw std::runtime_error(message);
}
} // namespace

int main() {
    try {
        sadx::X87Context fp(0x027f); // Source independent experiment control word, not startup.
        sadx::ResetAngleCallees callees;
        callees.player_to_world = [](const sadx::PlayerOrientation *, sadx::NinjaVector &,
                                     sadx::X87Context &) { return sadx::CoordinateResult{}; };
        callees.world_to_player = [](const sadx::PlayerOrientation &, sadx::NinjaVector &,
                                     sadx::X87Context &) { return sadx::CoordinateResult{}; };

        // Fast player with clear equipment: squared speed exceeds squared dash
        // speed, so the source skips and stores nothing.
        {
            sadx::PlayerPhysicsState body{};
            body.equipment = 0;
            body.motion.speed = {100, 0, 0};
            sadx::PlayerParameters parameters{};
            parameters.dash_speed = 5.0f;
            sadx::PlayerOrientation orientation{};
            orientation.angles = {0x1000, 0x2000, 0x3000};
            const auto result = sadx::reset_player_angle(body, parameters, orientation, 0, 0,
                                                         callees, fp);
            require(result == sadx::ResetAngleResult::skipped, "fast speed must skip");
            require(orientation.angles[0] == 0x1000 && orientation.angles[2] == 0x3000,
                    "skip must not touch the task angles");
        }
        // Slow player with clear equipment: squared speed does not exceed the
        // dash threshold, so the reset nudges pitch and roll by 0x800.
        {
            sadx::PlayerPhysicsState body{};
            body.equipment = 0;
            body.motion.speed = {0, 0, 0};
            sadx::PlayerParameters parameters{};
            parameters.dash_speed = 5.0f;
            sadx::PlayerOrientation orientation{};
            orientation.angles = {0x1000, 0x2000, 0x3000};
            const auto result = sadx::reset_player_angle(body, parameters, orientation, 0, 0,
                                                         callees, fp);
            require(result == sadx::ResetAngleResult::reset, "slow speed must reset");
            require(orientation.angles[0] == 0x800, "pitch nudged by 0x800 toward the gravity angle");
            require(orientation.angles[1] == 0x2000, "yaw is not a reset target");
            require(orientation.angles[2] == 0x2800, "roll nudged by 0x800 toward the gravity angle");
        }
        // Equipment bit 0x8000 forces the reset even at high speed; a small
        // source angle snaps to the target angle when within the step.
        {
            sadx::PlayerPhysicsState body{};
            body.equipment = 0x8000;
            body.motion.speed = {100, 0, 0};
            sadx::PlayerParameters parameters{};
            parameters.dash_speed = 5.0f;
            sadx::PlayerOrientation orientation{};
            orientation.angles = {0x10, 0, 0x20};
            const auto result = sadx::reset_player_angle(body, parameters, orientation, 0, 0,
                                                         callees, fp);
            require(result == sadx::ResetAngleResult::reset, "equipment bit forces the reset");
            require(orientation.angles[0] == 0, "small pitch snaps to the target");
            require(orientation.angles[2] == 0, "small roll snaps to the target");
        }
        // A missing equipment word is an unavailable native fact, not a zero.
        {
            sadx::PlayerPhysicsState body{};
            body.motion.speed = {0, 0, 0};
            sadx::PlayerParameters parameters{};
            parameters.dash_speed = 5.0f;
            sadx::PlayerOrientation orientation{};
            const auto result = sadx::reset_player_angle(body, parameters, orientation, 0, 0,
                                                         callees, fp);
            require(result == sadx::ResetAngleResult::unavailable_equipment,
                    "missing equipment is a boundary");
        }
        // A failed world transform retains the earlier angles (the transform
        // runs before the angle nudges and the reverse transform).
        {
            sadx::PlayerPhysicsState body{};
            body.equipment = 0;
            body.motion.speed = {0, 0, 0};
            sadx::PlayerParameters parameters{};
            parameters.dash_speed = 5.0f;
            sadx::PlayerOrientation orientation{};
            orientation.angles = {0x1000, 0, 0x3000};
            sadx::ResetAngleCallees failing = callees;
            failing.player_to_world = [](const sadx::PlayerOrientation *, sadx::NinjaVector &,
                                         sadx::X87Context &) {
                return sadx::CoordinateResult{sadx::CoordinateFailure::invalid_matrix_stack, 0};
            };
            const auto result = sadx::reset_player_angle(body, parameters, orientation, 0, 0,
                                                         failing, fp);
            require(result == sadx::ResetAngleResult::unavailable_transform,
                    "failed transform is reported");
            require(orientation.angles[0] == 0x1000 && orientation.angles[2] == 0x3000,
                    "failed transform retains the task angles");
        }
        std::cout << "player-reset-angle ok\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "player-reset-angle failed: " << error.what() << "\n";
        return 1;
    }
}
