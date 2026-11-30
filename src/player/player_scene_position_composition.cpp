#include "player/player_scene_position_composition.hpp"
#include "player/player_scene_position_internal.hpp"

namespace sadx {
namespace {
// NOTSA: a named unreached callee. The caller reports the seam, never a
// successful zero/no-contact result for behaviour that did not run.
struct Seam {
    const char *name;
};
[[noreturn]] void seam(const char *name) { throw Seam{name}; }
// Source scene-tuning literals; identical to the recovered defaults in the
// internal header and only consumed by the contact-response path.
constexpr scene::Constants kSceneTuning{};
template <typename T> T &required(std::optional<T> &value, const char *name) {
    if (!value) seam(name);
    return *value;
}
template <typename T> const T &required(const std::optional<T> &value, const char *name) {
    if (!value) seam(name);
    return *value;
}
// NOTSA: the recovered scene pass over the real player owners. Only the phases
// the empty-land preview reaches are composed; the contact-response virtuals
// name their missing owner instead of returning an invented result.
struct NativeDispatcher final : scene::Context {
    NativeDispatcher(const NativeScenePositionOwners &owners)
        : Context(owners.task->orientation, owners.player->motion, *owners.parameters,
                  owners.task->player_index, owners.task->character_id, owners.player->dotp,
                  kSceneTuning, *owners.coordinates, *owners.fp,
                  player_coordinate_axis_constants()),
          owners(owners) {}
    const NativeScenePositionOwners &owners;
    PlayerContactWork *contact = nullptr;

    PlayerTaskState &task() const { return *owners.task; }
    PlayerPhysicsState &player() const { return *owners.player; }
    PlayerMotionState &world() const { return *owners.world; }
    PlayerContactWork &contact_work() const {
        if (!contact) seam("native_position_contact_unbound");
        return *contact;
    }

    NinjaVector &position(scene::Access) override {
        return required(task().position, "native_position_task_position");
    }
    void position(const NinjaVector &value) override { task().position = value; }
    std::uint8_t &action(scene::Access) override {
        return required(task().action_at_0, "native_position_task_action");
    }
    std::uint16_t &status(scene::Access) override {
        return required(player().flags_at_10, "native_position_player_status");
    }
    void status(const std::uint16_t &value) override { player().flags_at_10 = value; }
    std::uint32_t &prior_attributes(scene::Access) override {
        return required(player().prior_attributes, "native_position_prior_attributes");
    }
    NinjaVector &floor_normal(scene::Access) override {
        return required(player().floor_normal, "native_position_floor_normal");
    }
    void floor_normal(const NinjaVector &value) override { player().floor_normal = value; }
    TaskHandle &moving_task(scene::Access) override {
        return required(player().moving_task_at_6c, "native_position_moving_task");
    }
    void moving_task(const TaskHandle &value) override { player().moving_task_at_6c = value; }
    SceneResourceReference &cached_object(scene::Access) override {
        return required(player().cached_land_object_at_74, "native_position_cached_object");
    }
    void cached_object(const SceneResourceReference &value) override {
        player().cached_land_object_at_74 = value;
    }
    std::int16_t &no_control_time(scene::Access) override {
        return required(player().no_control_time_at_a, "native_position_no_control_time");
    }
    NinjaVector &collision_normal(scene::Access) override {
        return required(player().source_vector_at_44, "native_position_collision_normal");
    }
    void collision_normal(const NinjaVector &value) override {
        player().source_vector_at_44 = value;
    }
    std::uint32_t &special_surface(scene::Access) override {
        if (!owners.special_surface) seam("native_position_special_surface_owner");
        return *owners.special_surface;
    }
    void special_surface(const std::uint32_t &value) override {
        if (!owners.special_surface) seam("native_position_special_surface_owner");
        *owners.special_surface = value;
    }
    std::uint32_t &motion_override(scene::Access) override {
        seam("native_position_motion_override");
    }
    TaskHandle &event_task(scene::Access) override { seam("native_position_event_task"); }
    std::uint8_t &environment(scene::Access) override { seam("native_position_environment"); }
    std::int8_t &render_mode(scene::Access) override { seam("native_position_render_mode"); }
    float &amy_center_offset(scene::Access) override { seam("native_position_amy_offset"); }
    float &amy_radius_offset(scene::Access) override { seam("native_position_amy_radius"); }
    const NinjaVector &gravity(scene::Access) override {
        if (!owners.gravity) seam("native_position_gravity");
        return *owners.gravity;
    }
    float &radius(scene::Access) override {
        return required(contact_work().radius_at_0, "native_position_contact_radius");
    }
    void radius(const float &value) override { contact_work().radius_at_0 = value; }
    NinjaVector &center(scene::Access) override {
        return required(contact_work().center_at_4, "native_position_contact_center");
    }
    void center(const NinjaVector &value) override { contact_work().center_at_4 = value; }
    NinjaVector &displacement(scene::Access) override {
        return required(contact_work().displacement_at_10, "native_position_contact_displacement");
    }
    void displacement(const NinjaVector &value) override {
        contact_work().displacement_at_10 = value;
    }
    NinjaVector &direction(scene::Access) override {
        return required(contact_work().direction_at_1c, "native_position_contact_direction");
    }
    void direction(const NinjaVector &value) override { contact_work().direction_at_1c = value; }
    std::int32_t &contact_pitch(scene::Access) override {
        return required(contact_work().angle_x_at_34, "native_position_contact_pitch");
    }
    void contact_pitch(const std::int32_t &value) override {
        contact_work().angle_x_at_34 = value;
    }
    std::int32_t &contact_roll(scene::Access) override {
        return required(contact_work().angle_z_at_38, "native_position_contact_roll");
    }
    void contact_roll(const std::int32_t &value) override {
        contact_work().angle_z_at_38 = value;
    }
    NinjaVector &response_normal(scene::Access) override {
        return required(contact_work().vector_at_3c, "native_position_response_normal");
    }
    void response_normal(const NinjaVector &value) override { contact_work().vector_at_3c = value; }
    NinjaVector &surface_normal(scene::Access) override {
        return required(contact_work().vector_at_48, "native_position_surface_normal");
    }
    void surface_normal(const NinjaVector &value) override { contact_work().vector_at_48 = value; }
    NinjaVector &response_plane(scene::Access) override {
        return required(contact_work().vector_at_54, "native_position_response_plane");
    }
    void response_plane(const NinjaVector &value) override { contact_work().vector_at_54 = value; }
    NinjaVector &corrected_plane(scene::Access) override {
        return required(contact_work().vector_at_60, "native_position_corrected_plane");
    }
    void corrected_plane(const NinjaVector &value) override {
        contact_work().vector_at_60 = value;
    }
    NinjaVector &slide_vector(scene::Access) override {
        return required(contact_work().vector_at_6c, "native_position_slide_vector");
    }
    void slide_vector(const NinjaVector &value) override { contact_work().vector_at_6c = value; }
    std::uint16_t &selected_contact(scene::Access) override {
        return required(contact_work().selected_contact_at_2a, "native_position_selected_contact");
    }
    std::uint32_t &registered_attributes(scene::Access) override {
        seam("native_position_registered_player");
    }
    std::uint16_t &registered_status(scene::Access) override {
        seam("native_position_registered_player");
    }

