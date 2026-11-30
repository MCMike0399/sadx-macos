#include "player/player_physics_constants.hpp"

namespace sadx {
namespace {
constexpr std::array<std::uint32_t, 16> kRotationFloatBits{{
    // high-input, cross-slope, low-input, ground-axis, steep weights, halve,
    // unit, blended weights, square scale, angle scale, zero, gravity limit,
    // deadzone, small angle, large angle, gravity slope.
    0x3f666666U, 0x3dcccccdU, 0x3ecccccdU, 0x3d4ccccdU,
    0x3f7d70a4U, 0x3f000000U, 0x3f800000U, 0x3c23d700U,
    0x3d800000U, 0x43800000U, 0x00000000U, 0xbf5eb852U,
    0x45400000U, 0x44c00000U, 0x45800000U, 0x45000000U}};
constexpr std::array<std::uint64_t, 3> kRotationDoubleBits{{
    0xbfeb851eb851eb85ULL, 0x40f0000000000000ULL, 0xbfc45f30b4e4e30aULL}};
constexpr PlayerRotationConstants kRotationConstants{kRotationFloatBits,
                                                     kRotationDoubleBits};
constexpr FloorAngleConstants kFloorAngleConstants{
    0.9999600052833557F, -0.9999600052833557F, 0.0020000000949949026F,
    65536.0, 0.15915497620314795, -0.15915497620314795};
constexpr PlayerPositionConstants kPositionConstants{
    15.0F, -0.9800000190734863F, 65536.0, 0.15915497620314795,
    -0.15915497620314795};
constexpr CoordinateAxisConstants kAxisConstants{0.0F, 1.0F};
constexpr ProjectionAngleConstants kProjectionConstants{
    -1.0F, 65536.0, 0.15915497620314795};
} // namespace

const PlayerRotationConstants &player_rotation_constants() { return kRotationConstants; }
const FloorAngleConstants &player_floor_angle_constants() { return kFloorAngleConstants; }
const PlayerPositionConstants &player_position_constants() { return kPositionConstants; }
const CoordinateAxisConstants &player_coordinate_axis_constants() { return kAxisConstants; }
const ProjectionAngleConstants &player_projection_angle_constants() { return kProjectionConstants; }
const CrtAsinRuntime &player_inverse_math() {
    static const CrtAsinRuntime value{1, {}};
    return value;
}
} // namespace sadx
