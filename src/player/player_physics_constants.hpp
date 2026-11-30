#pragma once

#include "cpu/crt_asin.hpp"
#include "math/ninja_math.hpp"
#include "player/floor_angles.hpp"
#include "player/player_contact_attributes.hpp"
#include "player/player_contact_initializer.hpp"
#include "player/player_position.hpp"
#include "player/player_projection.hpp"
#include "player/player_rotation.hpp"
#include "player/player_scene_broadphase.hpp"

namespace sadx {
// NOTSA: one canonical owner for the shared player-physics constant tables.
// Bits are the source data values, not recomputed pi/trig calculations. The
// per-character parameters remain in PlayerParameters; these are the shared
// engine coefficients consumed by rotation, floor angles and position.
const PlayerRotationConstants &player_rotation_constants();
const FloorAngleConstants &player_floor_angle_constants();
const PlayerPositionConstants &player_position_constants();
const CoordinateAxisConstants &player_coordinate_axis_constants();
const ProjectionAngleConstants &player_projection_angle_constants();
// Contact-offset, material and broadphase coefficients consumed by PSetPosition's
// scene pass. Bits are the source data values, not recomputed constants.
const PlayerContactInitializationConstants &player_contact_initializer_constants();
const PlayerContactAttributeConstants &player_contact_attribute_constants();
const ContactParameterTable &player_contact_parameter_defaults();
const SceneBroadphaseConstants &player_scene_broadphase_constants();
// NOTSA: the source CRT inverse policy is selected explicitly. The production
// runtime word is not observable in this checkout, so the native runtime keeps
// the maintained bypass profile instead of inventing a dispatcher.
const CrtAsinRuntime &player_inverse_math();
} // namespace sadx
