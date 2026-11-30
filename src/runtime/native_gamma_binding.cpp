#include "runtime/native_player_system.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_underwater_binding.hpp"
#include "runtime/object_draw_context.hpp"
#include "engine/collision_component.hpp"
#include "player/selection_player_queries.hpp"
#include "player/player_input.hpp"
#include "player/player_rotation.hpp"
#include "player/player_movement.hpp"
#include "player/player_physics_constants.hpp"
#include "player/player_position.hpp"
#include "player/player_scene_position_composition.hpp"
#include "player/player_ground_physics.hpp"
#include "player/sonic_player_internal.hpp"
#include "runtime/native_sonic_fields.hpp"
#include "player/player_task.hpp"
#include "player/player_vertex_weld.hpp"
#include "player/gamma_input_buffer.hpp"
#include "player/gamma_laser_mode.hpp"
#include "player/gamma_selection_modes.hpp"
#include "player/gamma_action_state.hpp"
#include "player/gamma_fan.hpp"
#include "player/gamma_target_effects.hpp"
#include "player/gamma_gun_effects.hpp"
#include "player/gamma_shadow.hpp"
#include "player/gamma_ground_tail.hpp"
#include "player/event_actions.hpp"
#include "game/game_mode.hpp"
#include <cstring>
#include <stdexcept>

