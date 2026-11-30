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
// Source43c7d0 contact-offset coefficients at the pinned addresses.
constexpr PlayerContactInitializationConstants kContactInitializerConstants{{
    0x00000000U, 0x3f19999aU, 0x3e4ccccdU, 0x3e99999aU,
    0xbf19999aU, 0x3fe66666U, 0x3d4ccccdU, 0x3fd33333U,
    0x3fb33333U, 0xbdcccccdU, 0x3e800000U, 0x3fc00000U,
    0x3f000000U}};
// Source43cb90 material multipliers and the five friction priority stores.
constexpr PlayerContactAttributeConstants kContactAttributeConstants{
    0.5F, 0.45F, 1.5F, 0.65F, 0.6F, {0.15F, 0.1F, 0.5F, 1.5F, 1.0F}};
constexpr SceneBroadphaseConstants kBroadphaseConstants{30.0F, 1.3F};
// Per-character parameter rows: weight, air_resist_y and run_accel. Rows
// beyond the eight characters stay unobserved.
constexpr std::array<ContactParameterDefaults, 8> kContactParameterRows{{
    {0.08F, -0.01F, 0.05F}, {0.08F, -0.01F, 0.06F}, {0.08F, -0.01F, 0.06F},
    {0.08F, -0.01F, 0.05F}, {0.08F, -0.01F, 0.06F}, {0.04F, -0.01F, 0.045F},
    {0.1F, -0.01F, 0.06F}, {0.135F, -0.01F, 0.08F}}};
} // namespace

const PlayerRotationConstants &player_rotation_constants() { return kRotationConstants; }
const FloorAngleConstants &player_floor_angle_constants() { return kFloorAngleConstants; }
const PlayerPositionConstants &player_position_constants() { return kPositionConstants; }
const CoordinateAxisConstants &player_coordinate_axis_constants() { return kAxisConstants; }
const ProjectionAngleConstants &player_projection_angle_constants() { return kProjectionConstants; }
const PlayerContactInitializationConstants &player_contact_initializer_constants() {
    return kContactInitializerConstants;
}
const PlayerContactAttributeConstants &player_contact_attribute_constants() {
    return kContactAttributeConstants;
}
const SceneBroadphaseConstants &player_scene_broadphase_constants() {
    return kBroadphaseConstants;
}
const ContactParameterTable &player_contact_parameter_defaults() {
    static const ContactParameterTable value = [] {
        ContactParameterTable table{};
        for (std::size_t row = 0; row < kContactParameterRows.size(); ++row)
            table[row] = kContactParameterRows[row];
        return table;
    }();
    return value;
}
const CrtAsinRuntime &player_inverse_math() {
    static const CrtAsinRuntime value{1, {}};
    return value;
}
} // namespace sadx
