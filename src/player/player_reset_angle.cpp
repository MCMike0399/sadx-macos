#include "player/player_reset_angle.hpp"
#include "player/player_heading.hpp"

namespace sadx {
namespace {
constexpr std::uint16_t kEquipmentForcedReset = 0x8000;
constexpr std::int32_t kAngleStep = 0x800;
} // namespace


ResetAngleResult reset_player_angle(PlayerPhysicsState &physics, PlayerParameters &parameters,
                                    PlayerOrientation &orientation,
                                    std::int32_t gravity_angle_x, std::int32_t gravity_angle_z,
                                    const ResetAngleCallees &callees, fidelity::Context &fp) {
    const auto equipment = physics.equipment;
    if (!equipment)
        return ResetAngleResult::unavailable_equipment;
    bool work = false;
    if ((*equipment & kEquipmentForcedReset) != 0) {
        work = true;
    } else {
        // Source skips only when dash_speed^2 is strictly less than |speed|^2;
        // equality and unordered both take the reset work.
        const auto &speed = physics.motion.speed;
        const fidelity::ExactFloat dash(fp, parameters.dash_speed);
        const auto dash_squared = dash * dash;
        const fidelity::ExactFloat z(fp, speed.z);
        const fidelity::ExactFloat y(fp, speed.y);
        const fidelity::ExactFloat x(fp, speed.x);
        const auto speed_squared = (y * speed.y + z * speed.z) + x * speed.x;
        work = dash_squared.compare(speed_squared) != X87Comparison::less;
    }
    if (!work)
        return ResetAngleResult::skipped;
    auto speed = physics.motion.speed;
    if (!callees.player_to_world || !callees.player_to_world(&orientation, speed, fp))
        return ResetAngleResult::unavailable_transform;
    orientation.angles[0] = adjust_angle(orientation.angles[0], gravity_angle_x, kAngleStep);
    orientation.angles[2] = adjust_angle(orientation.angles[2], gravity_angle_z, kAngleStep);
    if (!callees.world_to_player || !callees.world_to_player(orientation, speed, fp))
        return ResetAngleResult::unavailable_transform;
    physics.motion.speed = speed;
    return ResetAngleResult::reset;
}

} // namespace sadx
