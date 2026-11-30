#pragma once
#include "cpu/fidelity_float.hpp"
#include "player/player_contact_attributes.hpp"
#include "player/player_contact_initializer.hpp"
#include "player/player_physics_constants.hpp"
#include "player/player_position.hpp"
#include "player/player_scene_broadphase.hpp"
#include "player/player_scene_resources.hpp"
#include "player/player_task.hpp"
#include <optional>

namespace sadx {
// Borrowed live owners for one PSetPosition scene pass. The reached preview
// supplies an empty landscape (zero candidates, no mesh groups) and a present
// contact work; the contact-response path stays a named seam.
struct NativeScenePositionOwners {
    PlayerTaskState *task = nullptr;
    PlayerMotionState *world = nullptr;
    PlayerPhysicsState *player = nullptr;
    PlayerParameters *parameters = nullptr;
    PlayerSceneLandscape *landscape = nullptr;
    PlayerCoordinates *coordinates = nullptr;
    fidelity::Context *fp = nullptr;
    std::uint32_t *special_surface = nullptr;
    std::optional<NinjaVector> gravity = {};
    const PlayerContactInitializationConstants *initializer = nullptr;
    const PlayerRotationConstants *rotation = nullptr;
    const ContactParameterTable *parameter_defaults = nullptr;
    const PlayerContactAttributeConstants *attribute_constants = nullptr;
    const SceneBroadphaseConstants *broadphase_constants = nullptr;
};
struct NativeScenePositionResult {
    std::int32_t outcome = 0;
    bool completed = false;
    const char *seam = nullptr;
    explicit operator bool() const noexcept { return completed; }
};
// Actual449500 / 445d10 over native owners. The empty-landscape path runs the
// recovered initial/early-exit phases exactly; contact response and registered
// player work report a named seam instead of an invented no-op.
NativeScenePositionResult position_player_in_scene(const NativeScenePositionOwners &);
NativeScenePositionResult position_player_in_scene_alternate(const NativeScenePositionOwners &);
} // namespace sadx
