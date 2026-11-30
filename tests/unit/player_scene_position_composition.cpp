#include "math/ninja_sine_table.hpp"
#include "player/player_scene_position_composition.hpp"
#include <cstring>
#include <iostream>
#include <stdexcept>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
std::uint32_t bits(float value) {
    std::uint32_t result;
    std::memcpy(&result, &value, 4);
    return result;
}
PlayerContactWork contact_work() {
    const NinjaVector zero{0, 0, 0};
    PlayerContactWork contact;
    contact.radius_at_0 = 0;
    contact.center_at_4 = zero;
    contact.displacement_at_10 = zero;
    contact.direction_at_1c = NinjaVector{0, 1, 0};
    contact.angle_x_at_34 = 0;
    contact.angle_z_at_38 = 0;
    contact.contact_count_at_28 = 0;
    contact.selected_contact_at_2a = 0;
    contact.vector_at_3c = zero;
    contact.vector_at_48 = zero;
    contact.vector_at_54 = zero;
    contact.vector_at_60 = zero;
    contact.vector_at_6c = zero;
    contact.vector_at_78 = zero;
    return contact;
}
struct Fixture {
    const NinjaMatrix unit{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    NinjaMatrixStack stack{std::vector<NinjaMatrix>(4, unit), 1, 0};
    PlayerCoordinates coordinates{ninja_sine_table(), unit, stack};
    X87Context fp{0x7f};
    PlayerTaskState task;
    PlayerPhysicsState physics;
    PlayerMotionState world;
    PlayerParameters parameters;
    PlayerSceneLandscape landscape;
    std::uint32_t special_surface = 0;
    Fixture() {
        task.orientation.flags = 1;
        task.player_index = 0;
        task.character_id = 6;
        task.position = NinjaVector{400, 0, -20};
        task.action_at_0 = 0;
        physics.motion.speed = NinjaVector{0, -0.1F, 0};
        physics.dotp = 0;
        physics.floor_normal = NinjaVector{0, 0, 0};
        physics.attributes = 0;
        physics.prior_attributes = 0;
        physics.flags_at_10 = 0;
        physics.shadow_attributes_top = 0;
        physics.moving_task_at_6c = TaskHandle{};
        physics.cached_land_object_at_74 = SceneResourceReference{};
        physics.no_control_time_at_a = 0;
        physics.source_vector_at_44 = NinjaVector{0, 0, 0};
        physics.contact_work = contact_work();
        world.motion.speed = NinjaVector{0, -0.1F, 0};
        world.angle_x_at_1c = 0;
        world.angle_z_at_24 = 0;
        world.friction_scale = 0;
        parameters.height = 10;
        parameters.pos_error = 0;
        parameters.run_speed = 15;
        parameters.dash_speed = 15;
        parameters.crash_speed = 15;
        landscape.dynamic_count = 0;
        landscape.static_enabled = 0;
        landscape.mesh_groups = SceneResourceReference{};
        landscape.candidate_count = 0;
    }
    NativeScenePositionOwners owners() {
        NativeScenePositionOwners result;
        result.task = &task;
        result.world = &world;
        result.player = &physics;
        result.parameters = &parameters;
        result.landscape = &landscape;
        result.coordinates = &coordinates;
        result.fp = &fp;
        result.special_surface = &special_surface;
        result.gravity = NinjaVector{0, -1, 0};
        result.initializer = &player_contact_initializer_constants();
        result.rotation = &player_rotation_constants();
        result.parameter_defaults = &player_contact_parameter_defaults();
        result.attribute_constants = &player_contact_attribute_constants();
        result.broadphase_constants = &player_scene_broadphase_constants();
        return result;
    }
};
} // namespace

int main() {
    // Empty-land preview: the ordinary scene pass runs initial/early-exit only.
    {
        Fixture f;
        const auto result = position_player_in_scene(f.owners());
        require(result.completed, "empty landscape completes");
        require(result.outcome == 0, "empty landscape outcome");
        require(bits(f.task.position->y) == bits(-0.1F), "world speed displaces the position");
        require(bits(f.task.position->x) == bits(400.0F), "x position unchanged");
        require(f.task.orientation.flags == 0, "initial scene clears the ground bit");
        require(*f.physics.flags_at_10 == 1, "scene status stores the prior task flags");
        require(f.physics.contact_work->displacement_at_10.has_value() &&
                    f.landscape.candidate_count == 0,
                "broadphase leaves the empty candidate table");
        require(f.physics.moving_task_at_6c && !*f.physics.moving_task_at_6c,
                "early exit clears the moving task");
        require(bits(f.parameters.weight) == bits(0.1F), "attributes restore the source defaults");
        require(bits(f.world.friction_scale) == bits(1.0F), "attributes select the default friction");
    }
    // A floor-attribute prior state needs the floor transform owner (seam).
    {
        Fixture f;
        f.physics.prior_attributes = 0x4000;
        const auto result = position_player_in_scene(f.owners());
        require(!result.completed, "floor transform seam stops the pass");
        require(std::string(result.seam) == "native_position_floor_to_world", "named floor seam");
    }
    // A missing contact work cannot invent a contact owner.
    {
        Fixture f;
        f.physics.contact_work.reset();
        const auto result = position_player_in_scene(f.owners());
        require(!result.completed, "missing contact work stops the pass");
        require(std::string(result.seam) == "native_position_contact_work", "named contact seam");
    }
    std::cout << "Position composition: empty-land pass and named seams match the source.\n";
}