    void bind_contact(scene::Access) override {
        if (!player().contact_work) seam("native_position_contact_work");
        contact = &*player().contact_work;
    }
    void require_world(scene::Access) override {
        if (!owners.world) seam("native_position_world");
    }
    NinjaVector &world_velocity(scene::Access) override {
        require_world(scene::Access::Known);
        return world().motion.speed;
    }
    void world_pitch(std::int32_t value) override {
        required(world().angle_x_at_1c, "native_position_world_pitch") = value;
    }
    void world_roll(std::int32_t value) override {
        required(world().angle_z_at_24, "native_position_world_roll") = value;
    }
    NinjaVector &registered_velocity(scene::Access) override {
        seam("native_position_registered_player");
    }
    std::int32_t &registered_yaw(scene::Access) override {
        seam("native_position_registered_player");
    }
    void select_registered_player() override { seam("native_position_registered_player"); }
    const PlayerParameters &registered_parameters() override {
        seam("native_position_registered_player");
    }
    NinjaVector &registered_player_speed() override { seam("native_position_registered_player"); }
    void save_contact() override { seam("native_position_contact_gate"); }
    void restore_contact() override { seam("native_position_contact_gate"); }
    void restore_radius() override { seam("native_position_contact_gate"); }
    void restore_displacement() override { seam("native_position_contact_gate"); }
    std::int32_t candidate_count() override { return owners.landscape->candidate_count; }
    scene::EntrySlot entry(scene::EntryCollection, std::size_t, scene::Access) override {
        seam("native_position_contact_entry");
    }
    std::uint32_t entry_attributes(scene::EntrySlot, scene::Access) override {
        seam("native_position_contact_entry");
    }
    SceneResourceReference entry_object(scene::EntrySlot, scene::Access) override {
        seam("native_position_contact_entry");
    }
    SceneResourceReference entry_task(scene::EntrySlot, scene::Access) override {
        seam("native_position_contact_entry");
    }
    void copy_entry(scene::EntrySlot, scene::EntrySlot) override {
        seam("native_position_contact_entry");
    }
    void swap_ordered(std::size_t, std::size_t) override { seam("native_position_contact_entry"); }
    TaskHandle geometry_task(const SceneResourceReference &, scene::Access) override {
        seam("native_position_geometry");
    }
    bool geometry_has_primary(const TaskHandle &) override { seam("native_position_geometry"); }
    std::uint16_t geometry_flags(const TaskHandle &, scene::Access) override {
        seam("native_position_geometry");
    }
    void broadphase(scene::Access) override {
        const auto result = query_player_scene_broadphase(
            *owners.landscape, contact_work(), *owners.broadphase_constants, *owners.coordinates,
            *owners.fp);
        if (!result) seam("native_position_broadphase");
    }
    bool query(scene::EntrySlot, scene::Access) override { seam("native_position_query"); }
    std::int32_t respond(scene::Response, std::uint32_t, scene::Access) override {
        seam("native_position_respond");
    }
    void attributes(std::uint32_t incoming, scene::Access) override {
        const auto result = apply_player_contact_attributes(
            task(), owners.world, player(), *owners.parameters, *owners.parameter_defaults,
            incoming, *owners.attribute_constants, *owners.fp);
        if (!result) seam("native_position_attributes");
    }
    std::int32_t angle(const NinjaVector &, const NinjaVector &, const NinjaVector *,
                       scene::Access) override {
        seam("native_position_projection_angle");
    }
    void initialize_offset(NinjaVector &center, scene::ActorSelection selection,
                           scene::Access) override {
        if (selection == scene::ActorSelection::Registered) seam("native_position_registered_player");
        require_world(scene::Access::Known);
        const auto result = initialize_player_contact_offset(
            center, world(), player(), contact_work(), *owners.parameters, player().flags_at_10,
            owners.gravity, *owners.initializer, *owners.rotation, *owners.fp);
        if (!result) seam("native_position_initialize_offset");
    }
    void task_to_world(NinjaVector &value, scene::Access) override {
        const auto result =
            owners.coordinates->task_to_world(&orientation, value, *owners.fp);
        if (!result) seam("native_position_task_to_world");
    }
    void calculate_vector(const NinjaMatrix &matrix, const NinjaVector &value, NinjaVector &out,
                          scene::Access) override {
        const auto result =
            owners.coordinates->calculate_vector(matrix, value, out, *owners.fp);
        if (!result) seam("native_position_calculate_vector");
    }
    void floor_to_world(const NinjaVector &, NinjaVector &, scene::Access) override {
        seam("native_position_floor_to_world");
    }
    void intersect_planes(const NinjaPlane &, const NinjaPlane &, NinjaPlane &) override {
        seam("native_position_plane_intersection");
    }
    void require_selected_response(std::uint16_t, scene::Access) override {
        seam("native_position_contact_response");
    }
    void project_to_response_plane(const NinjaVector &, std::uint16_t, const NinjaVector &,
                                   NinjaVector &) override {
        seam("native_position_contact_response");
    }
    void store_floor_angles(const NinjaVector &, scene::Access) override {
        seam("native_position_floor_angles");
    }
    fidelity::ExactFloat asin(float, scene::Access) override { seam("native_position_asin"); }
    void rotate_floor(scene::Access) override { seam("native_position_rotate_floor"); }
    void nudge_normal(scene::Access) override { seam("native_position_nudge_normal"); }
    void move_platform(const NinjaVector &, scene::Access) override {
        seam("native_position_move_platform");
    }
    scene::Input read_input(scene::Access) override { seam("native_position_read_input"); }
    void draw_contact_marker() override { seam("native_position_contact_marker"); }
    [[noreturn]] void fail(scene::Failure, scene::Access) override {
        seam("native_position_scene_failure");
    }
};

NativeScenePositionResult run(bool alternate, const NativeScenePositionOwners &owners) {
    if (!owners.task || !owners.world || !owners.player || !owners.parameters ||
        !owners.landscape || !owners.coordinates || !owners.fp || !owners.initializer ||
        !owners.rotation || !owners.parameter_defaults || !owners.attribute_constants ||
        !owners.broadphase_constants)
        return {0, false, "native_position_owners"};
    NativeScenePositionResult result;
    try {
        NativeDispatcher context(owners);
        result.outcome = alternate ? scene::position_player_in_scene_alternate(context)
                                   : scene::position_player_in_scene(context);
        result.completed = true;
    } catch (const Seam &stop) {
        result.seam = stop.name;
    }
    return result;
}
} // namespace

NativeScenePositionResult position_player_in_scene(const NativeScenePositionOwners &owners) {
    return run(false, owners);
}
NativeScenePositionResult position_player_in_scene_alternate(const NativeScenePositionOwners &owners) {
    return run(true, owners);
}
} // namespace sadx
