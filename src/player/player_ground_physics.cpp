#include "player/player_ground_physics.hpp"

#include "player/ground_acceleration_internal.hpp"
#include "player/player_heading.hpp"
#include "player/player_physics_constants.hpp"

namespace sadx {
namespace {
PlayerRotationRuntime rotation_runtime(const PlayerGroundPhysics &owners) {
    PlayerRotationRuntime runtime;
    runtime.passed_player_no_control_timer =
        player_no_control_timer(owners.player);
    runtime.world_gravity = owners.gravity;
    runtime.input = owners.input;
    runtime.forced_angle = owners.forced_angle;
    return runtime;
}

class AccelerationServices final : public physics::GroundRotationServices {
  public:
    AccelerationServices(PlayerGroundPhysics &owners, fidelity::Context &fp)
        : owners(owners), fp(fp), runtime(rotation_runtime(owners)) {}
    void passive(physics::GroundContext &) override {
        fail_if(rotate_player_passive(owners.task, owners.world, owners.player, owners.parameters,
                                      player_rotation_constants(), runtime, owners.coordinates,
                                      fp),
                "passive_rotation");
    }
    void reset(physics::GroundContext &) override {
        throw physics::UnavailableGroundOperation("direction_reset");
    }
    void attribute(physics::GroundContext &) override {
        fail_if(rotate_player_attribute(owners.task, owners.world, owners.player, owners.parameters,
                                        player_rotation_constants(), runtime, owners.coordinates,
                                        fp),
                "attribute_rotation");
    }
    void turn(physics::GroundContext &, std::int32_t angle, physics::GroundYaw yaw) override {
        switch (yaw) {
        case physics::GroundYaw::Fast:
            fail_if(turn_player_heading(owners.task.orientation, owners.player.motion, angle,
                                        owners.coordinates, fp),
                    "yaw_fast");
            break;
        case physics::GroundYaw::BlendedSmallTurn:
        case physics::GroundYaw::BlendedAttribute:
            fail_if(rotate_player_blended(owners.task, owners.player, owners.parameters, angle,
                                          player_rotation_constants(), owners.coordinates, fp),
                    "yaw_blended");
            break;
        case physics::GroundYaw::Regular:
            fail_if(rotate_player_regular(owners.task, owners.world, owners.player, angle,
                                          player_rotation_constants(), runtime, owners.coordinates,
                                          fp),
                    "yaw_regular");
            break;
        }
    }

  private:
    template <class Result> static void fail_if(const Result &result, const char *name) {
        if (!result)
            throw physics::UnavailableGroundOperation(name);
    }
    PlayerGroundPhysics &owners;
    fidelity::Context &fp;
    PlayerRotationRuntime runtime;
};

struct ServicesScope {
    explicit ServicesScope(physics::GroundRotationServices *services)
        : previous(physics::set_ground_rotation_services(services)) {}
    ~ServicesScope() { physics::set_ground_rotation_services(previous); }
    ServicesScope(const ServicesScope &) = delete;
    ServicesScope &operator=(const ServicesScope &) = delete;
    physics::GroundRotationServices *previous;
};
} // namespace

PlayerRotationResult ground_rotate_passive(PlayerGroundPhysics &owners, fidelity::Context &fp) {
    const auto runtime = rotation_runtime(owners);
    return rotate_player_passive(owners.task, owners.world, owners.player, owners.parameters,
                                 player_rotation_constants(), runtime, owners.coordinates, fp);
}

PlayerRotationResult ground_rotate_regular(PlayerGroundPhysics &owners, std::int32_t target,
                                           fidelity::Context &fp) {
    const auto runtime = rotation_runtime(owners);
    return rotate_player_regular(owners.task, owners.world, owners.player, target,
                                 player_rotation_constants(), runtime, owners.coordinates, fp);
}

PlayerRotationResult ground_rotate_blended(PlayerGroundPhysics &owners, std::int32_t target,
                                           fidelity::Context &fp) {
    return rotate_player_blended(owners.task, owners.player, owners.parameters, target,
                                 player_rotation_constants(), owners.coordinates, fp);
}

PlayerRotationResult ground_rotate_attribute(PlayerGroundPhysics &owners, fidelity::Context &fp) {
    const auto runtime = rotation_runtime(owners);
    return rotate_player_attribute(owners.task, owners.world, owners.player, owners.parameters,
                                   player_rotation_constants(), runtime, owners.coordinates, fp);
}

PlayerAccelerationResult ground_calculate_acceleration(PlayerGroundPhysics &owners,
                                                       fidelity::Context &fp) {
    physics::GroundMotion motion{owners.task.orientation,
                                 owners.world.motion,
                                 owners.player.motion,
                                 owners.player.dotp,
                                 owners.player.attributes,
                                 owners.world.target_yaw,
                                 owners.world.source_field_34,
                                 owners.world.source_field_38,
                                 owners.world.friction_scale};
    physics::GroundEnvironment environment{owners.gravity, {}, &owners.coordinates, {}};
    environment.query_input = [&owners, &environment](fidelity::Context &context) {
        std::int32_t angle = 0;
        float magnitude = 0;
        const auto result =
            get_player_input(input_task_view(owners.task), owners.input, context, &angle,
                             &magnitude, owners.forced_angle);
        if (!result || !result.active)
            throw physics::UnavailableGroundOperation("get_player_input");
        if (*result.active && (result.outputs_written & 3) != 3)
            throw physics::UnavailableGroundOperation("get_player_input_outputs");
        const auto *contact = player_contact_direction(owners.player);
        if (!contact)
            throw physics::UnavailableGroundOperation("contact_direction");
        environment.contact_direction = *contact;
        return physics::GroundInput{angle, magnitude, *result.active};
    };
    AccelerationServices services(owners, fp);
    ServicesScope scope(&services);
    try {
        physics::calculate_ground_acceleration(motion, owners.parameters, environment, fp);
        return {};
    } catch (const physics::UnavailableGroundOperation &) {
        PlayerAccelerationResult result;
        result.failure = PlayerAccelerationFailure::missing_callee;
        return result;
    }
}
} // namespace sadx