namespace sadx::gamma_selection {
namespace {
[[noreturn]] void missing(const char *boundary) {
    throw flow::UnrecoveredGameFlowCall(boundary);
}
TaskWorkArena &arena(Context &context) {
    const auto owner = context.scheduler.work_arena();
    if (!owner) missing("native_gamma_task_arena");
    return *owner;
}
native::GammaActorAssets &assets(Context &context) {
    if (!context.players.gamma_assets) missing("native_gamma_actor_assets");
    return *context.players.gamma_assets;
}
PlayerPhysicsState &physics(const Player &player) {
    if (!player || !player->physics) missing("native_gamma_player_physics");
    return *player->physics;
}
// NOTSA: per-consumption access follows the actual primary allocation reference.
std::shared_ptr<collision_component::Work> collision(Context &context,
                                                     const TaskWorkHandle &primary_work) {
    auto component = collision_component::component(arena(context), primary_work);
    if (!component) missing("native_gamma_null_collision_component");
    return component;
}
// NOTSA: borrows the live mutable info record without a cached numeric copy.
collision_component::Info &collision_info(Context &context, const TaskWorkHandle &primary_work,
                                          unsigned record) {
    auto component = collision(context, primary_work);
    if (record >= component->info_count || record >= component->info.size())
        missing("native_gamma_collision_info_record");
    return component->info[record];
}
constexpr unsigned kMotionPlayerField = 0, kCollisionField = 56, kFreeWorkField = 124;
// NOTSA: the E102WK sixteen-word input history shared with update_laser_targets.
constexpr unsigned kLaserHistory = 0x1f4;
} // namespace
State &state(Context &context) { return context.players.gamma; }
CurrentView current(Context &context) {
    return {context.players.current.primary, context.players.current.player};
}
Primary primary(Context &context, const TaskWorkHandle &work) {
    if (work != context.task->primary_work) missing("native_gamma_primary_identity");
    return player_initialization::bind_primary_view(context.task);
}
Player player_for_motion(Context &context, const TaskWorkHandle &motion) {
    const auto reference = arena(context).reference(motion, kMotionPlayerField);
    if (!reference) missing("native_gamma_motion_player_reference");
    if (!reference.work) return {};
    const auto found = context.players.registry.allocations.find(reference.work.get());
    if (found == context.players.registry.allocations.end())
        missing("native_gamma_player_allocation_identity");
    return found->second;
}
TaskWorkHandle player_allocation(Context &, const Player &player) {
    return player ? player->allocation : TaskWorkHandle{};
}
TaskWorkHandle extra_work(Context &context, const Player &player) {
    if (!player) missing("native_gamma_null_player_free_work");
    const auto reference = arena(context).reference(player->allocation, kFreeWorkField);
    if (!reference) missing("native_gamma_player_free_work_reference");
    return reference.work;
}
void store_extra_work(Context &context, const Player &player, const TaskWorkHandle &work) {
    if (!player || !arena(context).set_reference(player->allocation, kFreeWorkField, work))
        missing("native_gamma_player_free_work_store");
}
ExtraView extra(Context &context, const TaskWorkHandle &allocation) {
    if (!allocation || allocation->released()) missing("native_gamma_null_E102WK");
    for (auto &work : context.players.gamma_work)
        if (work.allocation == allocation)
            return {work.laser_mode, work.general_timer, work.ground_y, work.ground_distance,
                    work.ground_attributes, work.walk_distance};
    missing("native_gamma_E102WK_allocation_identity");
}
std::uint16_t &player_timer(Context &, const Player &player) {
    // The source field is the unsigned view of playerwk.wtimer.
    return player_initialization::bind_initialized_player(player).timer;
}
std::uint16_t &player_flags(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).flags;
}
std::uint16_t &requested_animation(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).requested_animation;
}
std::uint16_t &current_animation(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).current_animation;
}
float &eyes_height(Context &, const Player &player) {
    if (!player) missing("native_gamma_player_parameters");
    return player->parameters.eyes_height;
}
float player_height(Context &, const Player &player) {
    if (!player) missing("native_gamma_player_parameters");
    return player->parameters.height;
}
float forward_speed(Context &, const Player &player) { return physics(player).motion.speed.x; }
float vertical_speed(Context &context, const TaskWorkHandle &motion) {
    if (motion != context.task->motion_work) missing("native_gamma_motion_identity");
    return player_initialization::bind_existing_motion(context.task)->motion.speed.y;
}
bool has_held_task(Context &, const Player &player) {
    return bool(player_initialization::bind_initialized_player(player).held_task);
}
bool has_collision(Context &context, const TaskWorkHandle &primary_work) {
    const auto reference = arena(context).reference(primary_work, kCollisionField);
    if (!reference) missing("native_gamma_collision_reference");
    return bool(reference.work);
}
std::uint8_t &collision_damage(Context &context, const TaskWorkHandle &primary_work,
                               unsigned record) {
    return collision_info(context, primary_work, record).damage;
}
std::uint32_t &collision_attributes(Context &context, const TaskWorkHandle &primary_work,
                                    unsigned record) {
    return collision_info(context, primary_work, record).attributes;
}
float &collision_first_extent(Context &context, const TaskWorkHandle &primary_work) {
    return collision_info(context, primary_work, 0).a;
}
std::int32_t floor_angle(Context &context, const TaskWorkHandle &primary_work, unsigned axis) {
    const auto task = collision(context, primary_work)->task.lock();
    if (!task) missing("native_gamma_collision_task_backlink");
    return player_initialization::bind_primary_view(task).rotation.at(axis);
}
SceneMaterial &material(Context &context, unsigned table_row, unsigned material_row) {
    // E102 reads its material-pointer table directly, independently of objects.
    for (const auto &row : assets(context).materials) {
        if (row.table_row != table_row || row.material_index != material_row)
            continue;
        if (!row.materials) missing("native_gamma_shared_material_binding");
        return context.scene.materials.material(row.materials, row.record_index);
    }
    missing("native_gamma_shared_material_binding");
}
ColorPointer line_colors(Context &context) { return assets(context).line_colors.data(); }
TaskCallback display_callback(Context &context) {
    if (!context.display) missing("native_gamma_display_callback");
    return context.display;
}
TaskCallback destructor_callback(Context &context) {
    if (!context.destructor) missing("native_gamma_destructor_callback");
    return context.destructor;
}
fidelity::ExactFloat exact(Context &context, float value) { return {context.rendering.arithmetic(), value}; }
void initialize_player(Context &context, std::int32_t index, const TaskHandle &task) {
    player_initialization::NativeAccess access(assets(context).parameters,
                                              context.bootstrap.event_work, context.auxiliary);
    Player record;
    player_initialization::initialize(index, task,
        player_initialization::bind_existing_motion(task), context.scheduler,
        context.players.registry, access, context.rendering.arithmetic(), record);
}
void bind_animation_table(Context &context, const Player &player) {
    const auto &table = assets(context).animation_table;
    if (!table || table->records.size() != 91) missing("native_gamma_complete_animation_table");
    player_initialization::bind_initialized_player(player).animation_table = table;
}
void bind_weld_table(Context &context, const Player &player) {
    if (context.players.gamma_weld.rows.size() != 5)
        missing("native_gamma_imported_weld_table");
    player_initialization::bind_initialized_player(player).join_table = &context.players.gamma_weld;
}
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t) {
    missing("native_gamma_unrecovered_mode");
}
// NOTSA: the six shared physics leaves of GammaMain's mode-one body, in source
// order. Each leaf keeps its own native owner boundary so an incomplete leaf
// names the exact fact it is missing instead of running a partial body.
namespace {
// NOTSA: the Sonic ground-input template consumes this adapter; every value is
// a borrow of the Gamma task/player/motion/display owners, never a copy.
class GroundAdapter {
  public:
    using Site = sonic::Site;
    using Operation = sonic::Operation;
    struct Reply {
        std::optional<std::uint32_t> value;
    };
    using Result = Reply;
    GroundAdapter(Context &context, Primary, const TaskWorkHandle &, const Player &player)
        : context(context), record(player) {
        if (!context.task || !context.task->primary_state) missing("native_gamma_ground_primary");
        if (!record || !record->physics) missing("native_gamma_ground_player");
        if (!record->motion) missing("native_gamma_ground_motion");
        if (!context.input_runtime) missing("native_gamma_ground_input_runtime");
        const auto &gravity = context.bootstrap.gravity;
        gravity_value = NinjaVector{gravity[0], gravity[1], gravity[2]};
    }
    struct Scope {
        ~Scope() {}
    };
    Scope capture_motion() { return {}; }
    Result done(std::optional<std::uint32_t> value = {}) { return {value}; }
    PlayerTaskState &task() { return *context.task->primary_state; }
    PlayerMotionState &world() { return *record->motion; }
    PlayerOrientation &orientation() { return task().orientation; }
    Player require_player(Site) {
        if (!record || !record->physics) missing("native_gamma_ground_player");
        return record;
    }
    Player player_unchecked() { return record; }
    void require_task(Site) { (void)task(); }
    void require_world(Site) { (void)world(); }
    void require_motion(Site, Operation = Operation::SetMotion) { (void)world(); }
    void require_speed_frame(Site site) {
        require_task(site);
        require_world(site);
    }
    void require_dispatch_frame(Site site) { require_speed_frame(site); }
    std::uint8_t index() { return task().player_index; }
    NinjaVector &speed(const Player &value) {
        if (!value || !value->physics) missing("native_gamma_ground_player");
        return value->physics->motion.speed;
    }
    NinjaVector &world_speed() { return world().motion.speed; }
    std::uint32_t attributes(const Player &value) {
        if (!value || !value->physics) missing("native_gamma_ground_player");
        return value->physics->attributes;
    }
    std::uint32_t attributes(const Player &value, Site) { return attributes(value); }
    std::uint32_t prior_attributes(const Player &value) {
        if (!value || !value->physics || !value->physics->prior_attributes)
            missing("native_gamma_ground_prior_attributes");
        return *value->physics->prior_attributes;
    }
    std::uint32_t prior_attributes(const Player &value, Site) {
        return prior_attributes(value);
    }
    const NinjaVector &floor_normal(const Player &value, Site) {
        if (!value || !value->physics || !value->physics->floor_normal)
            missing("native_gamma_ground_floor_normal");
        return *value->physics->floor_normal;
    }
    const NinjaVector &world_gravity(Site) { return gravity_value; }
    std::int32_t &target_yaw() { return world().target_yaw; }
    std::int32_t world_angle(unsigned axis, Site) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle) missing(axis == 0 ? "native_gamma_ground_angle_x"
                                      : "native_gamma_ground_angle_z");
        return *angle;
    }
    void world_angle(unsigned axis, std::int32_t value) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle) missing(axis == 0 ? "native_gamma_ground_angle_x"
                                      : "native_gamma_ground_angle_z");
        *angle = value;
    }
    void alignment(const Player &value, float alignment) {
        if (!value || !value->physics) missing("native_gamma_ground_player");
        value->physics->dotp = alignment;
    }
    PlayerParameters &parameters(const Player &value, Site) {
        if (!value) missing("native_gamma_ground_parameters");
        return value->parameters;
    }
    PlayerCoordinates &coordinates() { return context.rendering.player_coordinates(); }
    auto &fp() { return context.rendering.arithmetic(); }
    struct Input {
        bool active = false;
        bool angle_written = false;
        std::int32_t angle = 0;
    };
    Input input(Site) {
        std::int32_t angle = 0;
        const auto result = get_player_input(input_task_view(task()), *context.input_runtime, fp(),
                                             &angle, nullptr, {});
        if (!result || !result.active) missing("native_gamma_ground_input");
        return {*result.active, (result.outputs_written & 1) != 0, angle};
    }
    void require_angle(const Input &value, Site) {
        if (!value.angle_written) missing("native_gamma_ground_input_angle");
    }
    std::array<std::int16_t, 2> raw_axes(Site) {
        missing("native_gamma_ground_raw_axes");
    }
    std::array<std::int32_t, 2> camera_angles(Site) {
        missing("native_gamma_ground_camera_angles");
    }
    const CoordinateAxisConstants &axis() { return player_coordinate_axis_constants(); }
    double surface_angle_units() { return player_position_constants().angle_units; }
    double surface_positive_factor() { return player_position_constants().positive_factor; }
    std::int32_t project_angle(NinjaVector first, NinjaVector second, const NinjaVector &normal,
                               Site) {
        const auto result = projection_vector_angle(
            first, second, &normal, player_coordinate_axis_constants(),
            player_projection_angle_constants(), player_inverse_math(), fp());
        if (!result) missing("native_gamma_ground_projection");
        return *result.angle;
    }
    void coordinate_result(const CoordinateResult &result, Site) {
        if (!result) missing("native_gamma_ground_coordinate");
    }
    void world_to_player(NinjaVector &vector, Site site) {
        coordinate_result(coordinates().world_to_player(orientation(), vector, fp()), site);
    }
    void task_to_world(NinjaVector &vector, Site site) {
        coordinate_result(coordinates().task_to_world(&orientation(), vector, fp()), site);
    }
    NormalAngles floor_angles(const NinjaVector &normal, Site) {
        const auto result = floor_normal_angles(normal, player_floor_angle_constants(),
                                                player_inverse_math(), fp());
        if (!result.angles || result.failure != CrtAsinFailure::none)
            missing("native_gamma_ground_floor_angles");
        return *result.angles;
    }
    void reset_ground_direction(const Player &, Site) {
        missing("native_gamma_ground_reset_direction");
    }
    void passive_rotation(const Player &, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_passive(owners, fp()))
            missing("native_gamma_ground_passive_rotation");
    }
    void blended_rotation(const Player &, std::int32_t target, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_blended(owners, target, fp()))
            missing("native_gamma_ground_blended_rotation");
    }
    void regular_rotation(const Player &, std::int32_t target, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_regular(owners, target, fp()))
            missing("native_gamma_ground_regular_rotation");
    }

  private:
    PlayerGroundPhysics physics_owners() {
        return PlayerGroundPhysics{task(),
                                   world(),
                                   *record->physics,
                                   record->parameters,
                                   coordinates(),
                                   *context.input_runtime,
                                   gravity_value,
                                   ForcedInputAngleConversion{}};
    }
    Context &context;
    Player record;
    NinjaVector gravity_value{};
};
// NOTSA: PGetRotation via the shared ground-input template.
void ground_rotation(Context &context, Primary primary, const TaskWorkHandle &motion,
                     const Player &player) {
    GroundAdapter adapter(context, primary, motion, player);
    (void)sonic::detail::ground_input(adapter);
}
// NOTSA: PGetAcceleration over the shared rotation owners.
void ground_acceleration(Context &context, Primary primary, const TaskWorkHandle &motion,
                         const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime)
        missing("native_gamma_ground_acceleration_owner");
    PlayerGroundPhysics owners{*context.task->primary_state,
                               *player->motion,
                               *player->physics,
                               player->parameters,
                               context.rendering.player_coordinates(),
                               *context.input_runtime,
                               NinjaVector{context.bootstrap.gravity[0],
                                           context.bootstrap.gravity[1],
                                           context.bootstrap.gravity[2]},
                               {}};
    if (!ground_calculate_acceleration(owners, context.rendering.arithmetic()))
        missing("native_gamma_ground_acceleration");
    (void)primary;
    (void)motion;
}
// NOTSA: PGetSpeed over the shared movement owner.
void ground_speed(Context &context, Primary primary, const TaskWorkHandle &motion,
                  const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime)
        missing("native_gamma_ground_speed_owner");
    const auto result = run_player_movement(
        *context.task->primary_state, *context.input_runtime, player->motion->motion,
        *player->physics, player->parameters, context.rendering.player_coordinates(),
        player_floor_angle_constants(), player_inverse_math(),
        context.rendering.arithmetic());
    if (!result) missing("native_gamma_ground_speed");
    (void)primary;
    (void)motion;
}
// NOTSA: PSetPosition over the live collision component and the empty preview
// landscape. The ordinary/alternate scene pass runs the recovered empty-land
// path; contact response stays a named seam in the dispatcher.
void ground_position(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.task->primary_state)
        missing("native_gamma_ground_position_owner");
    PlayerTaskState &task = *context.task->primary_state;
    PlayerPhysicsState &physics = *player->physics;
    PlayerMotionState &world = *player->motion;

    // The source taskwk+0x38 collision work, borrowed through the canonical
    // primary allocation. Only the fields PSetPosition reads on the reached
    // path are mapped; hit links stay explicit null when the source has none.
    auto component = collision_component::component(arena(context), context.task->primary_work);
    if (!component) missing("native_gamma_ground_position_collision");
    PlayerPositionCollisionScene scene;
    scene.task_collision = PositionResourceRef{std::size_t{0}};
    PositionCollisionWork own;
    own.flags = component->flags;
    own.hit_count = component->hit_count;
    own.my_info_index = component->own_number;
    own.info_count = component->info_count;
    own.info = PositionResourceRef{std::size_t{0}};
    if (component->other.lock()) {
        // A live hit reference still resolves through the same work table.
        own.hit_work = PositionResourceRef{std::size_t{1}};
        auto &other = *component->other.lock();
        PositionCollisionWork hit;
        hit.flags = other.flags;
        hit.hit_count = other.hit_count;
        hit.my_info_index = other.own_number;
        hit.info_count = other.info_count;
        scene.works[1] = hit;
    }
    scene.works[0] = own;
    PositionInfoTable table;
    for (std::size_t index = 0; index < component->info.size(); ++index) {
        const auto &source = component->info[index];
        PositionCollisionInfo info;
        info.form = static_cast<std::uint8_t>(source.form);
        info.push = source.push;
        info.damage = source.damage;
        info.attributes = source.attributes;
        info.a = source.a;
        info.center = source.center;
        info.c = source.c;
        info.angle_y = source.angles[1];
        table.records[static_cast<std::int16_t>(index)] = info;
    }
    scene.info_tables[0] = std::move(table);

    // CharacterSelect has no loaded stage land table: the source count is zero
    // and the mesh-group head is an observed null, not an unknown owner.
    PlayerSceneLandscape landscape;
    landscape.dynamic_count = 0;
    landscape.static_enabled = 0;
    landscape.mesh_groups = SceneResourceReference{};
    landscape.candidate_count = 0;

    auto &coordinates = context.rendering.player_coordinates();
    auto &fp = context.rendering.arithmetic();
    NativeScenePositionOwners owners;
    owners.task = &task;
    owners.world = &world;
    owners.player = &physics;
    owners.parameters = &player->parameters;
    owners.landscape = &landscape;
    owners.coordinates = &coordinates;
    owners.fp = &fp;
    owners.special_surface = &context.bootstrap.special_surface;
    owners.gravity = NinjaVector{context.bootstrap.gravity[0], context.bootstrap.gravity[1],
                                 context.bootstrap.gravity[2]};
    owners.initializer = &player_contact_initializer_constants();
    owners.rotation = &player_rotation_constants();
    owners.parameter_defaults = &player_contact_parameter_defaults();
    owners.attribute_constants = &player_contact_attribute_constants();
    owners.broadphase_constants = &player_scene_broadphase_constants();

    const char *seam = nullptr;
    const auto collide = [&owners, &seam](bool alternate, PlayerTaskState &caller_task,
                                          PlayerMotionState *caller_world,
                                          PlayerPhysicsState &caller_player,
                                          PlayerParameters &caller_parameters,
                                          PlayerCoordinates *caller_coordinates, auto &caller_fp) {
        NativeScenePositionOwners live = owners;
        live.task = &caller_task;
        live.world = caller_world;
        live.player = &caller_player;
        live.parameters = &caller_parameters;
        live.coordinates = caller_coordinates;
        live.fp = &caller_fp;
        const auto result = alternate ? position_player_in_scene_alternate(live)
                                      : position_player_in_scene(live);
        if (!result) {
            seam = result.seam;
            return PositionCollisionResult{PlayerPositionFailure::collision_owner_failed, {}, 0, {}};
        }
        return PositionCollisionResult{PlayerPositionFailure::none, result.outcome, 0, {}};
    };
    PlayerPositionCallees callees;
    callees.ordinary_collision = [&collide](PlayerTaskState &t, PlayerMotionState *m,
                                            PlayerPhysicsState &p, PlayerParameters &params,
                                            PlayerPositionCollisionScene &, PlayerCoordinates *c,
                                            auto &f) {
        return collide(false, t, m, p, params, c, f);
    };
    callees.alternate_collision = [&collide](PlayerTaskState &t, PlayerMotionState *m,
                                             PlayerPhysicsState &p, PlayerParameters &params,
                                             PlayerPositionCollisionScene &, PlayerCoordinates *c,
                                             auto &f) {
        return collide(true, t, m, p, params, c, f);
    };

    const PlayerPositionRuntime runtime{context.stage, context.act, player_inverse_math()};
    const auto result = set_player_position(task, &world, physics, player->parameters, scene,
                                            player_position_constants(), player_rotation_constants(),
                                            runtime, callees, &coordinates, fp);
    if (!result) missing(seam ? seam : "native_gamma_ground_position");
    if (!result.outcome) missing("native_gamma_ground_position_outcome");
}
// NOTSA: PResetPosition via the shared copy-local-speed template.
void ground_reset_position(Context &context, Primary primary, const TaskWorkHandle &motion,
                           const Player &player) {
    GroundAdapter adapter(context, primary, motion, player);
    (void)sonic::detail::copy_local_speed(adapter);
}
// NOTSA: GammaMain mode-one tail over the shared ground-tail owner. The
// slope-alignment aim vector and the stand action callee stay named seams behind
// their unreached guards.
void ground_tail(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics) missing("native_gamma_ground_tail_owner");
    GammaGroundTailCallees callees;
    callees.cosine = [&context](std::int32_t angle) {
        return context.rendering.cosine(angle);
    };
    const NinjaVector gravity{context.bootstrap.gravity[0], context.bootstrap.gravity[1],
                              context.bootstrap.gravity[2]};
    auto &fp = context.rendering.arithmetic();
    switch (run_gamma_ground_tail(gravity, *player->physics, callees, fp)) {
    case GammaGroundTailResult::advanced:
        return;
    case GammaGroundTailResult::stand_action:
        missing("native_gamma_ground_tail_stand_action");
    case GammaGroundTailResult::slope_aim:
        missing("native_gamma_ground_tail_aim");
    }
}
} // namespace
void ground_mode(Context &context, Primary task, const TaskWorkHandle &motion, const Player &player) {
    ground_rotation(context, task, motion, player);
    ground_acceleration(context, task, motion, player);
    ground_speed(context, task, motion, player);
    ground_position(context, task, motion, player);
    ground_reset_position(context, task, motion, player);
    ground_tail(context, task, motion, player);
}
std::int32_t event_cancel(Context &context) {
    return selection_player_queries::event_cancel(context.bootstrap.cutscene_task);
}
std::uint8_t is_time_zero(Context &context) {
    return selection_player_queries::is_time_zero(context.bootstrap.frames,
        context.bootstrap.seconds, context.bootstrap.minutes);
}
std::int16_t stage(Context &context) { return context.stage; }
std::uint16_t act(Context &context) { return context.act; }
// NOTSA: native CCL_Init boundary; source seam declared in the Gamma core.
void initialize_collision(Context &context, const TaskHandle &task, unsigned records,
                           std::uint8_t id) {
    auto primary = player_initialization::bind_primary_view(task);
    // Gamma ignores the source return. A failed allocation remains null and
    // faults at the subsequent first-extent access; do not turn failure into success.
    (void)collision_component::initialize(arena(context), task, primary.status,
        assets(context).collision_info, static_cast<std::int32_t>(records), id,
        context.rendering.arithmetic());
}
TaskWorkHandle allocate_zero(Context &context, unsigned count, unsigned bytes) {
    constexpr unsigned kWordAlignmentMask = 3;
    const auto extent = ((bytes + kWordAlignmentMask) & ~kWordAlignmentMask) * count;
    auto allocation = arena(context).allocate(extent);
    if (!allocation) return {};
    if (!arena(context).fill(allocation.work, 0, 0, extent))
        missing("native_gamma_CAlloc_zero_fill");
    constexpr unsigned kExtraWorkBytes = 580;
    if (count == 1 && bytes == kExtraWorkBytes)
        context.players.gamma_work.push_back({allocation.work, 0, 0, 0, 0, 0, 0, {}, {}});
    return allocation.work;
}
// NOTSA: native boundary for GammaUpdateLaserMode; source seam declared in the Gamma core.
void update_laser_mode(Context &context, const TaskWorkHandle &work, std::uint8_t index,
                       bool mode_three) {
    if (!work || work->released()) missing("native_gamma_null_E102WK_laser_mode");
    if (!context.normalized_input) missing("native_gamma_normalized_input_owner");
    if (index >= context.normalized_input->size())
        missing("native_gamma_normalized_input_slot");
    struct Access final : gamma_laser_mode::Services {
        Context &context;
        const TaskWorkHandle &work;
        Access(Context &context, const TaskWorkHandle &work) : context(context), work(work) {}
        std::uint32_t read_slot(unsigned slot) override {
            std::uint32_t bits;
            if (!arena(context).read(work, kLaserHistory + 4 * slot, &bits, sizeof(bits)))
                missing("native_gamma_laser_history_read");
            return bits;
        }
        void write_slot(unsigned slot, std::uint32_t bits) override {
            if (!arena(context).write(work, kLaserHistory + 4 * slot, &bits, sizeof(bits)))
                missing("native_gamma_laser_history_store");
        }
        std::array<std::uint32_t, 2> current_input(std::int32_t player) override {
            std::array<std::uint32_t, 2> pair{};
            std::memcpy(pair.data(), &(*context.normalized_input)[static_cast<unsigned>(player)],
                        sizeof(pair));
            return pair;
        }
        void store_delayed_input(std::int32_t player, std::uint32_t angle_bits,
                                 std::uint32_t magnitude_bits) override {
            const std::array<std::uint32_t, 2> pair{angle_bits, magnitude_bits};
            std::memcpy(&(*context.normalized_input)[static_cast<unsigned>(player)], pair.data(),
                        sizeof(pair));
        }
    } access(context, work);
    gamma_laser_mode::update(access, index, mode_three);
}
// NOTSA: native boundary for CheckEditMode; source seam declared in the Gamma core.
std::int32_t check_edit_mode(Context &context) {
    if (!context.editor_state)
        missing("native_gamma_check_edit_mode");
    return editor::check_mode(*context.editor_state);
}
// NOTSA: the source task wait timer at taskwk+6.
std::uint16_t &wait_timer(Context &context) {
    try {
        return player_initialization::bind_wait_timer(context.task);
    } catch (const player_initialization::Error &) {
        missing("native_gamma_wait_timer");
    }
}
// NOTSA: the Chao-garden entry branch and its per-player garden store. It is
// only reached inside the four garden stages in the idle preview.
void chao_setup(Context &, const TaskWorkHandle &, const Player &, std::uint8_t) {
    missing("native_gamma_chao_setup");
}
// NOTSA: GammaCheckDamage. Returns zero when the player is absent, the
// task hurt bit and the player attribute 0x10000 are both clear, or the mode is
// MD_E102_CART; otherwise the damage transition body is unrecovered.
bool check_damage(Context &, Primary task, const TaskWorkHandle &, const Player &player) {
    constexpr std::uint16_t kHurt = 4;
    constexpr std::uint32_t kDamageAttribute = 0x10000;
    constexpr std::uint8_t kCartMode = 0x35; // MD_E102_CART
    if (!player)
        return false;
    if ((task.status & kHurt) == 0 && (physics(player).attributes & kDamageAttribute) == 0)
        return false;
    if (task.mode == kCartMode)
        return false;
    missing("native_gamma_check_damage");
}
// NOTSA: GammaHurtReaction. The visible guard repeats the caller's
// 0x800 hurt-reaction test; the snap and pending-object body is unrecovered.
void hurt_reaction(Context &, Primary task, const TaskWorkHandle &, const Player &) {
    constexpr std::uint16_t kHurtReactionStatus = 0x800;
    if ((task.status & kHurtReactionStatus) == 0)
        return;
    missing("native_gamma_hurt_reaction");
}
// Source seam owned by the Big core's identical DamegeRingScatter declaration.
void scatter_rings(Context &, std::uint8_t) { missing("native_gamma_scatter_rings"); }
// NOTSA: GammaCheckNextAction. The recovered shared event-action shape
// guards on the idle move mode, an active path link and the kNextAction flag.
// The preview has an idle event work, so its first reached branch returns zero.
bool check_next_action(Context &context, Primary task, const TaskWorkHandle &,
                       const Player &player) {
    constexpr std::uint16_t kNextAction = 0x1000;
    constexpr std::uint16_t kEventRetainedFlags = 0xdbff; // byte taskwk+5 & 0xdb
    constexpr std::uint8_t kEventMode = 0x3b;             // MD_E102_EVENT
    constexpr std::int8_t kFirstSubmode = 1, kLastSubmode = 50;
    auto &memory = arena(context);
    const auto primary_work = context.task->primary_work;
    std::uint8_t move = 0;
    try {
        move = event_actions::move_mode(memory, primary_work);
    } catch (...) {
        missing("native_gamma_check_next_action_event_mode");
    }
    if (move != 0)
        missing("native_gamma_check_next_action_event_move");
    bool path = false;
    try {
        path = event_actions::has_path(memory, primary_work);
    } catch (...) {
        missing("native_gamma_check_next_action_event_path");
    }
    if (path) {
        task.status = static_cast<std::uint16_t>(task.status & kEventRetainedFlags);
        task.mode = kEventMode;
        return true;
    }
    if ((task.status & kNextAction) == 0)
        return false;
    if (!context.task || !context.task->primary_state)
        missing("native_gamma_check_next_action_submode_state");
    const auto stored = player_initialization::secondary_mode(*context.task->primary_state);
    if (!stored)
        missing("native_gamma_check_next_action_submode_state");
    const auto submode = static_cast<std::int8_t>(*stored);
    // The source subtracts one and rejects anything outside the 50-entry table.
    if (submode < kFirstSubmode || submode > kLastSubmode)
        return false;
    // The source's sub-mode byte table maps each 1..50 value to one of fourteen
    // jump entries. Only the shared PLON entry and the no-op entry are recovered.
    switch (submode) {
    case 9:
    case 10:
    case 12:
    case 13: {
        // Source PLON entry: store MD_E102_PLON, request zero, carry the motion
        // aim angles into the task pitch/roll, clear both speed owners and drop
        // the next-action status bits. The selection preview injects sub-mode 12.
        if (!player || !player->motion)
            missing("native_gamma_check_next_action_motion");
        auto &motion = *player->motion;
        if (!motion.aim_pitch || !motion.aim_roll)
            missing("native_gamma_check_next_action_motion_angles");
        task.mode = static_cast<std::uint8_t>(Mode::Plon);
        requested_animation(context, player) = 0;
        task.rotation[0] = *motion.aim_pitch;
        task.rotation[2] = *motion.aim_roll;
        clear_speed(&motion.motion, &physics(player).motion);
        task.status = static_cast<std::uint16_t>(task.status & kEventRetainedFlags);
        return true;
    }
    // The sub-modes in the source's no-op entry return zero without a store.
    case 5:
    case 14:
    case 16:
    case 17:
    case 20:
    case 21:
    case 22:
    case 23:
    case 27:
    case 28:
    case 29:
    case 30:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
    case 48:
    case 49:
        return false;
    default:
        missing("native_gamma_check_next_action_submode");
    }
}
// NOTSA: GammaCheckFall. The first guard returns zero when either low
// status bit is set; the preview leaves the grounded bit set.
bool check_fall(Context &, Primary task, const TaskWorkHandle &, const Player &) {
    if ((task.status & 3) != 0)
        return false;
    missing("native_gamma_check_fall");
}
// NOTSA: GammaCheckJump. JumpAllowed returns zero under the control-lock
// bit or when the player's held word has no JumpButtons bit; the preview holds
// no button and never sets the lock.
bool check_jump(Context &context, Primary task, const Player &) {
    constexpr std::uint16_t kDisableControl = 0x4000;
    constexpr std::uint32_t kJumpButtons = 0x4; // JumpButtons global
    if ((task.status & kDisableControl) != 0)
        return false;
    if (!context.controller)
        missing("native_gamma_check_jump_controller");
    if ((context.controller(task.player_index).held & kJumpButtons) == 0)
        return false;
    missing("native_gamma_check_jump");
}
// NOTSA: GammaCheckGrab. The first guard tests the per-player controller
// word against GrabButtons (0x402); the preview holds no grab button.
bool check_grab(Context &context, Primary task, const Player &) {
    constexpr std::uint32_t kGrabButtons = 0x402; // GrabButtons global
    if (!context.controller)
        missing("native_gamma_check_grab_controller");
    if ((context.controller(task.player_index).held & kGrabButtons) == 0)
        return false;
    missing("native_gamma_check_grab");
}
// NOTSA: the Chao-stage pickup/action pair returns zero outside
// the four garden stages before any other test; the body is unrecovered.
bool stage_pickup(Context &context, Primary, const TaskWorkHandle &, const Player &) {
    if (!is_level_chao_garden(context))
        return false;
    missing("native_gamma_stage_pickup");
}
bool stage_action(Context &context, Primary, const TaskWorkHandle &, const Player &,
                  std::uint32_t) {
    if (!is_level_chao_garden(context))
        return false;
    missing("native_gamma_stage_action");
}
// NOTSA: binds GetAnalog to the canonical recovered input owner. The source
// passes null angle and magnitude outputs, so only activity is returned.
bool analog_input(Context &context, Primary) {
    if (!context.task || !context.task->primary_state)
        missing("native_gamma_analog_primary");
    if (!context.input_runtime)
        missing("native_gamma_analog_input_runtime");
    const auto result = get_player_input(input_task_view(*context.task->primary_state),
                                         *context.input_runtime, context.rendering.arithmetic(),
                                         nullptr, nullptr, {});
    if (!result)
        missing("native_gamma_analog_input");
    return result.active.value_or(false);
}
// NOTSA: source slide gate after an inactive GetAnalog. It consumes the shared
// contact-direction accessor and the recovered njScalor owner.
bool slide_gate(Context &context, const Player &player) {
    if (!player || !player->physics) missing("native_gamma_slide_player");
    auto &physics = *player->physics;
    const auto *contact = player_contact_direction(physics);
    if (!contact) missing("native_gamma_slide_contact");
    constexpr float kSteepNormalY = 0.77f;
    if (exact(context, contact->y).compare(kSteepNormalY) != X87Comparison::less)
        return false;
    auto &fp = context.rendering.arithmetic();
    const auto length =
        fidelity::ExactFloat::retained(fp, rotation_vector_length(physics.motion.speed, fp));
    return length.compare(player->parameters.slide_speed) == X87Comparison::greater;
}
bool has_water_run_attribute(Context &, const Player &player) {
    if (!player || !player->physics) missing("native_gamma_water_run_player");
    constexpr std::uint32_t kWaterRunAttribute = 2;
    return (player->physics->attributes & kWaterRunAttribute) != 0;
}
// NOTSA: the E102WK sound flag gate; the recovered dsStop_num/dsPlay_oneshot
// composition stays a named seam until those lower owners land.
void cancel_water_run_effect(Context &context, const Player &player) {
    const auto work = extra_work(context, player);
    constexpr unsigned kWaterRunSoundFlag = 0x16;
    std::uint16_t flag = 0;
    if (!arena(context).read(work, kWaterRunSoundFlag, &flag, sizeof(flag)))
        missing("native_gamma_water_run_sound_flag");
    if ((flag & 1) == 0)
        return;
    missing("native_gamma_water_run_effect");
}
// NOTSA: native boundary for GammaUpdateActionState; source seam declared in the Gamma core.
void update_action_state(Context &context, Primary task, const Player &player) {
    if (!player || !player->physics)
        missing("native_gamma_action_state_player");
    const auto work = extra_work(context, player);
    auto typed = extra(context, work);
    auto &memory = arena(context);
    std::int8_t beam_num = 0;
    if (!memory.read(work, 5, &beam_num, sizeof(beam_num)))
        missing("native_gamma_action_state_beam_read");
    auto &requested_action =
        player_initialization::bind_initialized_player(player).requested_animation;
    gamma_action_state::SourceState source{
        typed.laser_mode, beam_num, static_cast<std::int16_t>(typed.general_timer)};
    gamma_action_state::TaskState action{task.mode, task.id, task.player_index};
    const auto &globals = state(context);
    gamma_action_state::Flags flags{globals.time_hud_enabled != 0, globals.time_zero != 0,
                                    globals.event_enabled != 0};
    struct Product final : gamma_action_state::Services {
        Context &context;
        explicit Product(Context &context) : context(context) {}
        std::int32_t event_cancel() override { return gamma_selection::event_cancel(context); }
        void kill_player(std::uint8_t) override {
            missing("native_gamma_action_state_kill_player");
        }
        void stop_task_sounds() override {
            missing("native_gamma_action_state_stop_task_sounds");
        }
        void play_time_over_sound(std::int32_t tone) override {
            if (!context.play_effect)
                missing("native_gamma_action_state_time_over_sound");
            context.play_effect(tone);
        }
    } services(context);
    (void)gamma_action_state::update(action, source, requested_action, flags, services);
    // The source stores E102WK+0; keep the arena byte equal to the typed mirror.
    const std::uint8_t laser_mode = typed.laser_mode;
    if (!memory.write(work, 0, &laser_mode, sizeof(laser_mode)))
        missing("native_gamma_action_state_laser_mode_store");
}
// NOTSA: native boundary for LoadCharTextures; source seam declared in the Gamma core.
void load_character_textures(Context &context, std::uint8_t character) {
    if (!context.texture_state || !context.texture_services)
        missing("native_gamma_character_texture_owner");
    regular_textures::load_character(character, context.character_textures,
                                    *context.texture_state, *context.texture_services);
}
// NOTSA: native boundary for GammaInitializeCursors; source seam declared in the Gamma core.
void initialize_cursors(Context &context, const TaskWorkHandle &allocation) {
    if (!allocation || allocation->released()) missing("native_gamma_null_E102WK_cursors");
    for (auto &work : context.players.gamma_work) {
        if (work.allocation == allocation) {
            gamma_cursors::initialize(work.cursor1, work.cursor2,
                                      context.players.gamma_cursor_templates, arena(context));
            return;
        }
    }
    missing("native_gamma_E102WK_cursor_allocation_identity");
}
// NOTSA: native boundary for GammaLoadSetupResource; source seam declared in the Gamma core.
void load_setup_resource(Context &context) {
    // Keep the source boundary explicit when an older imported pack lacks setup content.
    if (!context.players.gamma_setup_asset)
        missing("native_gamma_load_setup_resource");
    gamma_setup::load_resource(context.players.gamma_setup, context.sprites, arena(context));
}
// NOTSA: native boundary for CreateChildTask; source seam declared in the Gamma core.
void create_time_hud(Context &, unsigned, const TaskHandle &) {
    missing("native_gamma_create_time_hud");
}
// NOTSA: native boundary for GammaInitializeEffects; source seam declared in the Gamma core.
void initialize_effects(Context &context) {
    if (!context.players.gamma_effects_asset)
        missing("native_gamma_effects_import");
    // NOTSA: the source scheduler exists here; callbacks borrow this live FP owner.
    const auto existing = std::dynamic_pointer_cast<particles::Binding>(
        context.scheduler.callback_context(particles::update_task));
    if (existing) {
        if (&existing->arithmetic != &context.rendering.arithmetic())
            missing("native_particle_arithmetic_owner_conflict");
    } else if (!context.scheduler.register_callback_context(particles::update_task,
                   std::make_shared<particles::Binding>(context.rendering.arithmetic()))) {
        missing("native_particle_arithmetic_registration");
    }
    gamma_effects::initialize(context.players.gamma_effects, *context.players.gamma_effects_asset,
        context.scheduler, arena(context), context.rendering.arithmetic());
}
// NOTSA: native boundary for PSetMotion; source seam declared in the Gamma core.
void set_motion(Context &context, const Player &player) {
    if (!context.players.gamma_motion_assets)
        missing("native_gamma_set_motion");
    const auto result = native::update_gamma_motion({physics(player), player_allocation(context, player)},
        arena(context), *context.players.gamma_motion_assets, context.scene.objects,
        context.rendering.arithmetic());
    if (!result) {
        const auto boundary = "native_gamma_motion_phase_" +
            std::to_string(static_cast<unsigned>(result.phase)) + "_failure_" +
            std::to_string(static_cast<unsigned>(result.failure)) + ":" +
            result.unavailable_resource_reason;
        throw flow::UnrecoveredGameFlowCall(boundary.c_str());
    }
}
// NOTSA: native boundary for PJoinVertexes; source seam declared in the Gamma core.
void join_vertices(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    auto &join_mode = player_initialization::bind_join_vertex_mode(player);
    const auto mode = join_mode;
    auto &table = physics(player).animation_tail.join_table;
    if (!table)
        missing("native_gamma_weld_table_field");
    if (!*table)
        missing("native_gamma_weld_null_table");
    if (mode == 1) {
        if (!context.model_matrices)
            missing("native_gamma_join_vertices_model_matrices");
        if (!context.players.gamma_motion_assets)
            missing("native_gamma_join_vertices_motion_assets");
        if (!vertex_weld::run_active(**table, arena(context), context.scene, physics(player),
                                     *context.model_matrices, context.rendering.matrix_primitives(),
                                     context.players.gamma_motion_assets->resources(),
                                     context.players.weld_matrices,
                                     context.rendering.arithmetic()))
            missing("native_gamma_join_vertices_motion_source");
        return;
    }
    if (mode == 0) {
        vertex_weld::initialize(**table, arena(context), context.scene);
        join_mode = 1;
    } else {
        vertex_weld::restore(**table, arena(context), context.scene);
    }
}
// NOTSA: input_buf remains in the actual E102WK arena allocation. No typed
// mirror is introduced; later buffer producers must write this same storage.
void update_laser_targets(Context &context, const TaskWorkHandle &work, std::uint8_t index) {
    struct InputAccess final : gamma_input_buffer::Access {
        Context &context;
        const TaskWorkHandle &work;
        InputAccess(Context &context, const TaskWorkHandle &work) : context(context), work(work) {}
        std::int32_t buffered_angle() override {
            constexpr unsigned kLatestAngle = 556;
            std::int32_t value;
            if (!arena(context).read(work, kLatestAngle, &value, sizeof(value)))
                missing("native_gamma_buffered_input_angle");
            return value;
        }
        NativeAnalogInput &destination(std::int32_t player) {
            if (!context.normalized_input)
                missing("native_gamma_normalized_input_owner");
            if (player < 0 || static_cast<unsigned>(player) >= context.normalized_input->size())
                missing("native_gamma_normalized_input_slot");
            return (*context.normalized_input)[static_cast<unsigned>(player)];
        }
        void store_angle(std::int32_t player, std::int32_t angle) override {
            destination(player).angle = angle;
        }
        std::uint32_t buffered_stroke_bits() override {
            constexpr unsigned kLatestStroke = 560;
            std::uint32_t bits;
            if (!arena(context).read(work, kLatestStroke, &bits, sizeof(bits)))
                missing("native_gamma_buffered_input_stroke");
            return bits;
        }
        void store_stroke_bits(std::int32_t player, std::uint32_t bits) override {
            std::memcpy(&destination(player).magnitude, &bits, sizeof(bits));
        }
    } access(context, work);
    gamma_input_buffer::restore(access, index);
}
// NOTSA: native boundary for GetMMMatrix; source seam declared in the Gamma core.
void get_model_matrix(Context &context, unsigned node, NinjaMatrix &destination) {
    if (!context.model_matrices)
        missing("native_gamma_get_model_matrix");
    (void)model_matrices::get(*context.model_matrices, node, destination);
}
// NOTSA: native boundary for njRotateZ; source seam declared in the Gamma core.
void rotate_z(Context &context, NinjaMatrix &matrix, std::int32_t angle) {
    context.rendering.rotate_matrix_z(matrix, angle);
}
// NOTSA: the fan borrows the passed initialized player and existing extra allocation.
void update_fan(Context &context, Primary, const Player &player, const TaskWorkHandle &work) {
    struct FanAccess final : gamma_fan::Access {
        Context &context;
        const Player player;
        const TaskWorkHandle work;
        FanAccess(Context &context, const Player &player, const TaskWorkHandle &work)
            : context(context), player(player), work(work) {}
        float lateral_speed() override { return physics(player).motion.speed.z; }
        float forward_speed() override { return physics(player).motion.speed.x; }
        std::uint32_t phase() override {
            constexpr unsigned kFanPhase = 28;
            std::uint32_t value;
            if (!arena(context).read(work, kFanPhase, &value, sizeof(value)))
                missing("native_gamma_fan_phase_read");
            return value;
        }
        void store_phase(std::uint32_t value) override {
            constexpr unsigned kFanPhase = 28;
            if (!arena(context).write(work, kFanPhase, &value, sizeof(value)))
                missing("native_gamma_fan_phase_store");
        }
        fidelity::ExactFloat sine(std::int32_t angle) override {
            return fidelity::ExactFloat::retained(context.rendering.arithmetic(),
                                                  context.rendering.sine(angle));
        }
        void store_height(float value) override {
            constexpr unsigned kFanHeight = 24;
            if (!arena(context).write(work, kFanHeight, &value, sizeof(value)))
                missing("native_gamma_fan_height_store");
        }
        void store_tilt(std::int32_t value) override {
            constexpr unsigned kFanTilt = 40;
            if (!arena(context).write(work, kFanTilt, &value, sizeof(value)))
                missing("native_gamma_fan_tilt_store");
        }
    } access(context, player, work);
    gamma_fan::update(access, context.rendering.arithmetic());
}
// NOTSA: native boundary for E102Destruct; source seam declared in the Gamma core.
void destroy(Context &, const TaskHandle &) {
    missing("native_gamma_destroy");
}
void unrecovered_search_task(TaskScheduler &, const TaskHandle &) {
    throw flow::UnrecoveredGameFlowCall("native_gamma_search_task");
}
void unrecovered_aim_task(TaskScheduler &, const TaskHandle &) {
    throw flow::UnrecoveredGameFlowCall("native_gamma_aim_task");
}
template <class T> T load_work(TaskWorkArena &memory, const TaskWorkHandle &work, std::uint32_t at) {
    T value{};
    if (!memory.read(work, at, &value, sizeof(value)))
        missing("native_gamma_target_effects_read");
    return value;
}
template <class T>
void store_work(TaskWorkArena &memory, const TaskWorkHandle &work, std::uint32_t at, T value) {
    if (!memory.write(work, at, &value, sizeof(value)))
        missing("native_gamma_target_effects_store");
}
constexpr std::uint32_t kLockCombo = 0x0a;
constexpr std::uint32_t kShotCombo = 0x0c;
constexpr std::uint32_t kLaserTimer = 0x10;
constexpr std::uint32_t kLockTimer = 0x12;
constexpr std::uint32_t kPositionX = 0x34;
constexpr std::uint32_t kPositionY = 0x38;
constexpr std::uint32_t kPositionZ = 0x3c;
constexpr std::uint32_t kAimX = 0x40;
constexpr std::uint32_t kAimY = 0x44;
constexpr std::uint32_t kAimZ = 0x48;
constexpr std::uint32_t kDistance = 0x4c;
constexpr std::uint32_t kScope = 0x84;
constexpr std::uint32_t kAimPoseX = 0x20;
constexpr std::uint32_t kAimPoseY = 0x24;
constexpr std::uint32_t kAimPoseZ = 0x28;
constexpr std::uint32_t kAimYaw = 0x18;
constexpr std::uint32_t kAimPitch = 0x1c;
constexpr std::uint32_t kAimExtra = 0x10;
constexpr std::uint32_t kCharge = 0x70;
constexpr std::uint32_t kVariantWord = 0x80;
constexpr std::uint32_t kFade = 0x90;
constexpr std::int32_t kLockTone = 0x343;
constexpr std::uint32_t kEmptyGroundBits = 0xc9742400u;
constexpr std::uint8_t kLateShadowFlags = 6;
constexpr float kShadowSortBias = -27952.0f;
// NOTSA: native boundary for GammaUpdateTargetEffects; source seam declared in the Gamma core.
void update_target_effects(Context &context, Primary task, const Player &,
                           const TaskWorkHandle &allocation) {
    native::GammaExtraWork *owned = nullptr;
    for (auto &candidate : context.players.gamma_work)
        if (candidate.allocation == allocation)
            owned = &candidate;
    if (!owned)
        missing("native_gamma_E102WK_allocation_identity");
    auto &memory = arena(context);
    gamma_target_effects::LaserTarget target;
    target.mode = static_cast<gamma_target_effects::LaserMode>(
        static_cast<std::int8_t>(owned->laser_mode));
    target.gun_mode = static_cast<std::int8_t>(load_work<std::uint8_t>(memory, allocation, 1));
    target.lock_count = static_cast<std::int8_t>(load_work<std::uint8_t>(memory, allocation, 4));
    target.lock_combo = load_work<std::int16_t>(memory, allocation, kLockCombo);
    target.shot_combo = load_work<std::int16_t>(memory, allocation, kShotCombo);
    target.laser_timer = load_work<std::int16_t>(memory, allocation, kLaserTimer);
    target.lock_timer = load_work<std::int16_t>(memory, allocation, kLockTimer);
    target.position_x = load_work<float>(memory, allocation, kPositionX);
    target.position_y = load_work<float>(memory, allocation, kPositionY);
    target.position_z = load_work<float>(memory, allocation, kPositionZ);
    target.aim_x = load_work<float>(memory, allocation, kAimX);
    target.aim_y = load_work<float>(memory, allocation, kAimY);
    target.aim_z = load_work<float>(memory, allocation, kAimZ);
    target.distance = load_work<float>(memory, allocation, kDistance);
    target.scope = load_work<float>(memory, allocation, kScope);
    target.search = owned->search_task ? reinterpret_cast<std::uintptr_t>(owned->search_task.get()) : 0;
    struct Product final : gamma_target_effects::Services {
        Context &context;
        native::GammaExtraWork &owned;
        TaskWorkHandle block;
        std::uint8_t task_slot = 0;
        Product(Context &context, native::GammaExtraWork &owned) : context(context), owned(owned) {}
        Context::ControllerSample sample(std::uint8_t slot) {
            if (!context.controller)
                missing("native_gamma_target_effects_controller");
            return context.controller(slot);
        }
        std::uint8_t controller_slot() override { return task_slot; }
        std::uint32_t button_mask() override { return sample(task_slot).mask; }
        std::uint32_t held(std::uint8_t slot) override { return sample(slot).held; }
        std::uint32_t pressed(std::uint8_t slot) override { return sample(slot).pressed; }
        bool event_sounds_enabled() override { return state(context).event_enabled != 0; }
        std::uintptr_t create_search_task() override {
            const auto created = context.scheduler.create_element(0, 6, unrecovered_search_task);
            if (!created) {
                owned.search_task.reset();
                return 0;
            }
            owned.search_task = created.task;
            return reinterpret_cast<std::uintptr_t>(created.task.get());
        }
        std::uintptr_t allocate_search_block() override {
            block = allocate_zero(context, 1, 16);
            return block ? reinterpret_cast<std::uintptr_t>(block.get()) : 0;
        }
        void attach_search_block(std::uintptr_t, std::uintptr_t) override {
            if (!owned.search_task || !block)
                missing("native_gamma_target_effects_search_link");
            owned.search_task->auxiliary_work = block;
            if (!context.task || !context.task->primary_work)
                missing("native_gamma_target_effects_task_work");
            if (!arena(context).set_reference(block, 4, context.task->primary_work) ||
                !arena(context).set_reference(block, 8, owned.allocation))
                missing("native_gamma_target_effects_search_link");
        }
        void destroy_task(std::uintptr_t id) override {
            const auto task = id == reinterpret_cast<std::uintptr_t>(owned.search_task.get())
                                  ? owned.search_task
                              : id == reinterpret_cast<std::uintptr_t>(owned.aim_task.get())
                                  ? owned.aim_task
                                  : TaskHandle{};
            (void)context.scheduler.destroy_task(task);
        }
        void play_lock_sound() override {
            if (!context.play_effect)
                missing("native_gamma_target_effects_lock_sound");
            context.play_effect(kLockTone);
        }
        void stop_lock_sound() override { missing("native_gamma_stop_lock_sound"); }
        std::uintptr_t create_aim_task() override {
            const auto created = context.scheduler.create_element(2, 2, unrecovered_aim_task);
            if (!created || !created.task->primary_work) {
                owned.aim_task.reset();
                return 0;
            }
            owned.aim_task = created.task;
            return reinterpret_cast<std::uintptr_t>(created.task.get());
        }
        void store_aim(std::uintptr_t, const gamma_target_effects::AimPose &pose) override {
            if (!owned.aim_task || !owned.aim_task->primary_work)
                missing("native_gamma_target_effects_aim");
            const auto work = owned.aim_task->primary_work;
            auto &memory = arena(context);
            store_work(memory, work, kAimPoseX, pose.x);
            store_work(memory, work, kAimPoseY, pose.y);
            store_work(memory, work, kAimPoseZ, pose.z);
            store_work(memory, work, kAimYaw, pose.yaw);
            store_work(memory, work, kAimPitch, pose.pitch);
            if (!memory.set_reference(work, kAimExtra, owned.allocation))
                missing("native_gamma_target_effects_aim");
        }
        std::int32_t read_lock_table(std::int8_t) override {
            missing("native_gamma_target_lock_input");
        }
        std::uintptr_t locked_subject(int) override { missing("native_gamma_target_release_lock"); }
        void release_locked_target(std::uintptr_t) override { missing("native_gamma_target_release_lock"); }
    } services(context, *owned);
    // The controller sample is only meaningful once the task slot is known.
    // A missing controller is the live boundary.
    services.task_slot = task.player_index;
    gamma_target_effects::update(target, static_cast<std::int8_t>(task.mode), services,
                                 context.rendering.arithmetic());
    owned->laser_mode = static_cast<std::uint8_t>(target.mode);
    store_work(memory, allocation, 0, static_cast<std::uint8_t>(target.mode));
    store_work(memory, allocation, 1, static_cast<std::uint8_t>(target.gun_mode));
    store_work(memory, allocation, 4, static_cast<std::uint8_t>(target.lock_count));
    store_work(memory, allocation, kLockCombo, target.lock_combo);
    store_work(memory, allocation, kShotCombo, target.shot_combo);
    store_work(memory, allocation, kLaserTimer, target.laser_timer);
    store_work(memory, allocation, kLockTimer, target.lock_timer);
    store_work(memory, allocation, kPositionX, target.position_x);
    store_work(memory, allocation, kPositionY, target.position_y);
    store_work(memory, allocation, kPositionZ, target.position_z);
    store_work(memory, allocation, kAimX, target.aim_x);
    store_work(memory, allocation, kAimY, target.aim_y);
    store_work(memory, allocation, kAimZ, target.aim_z);
    store_work(memory, allocation, kDistance, target.distance);
    store_work(memory, allocation, kScope, target.scope);
    if (target.search == 0)
        owned->search_task.reset();
}
// NOTSA: native boundary for GammaUpdateGunEffects; source seam declared in the Gamma core.
void update_gun_effects(Context &context, const TaskHandle &, const Player &,
                        const TaskWorkHandle &allocation) {
    auto &memory = arena(context);
    gamma_gun_effects::GunState state;
    state.laser_mode = static_cast<std::int8_t>(load_work<std::uint8_t>(memory, allocation, 0));
    state.mode = static_cast<gamma_gun_effects::Mode>(
        static_cast<std::int8_t>(load_work<std::uint8_t>(memory, allocation, 1)));
    state.marker = static_cast<std::int8_t>(load_work<std::uint8_t>(memory, allocation, 2));
    state.lock_count = static_cast<std::int8_t>(load_work<std::uint8_t>(memory, allocation, 4));
    state.armed = static_cast<std::int8_t>(load_work<std::uint8_t>(memory, allocation, 5));
    state.variant = static_cast<std::int8_t>(load_work<std::uint8_t>(memory, allocation, 6));
    state.charge = load_work<float>(memory, allocation, kCharge);
    state.variant_value = load_work<std::uint32_t>(memory, allocation, kVariantWord);
    state.fade = load_work<float>(memory, allocation, kFade);
    struct Product final : gamma_gun_effects::Services {
        std::uintptr_t select_lock(int) override { missing("native_gamma_gun_lock_select"); }
        std::uint8_t read_variant(std::uintptr_t) override { missing("native_gamma_gun_variant"); }
        // The image leaves the variant table zero, and this frame only reads index 0.
        std::uint32_t variant_word(std::uint8_t) override { return 0; }
        void open_volley(gamma_gun_effects::GunState &, std::uintptr_t) override {
            missing("native_gamma_gun_volley");
        }
    } services;
    gamma_gun_effects::update(state, services, context.rendering.arithmetic());
    store_work(memory, allocation, 1, static_cast<std::uint8_t>(state.mode));
    store_work(memory, allocation, 2, static_cast<std::uint8_t>(state.marker));
    store_work(memory, allocation, 4, static_cast<std::uint8_t>(state.lock_count));
    store_work(memory, allocation, 5, static_cast<std::uint8_t>(state.armed));
    store_work(memory, allocation, 6, static_cast<std::uint8_t>(state.variant));
    store_work(memory, allocation, kCharge, state.charge);
    store_work(memory, allocation, kVariantWord, state.variant_value);
    store_work(memory, allocation, kFade, state.fade);
}
// NOTSA: native boundary for GammaUpdateHeldTask; source seam declared in the Gamma core.
void update_held_task(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_gamma_update_held_task");
}
// NOTSA: native boundary for Shadow; source seam declared in the Gamma core.
fidelity::ExactFloat shadow(Context &context, Primary task, float scale) {
    gamma_shadow::Body body{task.position.x, task.position.y, task.position.z, task.rotation[1]};
    struct Product final : gamma_shadow::Services {
        Context &context;
        explicit Product(Context &context) : context(context) {}
        // The empty-land constant is only the source result when no land
        // candidates are loaded. A loaded table takes the unrecovered walk
        // and fails here instead of sampling a fabricated height.
        gamma_shadow::Ground sample_ground(float, float, float) override {
            if (context.land_candidate_count > 0)
                missing("native_gamma_shadow_land_walk");
            return {image_height(), 0, 0};
        }
        bool missed_frames() override { return context.rendering.pending_logic_ticks() != 0; }
        // A null common-texture list returns without selecting. A present list
        // selects through the existing texture owner.
        void prepare() override {
            if (!context.texture_state || !context.texture_state->common)
                return;
            context.rendering.output().select_texture_list(*context.texture_state->common);
        }
        void push_matrix() override {
            if (!context.rendering.push_current_matrix())
                missing("native_gamma_shadow_matrix_capacity");
        }
        void translate(float x, float y, float z) override {
            context.rendering.translate_current_matrix(x, y, z);
        }
        void rotate_z(std::uint16_t angle) override { context.rendering.rotate_current_z(angle); }
        void rotate_x(std::uint16_t angle) override { context.rendering.rotate_current_x(angle); }
        void rotate_y(std::uint16_t angle) override { context.rendering.rotate_current_y(angle); }
        void scale(float x, float y, float z) override {
            context.rendering.scale_current_matrix(x, y, z);
        }
        // A missing queued texture list returns and the caller pops. A ready
        // list allocates the type-1 late model node for the imported shadow
        // blob. The mesh is drawn when the frame consumes the queue.
        void draw(float) override {
            if (context.rendering.late_texture_list_not_ready())
                return;
            const auto shadow_object = assets(context).shadow_object;
            if (!shadow_object)
                missing("native_gamma_shadow_object");
            if (!context.model_environment)
                missing("native_gamma_shadow_environment");
            const auto model = context.scene.objects.object(*shadow_object).model;
            // The environment borrows session owners that outlive the frame;
            // the queue consumes this callback before the frame resets.
            const auto environment = *context.model_environment;
            auto &display = context.rendering;
            // The node captures the list selected at queue time; consuming it
            // re-selects that list before the mesh draws.
            const auto *list = context.texture_state ? context.texture_state->common : nullptr;
            auto draw_mesh = [&display, environment, model, list] {
                if (list)
                    display.output().select_texture_list(*list);
                object_draw::Context draw{display, environment};
                object_draw::draw_model(draw, model);
            };
            const auto queued = context.rendering.queue_late_model(
                model, kLateShadowFlags, kShadowSortBias, std::move(draw_mesh));
            if (!queued)
                missing("native_gamma_shadow_model_queue");
            if (queued.route != LateModelRoute::queued)
                missing("native_late_model_immediate");
        }
        void pop_matrix() override { context.rendering.pop_current_matrix(); }
        static float image_height() {
            constexpr std::uint32_t bits = kEmptyGroundBits;
            float value;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }
    } services(context);
    return gamma_shadow::update(body, scale, services, context.rendering.arithmetic());
}
// NOTSA: native boundary for GammaGroundAttributes; source seam declared in the Gamma core.
std::uint32_t ground_attributes(Context &context, Primary) {
    if (context.land_candidate_count > 0)
        missing("native_gamma_ground_attribute_walk");
    return 0;
}
// NOTSA: native boundary for GammaRunningEffects; source seam declared in the Gamma core.
void running_effects(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_gamma_running_effects");
}
// NOTSA: native boundary for CCL_CalcRange; the owner is collision_component::calculate_range.
void calculate_collision_range(Context &context, Primary) {
    if (!context.task)
        missing("native_gamma_calculate_collision_range");
    auto work = collision(context, context.task->primary_work);
    collision_component::calculate_range(work.get(), context.rendering.arithmetic());
}
// NOTSA: native boundary for EntryColliList. The source argument is the taskwk;
// the list keeps the task that owns it.
void enter_collision_list(Context &context, Primary primary) {
    if (!context.task)
        missing("native_gamma_null_collision_task");
    if (!context.collision_entries)
        missing("native_gamma_collision_entries");
    auto work = collision(context, context.task->primary_work);
    collision_component::enter_list(*context.collision_entries, work, primary.status, context.stage);
}
// NOTSA: native boundary for RunUnderwaterStuff; the shared product owner is
// native::run_underwater.
void underwater(Context &context, Primary primary, const TaskWorkHandle &motion_work,
                const Player &player) {
    if (motion_work != context.task->motion_work)
        missing("native_gamma_motion_identity");
    auto &body = physics(player);
    native::run_underwater(context.players, context.rendering, context.task, primary, body,
                           player);
}
// NOTSA: native boundary for LoopTaskC; the owner is TaskScheduler::run_children.
void run_children(Context &context, const TaskHandle &parent) {
    const auto result = context.scheduler.run_children(parent);
    if (result)
        return;
    // A child that throws keeps its own failure. A tagged dispatch failure is
    // recovered task behavior, not the old unrecovered seam.
    throw std::runtime_error("native gamma child dispatch failed");
}
} // namespace sadx::gamma_selection

namespace sadx::regular_textures {
// NOTSA: native fail-loud binding for the unrecovered Amy-specific source seam.
void load_egg_robo_textures(State &, Services &) {
    throw flow::UnrecoveredGameFlowCall("native_LoadEggRoboTextures");
}
} // namespace sadx::regular_textures
