#include "engine/animated_model.hpp"
#include "engine/collision_component.hpp"
#include "engine/ninja_matrix.hpp"
#include "engine/render_state_snapshot.hpp"
#include "engine/view_check.hpp"
#include "game/game_mode.hpp"
#include "math/ninja_math.hpp"
#include "math/ninja_sine_table.hpp"
#include "player/animation/animation_native_access.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/event_face.hpp"
#include "player/face_morph.hpp"
#include "player/face_table.hpp"
#include "player/character_shadow.hpp"
#include "player/event_actions.hpp"
#include "player/player_vertex_weld.hpp"
#include "player/selection_player_queries.hpp"
#include "player/player_input.hpp"
#include "player/player_movement.hpp"
#include "player/player_acceleration_air.hpp"
#include "player/player_animation_state.hpp"
#include "player/player_physics_constants.hpp"
#include "player/player_position.hpp"
#include "player/player_projection.hpp"
#include "player/player_scene_position_composition.hpp"
#include "player/player_ground_physics.hpp"
#include "player/player_reset_angle.hpp"
#include "player/floor_angles.hpp"
#include "player/sonic_player_internal.hpp"
#include "runtime/native_character_shadow_draw.hpp"
#include "runtime/native_player_system.hpp"
#include "runtime/native_sonic_fields.hpp"
#include "runtime/native_underwater_binding.hpp"
#include "runtime/object_draw_context.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace sadx::knuckles_selection {
// NOTSA: one display invocation borrows the renderer's existing private owners.
struct DisplayContext {
    Context &owner;
    explicit DisplayContext(Context &owner) : owner(owner) {}
    render_snapshot::View render_state() {
        auto &display = owner.rendering;
        return {display.render_snapshot_, display.control_3d_, display.constant_attribute_mask_,
                display.constant_attributes_};
    }
    auto &matrices() { return *owner.rendering.coordinates_; }
    void material() {
        auto &display = owner.rendering;
        render_snapshot::set_material(display.render_snapshot_, {1, 1, 1, 1},
                                      display.queue_state_, display.queue_services(),
                                      display.arithmetic_);
    }
    object_draw::State draw_state() {
        auto &display = owner.rendering;
        return {display.fog_.special_flags,    display.fog_.active,
                display.queued_depth_,         display.frame_mode_.pending_logic_ticks,
                display.simple_model_enabled_, display.queue_state_.values.lighting_palette};
    }
};
namespace {
namespace shadow = sadx::character_shadow;
[[noreturn]] void missing(const char *boundary) { throw flow::UnrecoveredGameFlowCall(boundary); }
[[noreturn]] void missing(const std::string &boundary) {
    throw flow::UnrecoveredGameFlowCall(boundary.c_str());
}
TaskWorkArena &arena(Context &context) {
    const auto owner = context.scheduler.work_arena();
    if (!owner)
        missing("native_knuckles_task_arena");
    return *owner;
}
native::KnucklesActorAssets &assets(Context &context) {
    if (!context.players.knuckles_assets)
        missing("native_knuckles_actor_assets");
    return *context.players.knuckles_assets;
}
// NOTSA: the typed free-work fields share the actual player allocation identity.
native::PlayerSystem::KnucklesExtraWork &extra(Context &context, const Player &player) {
    if (!player)
        missing("native_knuckles_null_player_free_work");
    for (auto &work : context.players.knuckles_work)
        if (work.allocation == player->allocation)
            return work;
    context.players.knuckles_work.push_back({player->allocation, 0, 0});
    return context.players.knuckles_work.back();
}
PlayerPhysicsState &physics(const Player &player) {
    if (!player || !player->physics)
        missing("native_knuckles_player_physics");
    return *player->physics;
}
std::shared_ptr<collision_component::Work> collision(Context &context,
                                                     const TaskWorkHandle &primary_work) {
    auto component = collision_component::component(arena(context), primary_work);
    if (!component)
        missing("native_knuckles_null_collision_component");
    return component;
}
collision_component::Info &collision_info(Context &context, const TaskWorkHandle &primary_work,
                                          unsigned record) {
    auto component = collision(context, primary_work);
    if (record >= component->info_count || record >= component->info.size())
        missing("native_knuckles_collision_info_record");
    return component->info[record];
}
constexpr unsigned kMotionPlayerField = 0, kCollisionField = 56;
// KnucklesCheckDamage's source status and attribute tests.
constexpr std::uint16_t kHurt = 4;
constexpr std::uint32_t kDamageAttribute = 0x10000;
constexpr std::uint8_t kRollMode = 4;
// KnucklesCheckNextAction's event prefix and kNextAction sub-mode table.
constexpr std::uint16_t kNextAction = 0x1000;
constexpr std::uint16_t kEventRetainedFlags = 0xdaff; // byte taskwk+5 & 0xda
constexpr std::uint8_t kEventMode = 0x31;
constexpr std::uint8_t kClearedMode = 0x10;
constexpr std::uint8_t kClearedSubMode = 0x0c;
// KnucklesCheckFall's status branches and the reached fall store.
constexpr std::uint16_t kSoftLandingStatus = 0x100;
constexpr std::uint16_t kHoldingStatus = 0x800;
constexpr std::uint8_t kSoftLandingMode = 6;
constexpr std::uint8_t kFallMode = 9;
constexpr std::uint16_t kFallAnimation = 0x13;
// JumpAllowed's disable-control guard and the jump/grab button masks.
constexpr std::uint16_t kDisableControl = 0x4000;
// KnucklesCheckDig's playerwk+0x04 equipment bit.
constexpr std::uint16_t kDigEquipment = 0x40;
// Knuckles_CollisionShape's glide range, item/status gates and damage nibble.
constexpr std::uint16_t kFirstGlideAnimation = 0x36;
constexpr std::uint16_t kLastGlideAnimation = 0x45;
constexpr std::uint16_t kGlideAnimation = 0x33;
constexpr std::uint16_t kItemHighBit = 0x8000;
constexpr std::uint16_t kStatusHighBit = 0x100;
constexpr std::uint8_t kPunchMode = 0x12;
constexpr std::uint8_t kDigMode = 0x34;
constexpr std::uint8_t kDamageLowNibble = 0xf0;
// Knuckles_PositionReference's source literals and level tables.
constexpr float kReferenceHalfPeriod = 50.0f;
constexpr float kReferencePeriod = 100.0f;
constexpr float kReferenceNearDistance = 8.0f;
constexpr float kReferenceMiddleDistance = 15.0f;
constexpr float kReferenceWrappedNearDistance = 4.0f;
constexpr float kReferenceWrappedFarDistance = 20.0f;
constexpr float kReferenceLevelRamp = 0.125f;
constexpr std::array<float, 7> kReferenceLevels = {
    0.0f, 0.2f, 0.12f, 0.08f, 0.03f, 0.05f, 0.02f};
constexpr std::array<float, 7> kReferenceWrappedMiddleLevels = {
    0.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
constexpr std::array<float, 7> kReferenceWrappedNearLevels = {
    0.0f, 0.15f, 0.04f, 0.01f, 0.0f, 0.0f, 0.3f};
// Per-stage and per-act OR of the source killing-collision character masks.
// Zero is a null stage list, a null act entry, or the absent fourth act slot of
// a three-act list. A nonzero mask still needs the source object intersection,
// which no native stage object supplies yet.
constexpr std::array<std::array<std::uint8_t, 4>, 43> kDeathZoneCharacters = {{
    {0x00, 0x00, 0x00, 0x00}, // 0
    {0xff, 0xff, 0xff, 0x00}, // 1
    {0xff, 0xff, 0xff, 0x00}, // 2
    {0xff, 0xff, 0xff, 0x00}, // 3
    {0xff, 0xff, 0xff, 0x00}, // 4, three source acts
    {0x01, 0x41, 0x08, 0x00}, // 5
    {0x05, 0x05, 0x09, 0x00}, // 6, three source acts
    {0xff, 0xff, 0xff, 0x00}, // 7
    {0x00, 0xff, 0xff, 0xff}, // 8
    {0xff, 0xff, 0x00, 0x00}, // 9
    {0xff, 0xff, 0xff, 0xff}, // 10
    {0x00, 0x00, 0x00, 0x00}, // 11
    {0xff, 0xff, 0xff, 0x00}, // 12
    {0x00, 0x00, 0x00, 0x00}, // 13
    {0x00, 0x00, 0x00, 0x00}, // 14
    {0x00, 0x00, 0x00, 0x00}, // 15
    {0x00, 0x00, 0x00, 0x00}, // 16
    {0x00, 0x00, 0x00, 0x00}, // 17
    {0x00, 0x00, 0x00, 0x00}, // 18
    {0x00, 0x00, 0x00, 0x00}, // 19
    {0x00, 0x00, 0x00, 0x00}, // 20
    {0x00, 0x00, 0x00, 0x00}, // 21
    {0x00, 0x00, 0x00, 0x00}, // 22
    {0x00, 0x00, 0x00, 0x00}, // 23
    {0x00, 0x00, 0x00, 0x00}, // 24
    {0x00, 0x00, 0x00, 0x00}, // 25
    {0xff, 0xff, 0xff, 0xff}, // 26
    {0x00, 0x00, 0x00, 0x00}, // 27
    {0x00, 0x00, 0x00, 0x00}, // 28
    {0xff, 0xff, 0xff, 0xff}, // 29
    {0x00, 0x00, 0x00, 0x00}, // 30
    {0x00, 0x00, 0x00, 0x00}, // 31
    {0xff, 0xff, 0xff, 0xff}, // 32
    {0xff, 0xff, 0xff, 0xff}, // 33
    {0xff, 0xff, 0xff, 0x00}, // 34, three source acts
    {0xff, 0xff, 0xff, 0xff}, // 35
    {0x00, 0x00, 0x00, 0x00}, // 36
    {0x00, 0x00, 0x00, 0x00}, // 37
    {0x00, 0x00, 0x00, 0x00}, // 38
    {0x00, 0x00, 0x00, 0x00}, // 39
    {0x00, 0x00, 0x00, 0x00}, // 40
    {0x00, 0x00, 0x00, 0x00}, // 41
    {0x00, 0x00, 0x00, 0x00}, // 42
}};

// NOTSA: the source helper wraps one axis into the [0, 100) reference period.
float wrap_reference_axis(Context &context, float value) {
    auto &arithmetic = context.rendering.arithmetic();
    const auto offset =
        (fidelity::ExactFloat(arithmetic, value) + kReferenceHalfPeriod).rounded();
    const auto quotient =
        (fidelity::ExactFloat(arithmetic, offset) / kReferencePeriod).rounded_double();
    const auto multiple = fidelity::ExactFloat::wide(arithmetic, std::floor(quotient)) *
                          kReferencePeriod;
    const auto remainder = offset - multiple;
    return (offset - remainder).rounded();
}

// NOTSA: the far branch measures the raw-to-wrapped offset, not the reference
// displacement. The source subtracts in z, y, x order and squares x first.
fidelity::ExactFloat wrapped_offset_distance(Context &context, Primary view,
                                            float wrapped_x, float wrapped_z) {
    auto &arithmetic = context.rendering.arithmetic();
    const auto dx = fidelity::ExactFloat(arithmetic, view.position.x) - wrapped_x;
    const auto dy = fidelity::ExactFloat(arithmetic, view.position.y) - view.position.y;
    const auto dz = fidelity::ExactFloat(arithmetic, view.position.z) - wrapped_z;
    // Named in source order because the two sides of + are not sequenced.
    const auto xx = dx * dx;
    const auto yy = dy * dy;
    const auto zz = dz * dz;
    const auto squared = ((xx + yy) + zz).rounded();
    return fidelity::ExactFloat(arithmetic, squared).square_root();
}

// The seam declaration in the Knuckles core owns this source entry.
void unrecovered_radar(TaskScheduler &, const TaskHandle &) { missing("native_knuckles_radar"); }
// NOTSA: store the source player-index byte into a created child's primary.
void store_child_index(Context &context, const TaskHandle &child, std::uint8_t index) {
    player_initialization::establish_zeroed_primary(context.scheduler, child);
    player_initialization::bind_primary_view(child).player_index = index;
}
} // namespace

State &state(Context &context) { return context.players.knuckles; }
Primary primary(Context &context, const TaskWorkHandle &work) {
    if (work != context.task->primary_work)
        missing("native_knuckles_primary_identity");
    return player_initialization::bind_primary_view(context.task);
}
Player player_for_motion(Context &context, const TaskWorkHandle &motion) {
    const auto reference = arena(context).reference(motion, kMotionPlayerField);
    if (!reference)
        missing("native_knuckles_motion_player_reference");
    if (!reference.work)
        return {};
    const auto found = context.players.registry.allocations.find(reference.work.get());
    if (found == context.players.registry.allocations.end())
        missing("native_knuckles_player_allocation_identity");
    return found->second;
}
TaskWorkHandle player_allocation(Context &, const Player &player) {
    return player ? player->allocation : TaskWorkHandle{};
}
std::uint16_t &requested_animation(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).requested_animation;
}
std::uint16_t &current_animation(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).current_animation;
}
std::uint16_t &idle_timer(Context &context, const Player &player) {
    return extra(context, player).idle_timer;
}
std::uint16_t &equipment(Context &, const Player &player) {
    auto &value = physics(player).equipment;
    if (!value)
        missing("native_knuckles_equipment");
    return *value;
}
std::uint16_t &task_timer(Context &context, Primary) {
    return player_initialization::bind_task_timer_high(context.task);
}
std::uint16_t &item_word(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.item)
        missing("native_knuckles_item_word");
    return *fields.item;
}
std::uint16_t &wait_timer(Context &context) {
    try {
        return player_initialization::bind_wait_timer(context.task);
    } catch (const player_initialization::Error &) {
        missing("native_knuckles_wait_timer");
    }
}
std::uint16_t &player_flags(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.flags)
        missing("native_knuckles_player_status");
    return *fields.flags;
}
std::uint32_t held_buttons(Context &context, std::uint8_t player_index) {
    if (!context.held_buttons)
        missing("native_knuckles_held_buttons");
    return context.held_buttons(player_index);
}
std::uint32_t jump_buttons(Context &context) {
    if (!context.jump_buttons)
        missing("native_knuckles_jump_buttons");
    return context.jump_buttons();
}
std::uint32_t attack_buttons(Context &context) {
    if (!context.attack_buttons)
        missing("native_knuckles_attack_buttons");
    return context.attack_buttons();
}
std::uint32_t grab_buttons(Context &context) {
    if (!context.grab_buttons)
        missing("native_knuckles_grab_buttons");
    return context.grab_buttons();
}
std::uint8_t secondary_mode(Context &context) {
    if (!context.task || !context.task->primary_state)
        missing("native_knuckles_secondary_mode_primary");
    const auto mode = player_initialization::secondary_mode(*context.task->primary_state);
    if (!mode)
        missing("native_knuckles_secondary_mode");
    return *mode;
}
float &speed_x(Context &, const Player &player) { return physics(player).motion.speed.x; }
bool has_held_task(Context &, const Player &player) {
    return bool(player_initialization::bind_initialized_player(player).held_task);
}
bool has_collision(Context &context, const TaskWorkHandle &primary_work) {
    const auto reference = arena(context).reference(primary_work, kCollisionField);
    if (!reference)
        missing("native_knuckles_collision_reference");
    return bool(reference.work);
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
    if (!task)
        missing("native_knuckles_collision_task_backlink");
    return player_initialization::bind_primary_view(task).rotation.at(axis);
}
float vertical_speed(Context &context, const TaskWorkHandle &motion) {
    if (motion != context.task->motion_work)
        missing("native_knuckles_motion_identity");
    return player_initialization::bind_existing_motion(context.task)->motion.speed.y;
}
float player_radius(Context &, const Player &player) {
    if (!player)
        missing("native_knuckles_player_parameters");
    return player->parameters.rad;
}
TaskCallback display_callback(Context &context) {
    if (!context.display)
        missing("native_knuckles_display_callback");
    return context.display;
}
TaskCallback destructor_callback(Context &context) {
    if (!context.destructor)
        missing("native_knuckles_destructor_callback");
    return context.destructor;
}
fidelity::ExactFloat exact(Context &context, float value) {
    return {context.rendering.arithmetic(), value};
}
std::int32_t game_mode(Context &context) { return context.bootstrap.game_mode; }
std::int16_t stage(Context &context) { return context.stage; }
std::int16_t act(Context &context) { return context.act; }
std::int32_t check_edit_mode(Context &context) {
    if (!context.editor_state)
        missing("native_knuckles_check_edit_mode");
    return editor::check_mode(*context.editor_state);
}
std::int32_t event_cancel(Context &context) {
    return selection_player_queries::event_cancel(context.bootstrap.cutscene_task);
}

void initialize_player(Context &context, std::int32_t index, const TaskHandle &task) {
    if (!context.players.gamma_assets)
        missing("native_knuckles_parameters");
    player_initialization::NativeAccess access(context.players.gamma_assets->parameters,
                                               context.bootstrap.event_work, context.auxiliary);
    Player record;
    player_initialization::initialize(
        index, task, player_initialization::bind_existing_motion(task), context.scheduler,
        context.players.registry, access, context.rendering.arithmetic(), record);
}
void bind_animation_table(Context &context, const Player &player) {
    const auto &table = assets(context).animation_table;
    if (!table || table->records.size() != 115)
        missing("native_knuckles_complete_animation_table");
    player_initialization::bind_initialized_player(player).animation_table = table;
}
void bind_weld_table(Context &context, const Player &player) {
    if (context.players.knuckles_weld.rows.size() != 30)
        missing("native_knuckles_imported_weld_table");
    player_initialization::bind_initialized_player(player).join_table =
        &context.players.knuckles_weld;
}
void initialize_collision(Context &context, const TaskHandle &task, unsigned records,
                          std::uint8_t id) {
    auto view = player_initialization::bind_primary_view(task);
    (void)collision_component::initialize(
        arena(context), task, view.status, assets(context).collision_info,
        static_cast<std::int32_t>(records), id, context.rendering.arithmetic());
}
void load_character_textures(Context &context, std::uint8_t character) {
    if (!context.texture_state || !context.texture_services)
        missing("native_knuckles_character_texture_owner");
    regular_textures::load_character(character, context.character_textures, *context.texture_state,
                                     *context.texture_services);
}
void calculate_collision_range(Context &context, Primary) {
    if (!context.task)
        missing("native_knuckles_calculate_collision_range");
    auto work = collision(context, context.task->primary_work);
    collision_component::calculate_range(work.get(), context.rendering.arithmetic());
}
void enter_collision_list(Context &context, Primary view) {
    if (!context.task)
        missing("native_knuckles_null_collision_task");
    if (!context.collision_entries)
        missing("native_knuckles_collision_entries");
    auto work = collision(context, context.task->primary_work);
    collision_component::enter_list(*context.collision_entries, work, view.status, context.stage);
}
// NOTSA: native boundary for RunUnderwaterStuff; the shared product owner is
// native::run_underwater.
void underwater(Context &context, Primary primary, const TaskWorkHandle &motion_work,
                const Player &player) {
    if (motion_work != context.task->motion_work)
        missing("native_knuckles_motion_identity");
    auto &body = physics(player);
    native::run_underwater(context.players, context.rendering, context.task, primary, body, player);
}
void set_motion(Context &context, const Player &player) {
    if (!context.players.knuckles_motion_assets)
        missing("native_knuckles_set_motion");
    animation::View view{physics(player), player_allocation(context, player)};
    animation::Runtime runtime{&arena(context), context.players.knuckles_motion_assets->resources(),
                               &context.scene.objects};
    const auto result = animation::update(view, runtime, context.rendering.arithmetic());
    if (!result)
        missing("native_knuckles_set_motion_failed");
}
void join_vertices(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    auto &join_mode = player_initialization::bind_join_vertex_mode(player);
    const auto mode = join_mode;
    auto &table = physics(player).animation_tail.join_table;
    if (!table)
        missing("native_knuckles_weld_table_field");
    if (!*table)
        missing("native_knuckles_weld_null_table");
    if (mode == 1) {
        if (!context.model_matrices)
            missing("native_knuckles_join_vertices_model_matrices");
        if (!context.players.knuckles_motion_assets)
            missing("native_knuckles_join_vertices_motion_assets");
        if (!vertex_weld::run_active(**table, arena(context), context.scene, physics(player),
                                     *context.model_matrices, context.rendering.matrix_primitives(),
                                     context.players.knuckles_motion_assets->resources(),
                                     context.players.weld_matrices,
                                     context.rendering.arithmetic()))
            missing("native_knuckles_join_vertices_motion_source");
        return;
    }
    if (mode == 0) {
        vertex_weld::initialize(**table, arena(context), context.scene);
        join_mode = 1;
    } else {
        vertex_weld::restore(**table, arena(context), context.scene);
    }
}
// NOTSA: bind the source playerwk shadow fields at their consumption boundary.
shadow::ShadowWork shadow_work(Context &, const Player &player) {
    auto &state = physics(player);
    const auto field = [](auto &value, const char *boundary) -> auto & {
        if (!value)
            missing(boundary);
        return *value;
    };
    return {field(state.shadow_angle_x, "native_knuckles_shadow_angle_x"),
            field(state.shadow_angle_z, "native_knuckles_shadow_angle_z"),
            state.shadow_attributes_top,
            field(state.shadow_attributes_bottom, "native_knuckles_shadow_attributes_bottom"),
            field(state.shadow_top_y, "native_knuckles_shadow_top_y"),
            field(state.shadow_bottom_y, "native_knuckles_shadow_bottom_y"),
            field(state.shadow_prior_attributes_top, "native_knuckles_shadow_prior_attributes_top"),
            field(state.shadow_prior_attributes_bottom,
                  "native_knuckles_shadow_prior_attributes_bottom"),
            field(state.shadow_scale, "native_knuckles_shadow_scale")};
}
// NOTSA: the shared native DrawCharacterShadow body; KnucklesActorAssets has no
// shadow object of its own, so the common import is borrowed from the Gamma
// actor content.
void submit_character_shadow(Context &context, const shadow::Body &body,
                             shadow::ShadowWork &work) {
    const native::CharacterShadowDraw draw{
        context.rendering,
        context.texture_state,
        context.scene.objects,
        context.model_environment,
        context.players.gamma_assets
            ? context.players.gamma_assets->shadow_object
            : std::optional<character_pack::ResourceId>{}};
    native::draw_character_shadow(draw, body, work);
}
// NOTSA: native boundary for CharacterShadow; source seam declared in the
// Knuckles core.
void character_shadow(Context &context, Primary task, const Player &player) {
    auto work = shadow_work(context, player);
    const shadow::Body body{task.position.x, task.position.y, task.position.z, task.rotation[1],
                            task.player_index};
    struct Product final : shadow::Services {
        Context &context;
        const shadow::Body &body;
        shadow::ShadowWork &work;
        Product(Context &context, const shadow::Body &body, shadow::ShadowWork &work)
            : context(context), body(body), work(work) {}
        // The source land table has no entries on the reached selection path.
        // A loaded table takes the unrecovered walk instead of inventing land.
        shadow::LandCandidates list_land(const NinjaVector &, float) override {
            if (context.land_candidate_count > 0)
                missing("native_knuckles_shadow_land_list");
            return {};
        }
        fidelity::ExactFloat horizontal_distance(const NinjaVector &) override {
            missing("native_knuckles_shadow_distance");
        }
        shadow::ShadowHit get_zx_shadow(const NinjaVector &,
                                        const shadow::LandCandidate &) override {
            missing("native_knuckles_shadow_water_polygon");
        }
        shadow::ShadowHit polygon_test(const NinjaVector &,
                                       const shadow::LandCandidate &) override {
            missing("native_knuckles_shadow_polygon");
        }
        void splash() override { missing("native_knuckles_shadow_splash"); }
        void ripple(std::uint8_t, const NinjaVector &,
                    const std::array<std::int32_t, 3> &) override {
            missing("native_knuckles_shadow_ripple");
        }
        // NOTSA: the source's DrawCharacterShadow tail.
        void draw_shadow() override { submit_character_shadow(context, body, work); }
    } services(context, body, work);
    shadow::update(body, work, services, context.rendering.arithmetic());
}
// NOTSA: native DrawCharacterShadow used by the display submit; the source
// entry is declared on the CharacterShadow service seam.
void draw_character_shadow(Context &context, Primary task, const Player &player) {
    auto work = shadow_work(context, player);
    const shadow::Body body{task.position.x, task.position.y, task.position.z, task.rotation[1],
                            task.player_index};
    submit_character_shadow(context, body, work);
}

void set_event_camera(Context &, std::int16_t, std::int8_t) {
    missing("native_knuckles_camera_event");
}
void play_one_shot(Context &, std::int32_t, std::int32_t, std::int32_t, std::int32_t) {
    missing("native_knuckles_ds_play_oneshot");
}
void play_loop(Context &, std::int32_t, std::int32_t, std::int32_t, std::int32_t) {
    missing("native_knuckles_ds_play_iloop");
}
void stop_id(Context &) { missing("native_knuckles_ds_stop_id"); }
void start_idle_camera_effect(Context &) { missing("native_knuckles_camera_idle_start"); }
void reset_idle_camera_effect(Context &) { missing("native_knuckles_camera_idle_reset"); }
void start_held_camera_effect(Context &) { missing("native_knuckles_camera_held_start"); }
void chao_setup(Context &, const TaskWorkHandle &, const Player &, std::uint8_t) {
    missing("native_knuckles_chao_setup");
}
bool check_damage(Context &, Primary task, const Player &player) {
    // The damage checker returns 0 when playerwk is null (the pre-initialization frame),
    // or when neither the task hurt bit nor the player's damage-contact
    // attribute (0x10000) is set, or in MD_KNUCK_ROLL. Only that branch stores
    // MD_KNUCK_DAMG, so the guard below is the full source zero branch.
    if (!player)
        return false;
    const auto flags = task.status;
    const auto attributes = physics(player).attributes;
    if ((((flags & kHurt) == 0) && ((attributes & kDamageAttribute) == 0)) ||
        task.mode == kRollMode)
        return false;
    missing("native_knuckles_check_damage");
}
void hurt_reaction(Context &, const TaskWorkHandle &) {
    missing("native_knuckles_hurt_reaction");
}
void scatter_rings(Context &, std::uint8_t) { missing("native_knuckles_scatter_rings"); }
bool check_next_action(Context &context, Primary task, const TaskWorkHandle &,
                       const Player &player) {
    // KnucklesCheckNextAction. The event move-mode/path prefix guards the
    // kNextAction bit; the reached sub-mode 0x0c stores MD_KNUCK_GLID (0x10),
    // request zero, clears the task pitch/roll and both speed owners. Every
    // other sub-mode and a nonzero event move stay named seams.
    auto &memory = arena(context);
    const auto primary_work = context.task->primary_work;
    std::uint8_t move = 0;
    try {
        move = event_actions::move_mode(memory, primary_work);
    } catch (...) {
        missing("native_knuckles_check_next_action_event_mode");
    }
    if (move != 0)
        missing("native_knuckles_check_next_action_event_move");
    bool path = false;
    try {
        path = event_actions::has_path(memory, primary_work);
    } catch (...) {
        missing("native_knuckles_check_next_action_event_path");
    }
    if (path) {
        task.status = static_cast<std::uint16_t>(task.status & kEventRetainedFlags);
        task.mode = kEventMode;
        return true;
    }
    if ((task.status & kNextAction) == 0)
        return false;
    if (secondary_mode(context) != kClearedSubMode)
        missing("native_knuckles_check_next_action_submode");
    task.mode = kClearedMode;
    requested_animation(context, player) = 0;
    task.rotation[0] = 0;
    task.rotation[2] = 0;
    if (!player || !player->motion)
        missing("native_knuckles_check_next_action_motion");
    clear_speed(&player->motion->motion, &physics(player).motion);
    return true;
}
bool check_fall(Context &context, Primary task, const TaskWorkHandle &, const Player &player) {
    // KnucklesCheckFall. The grounded low bits return zero; the 0x100 status
    // selects the soft landing and the reached clear-low-bits branch stores
    // MD_KNUCK_FALL plus request 0x13. The held-object branch stays a seam.
    if ((task.status & 3) != 0)
        return false;
    if ((task.status & kSoftLandingStatus) != 0) {
        task.mode = kSoftLandingMode;
        return true;
    }
    if ((task.status & kHoldingStatus) != 0)
        missing("native_knuckles_check_fall_holding");
    task.mode = kFallMode;
    requested_animation(context, player) = kFallAnimation;
    return true;
}
bool check_dig(Context &context, const TaskWorkHandle &, const Player &player) {
    // KnucklesCheckDig's whole body is gated on playerwk+0x04 equipment bit
    // 0x40; the preview's equipment word does not set that bit.
    if ((equipment(context, player) & kDigEquipment) == 0)
        return false;
    missing("native_knuckles_check_dig");
}
bool check_jump(Context &context, Primary task, const Player &) {
    // JumpAllowed returns zero under the task disable-control bit or when the
    // held word has no JumpButtons bit; the preview holds neither.
    if ((task.status & kDisableControl) != 0)
        return false;
    if ((held_buttons(context, task.player_index) & jump_buttons(context)) == 0)
        return false;
    missing("native_knuckles_check_jump");
}
bool check_grab(Context &context, Primary task, const TaskWorkHandle &) {
    // KnucklesCheckGrab tests GrabButtons before any holder query; the preview
    // holds no grab button.
    if ((held_buttons(context, task.player_index) & grab_buttons(context)) == 0)
        return false;
    missing("native_knuckles_check_grab");
}
bool check_attack(Context &context, Primary task) {
    // The attack checker tests the pad held word against the AttackButtons mask before
    // any store; the selection preview holds no attack button.
    if ((held_buttons(context, task.player_index) & attack_buttons(context)) == 0)
        return false;
    missing("native_knuckles_check_attack");
}
bool stage_pickup(Context &context, Primary, const TaskWorkHandle &, const Player &) {
    // The stage pickup owner returns zero outside the Chao stages before any other test.
    if (context.stage < 39 || context.stage > 42)
        return false;
    missing("native_knuckles_stage_pickup");
}
bool stage_action(Context &context, Primary, const TaskWorkHandle &, const Player &,
                  std::uint32_t) {
    // The stage action owner returns zero outside the Chao stages before any other test.
    if (context.stage < 39 || context.stage > 42)
        return false;
    missing("native_knuckles_stage_action");
}
// NOTSA: binds GetAnalog to the canonical recovered input owner. The source
// passes null angle and magnitude outputs, so only activity is returned.
bool analog_input(Context &context, Primary, const TaskWorkHandle &, const Player &) {
    if (!context.task || !context.task->primary_state)
        missing("native_knuckles_analog_primary");
    if (!context.input_runtime)
        missing("native_knuckles_analog_input_runtime");
    const auto result = get_player_input(input_task_view(*context.task->primary_state),
                                         *context.input_runtime, context.rendering.arithmetic(),
                                         nullptr, nullptr, {});
    if (!result)
        missing("native_knuckles_analog_input");
    return result.active.value_or(false);
}
// NOTSA: live player, event and scene owners for the direct-ahead child. The
// child runs after the parent callback returns, so this borrows the session
// owners directly, never the transient Context.
struct KnucklesDirectAheadCalls final : DirectAheadCalls {
    native::PlayerSystem &players;
    TaskScheduler &scheduler;
    character_pack::SceneState *scene;
    explicit KnucklesDirectAheadCalls(Context &context)
        : players(context.players), scheduler(context.scheduler), scene(&context.scene) {}
    DirectAheadPlayer player(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.primary.size())
            missing("native_knuckles_direct_ahead_player_index");
        const auto &primary = registry.primary[index];
        if (!primary)
            return {};
        const auto &motion = registry.motion[index];
        if (!motion)
            missing("native_knuckles_direct_ahead_player_motion");
        return {true, primary->orientation.angles[1], motion->target_yaw};
    }
    std::uint8_t event_flag(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.tasks.size())
            missing("native_knuckles_direct_ahead_player_index");
        // The source reads playertwp[index]->ewp (taskwk +0x3c), so borrow
        // the primary task's event owner rather than the playerwk block.
        const auto &task = registry.tasks[index];
        if (!task)
            missing("native_knuckles_direct_ahead_player_task");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("native_knuckles_direct_ahead_task_arena");
        return event_actions::look_mode(*arena, task->primary_work);
    }
    std::array<std::int32_t, 3> &object_angles(character_pack::ResourceId id) override {
        if (!scene)
            missing("native_knuckles_direct_ahead_scene");
        return scene->objects.object(id).rotation;
    }
    [[noreturn]] void unrecovered(std::uint8_t mode) override {
        missing("native_knuckles_direct_ahead_mode_" + std::to_string(mode));
    }
};
// NOTSA: the heat-attack child borrows the same session owners. The source
// stores a pointer to playerwk+0x86; the calls object instead resolves the
// live idle timer and the player's first collision center by player identity.
struct KnucklesHeatAttackCalls final : HeatAttackCalls {
    native::PlayerSystem &players;
    TaskScheduler &scheduler;
    native::Display &rendering;
    explicit KnucklesHeatAttackCalls(Context &context)
        : players(context.players), scheduler(context.scheduler),
          rendering(context.rendering) {}
    HeatAttackPlayer player(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.primary.size())
            missing("native_knuckles_heat_attack_player_index");
        if (!registry.primary[index])
            return {};
        auto &task = registry.tasks[index];
        if (!task)
            missing("native_knuckles_heat_attack_player_task");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("native_knuckles_heat_attack_task_arena");
        auto component = collision_component::component(*arena, task->primary_work);
        if (!component || component->info.empty())
            missing("native_knuckles_heat_attack_collision");
        return {true, component->info[0].center};
    }
    std::uint16_t &idle_timer(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.players.size())
            missing("native_knuckles_heat_attack_player_index");
        const auto &player = registry.players[index];
        if (!player)
            missing("native_knuckles_heat_attack_player_allocation");
        for (auto &work : players.knuckles_work)
            if (work.allocation == player->allocation)
                return work.idle_timer;
        missing("native_knuckles_heat_attack_idle_timer");
    }
    float sin(std::int32_t angle) override {
        const NinjaMath math(ninja_sine_table(), rendering.arithmetic());
        return math.sin(angle);
    }
    [[noreturn]] void particles_display(float) override {
        missing("native_knuckles_heat_attack_particles");
    }
    [[noreturn]] void aura_display(const NinjaVector &, float) override {
        missing("native_knuckles_heat_attack_aura");
    }
};
// NOTSA: Knuckles_ChildTaskA's imported face work and live owners for the
// shared CharacterInitializationEffect executor. The event-face request update
// and the morph tail stay named seams; the reaching preview only reaches the
// mode-zero original-object restore.
struct KnucklesEffectCalls final : character_initialization_effect::Calls {
    native::PlayerSystem &players;
    TaskScheduler &scheduler;
    native::KnucklesActorAssets *model;
    character_pack::SceneState *scene;
    bootstrap::State &bootstrap;
    fidelity::Context &arithmetic;
    explicit KnucklesEffectCalls(Context &context)
        : players(context.players), scheduler(context.scheduler),
          model(context.players.knuckles_assets.get()), scene(&context.scene),
          bootstrap(context.bootstrap), arithmetic(context.rendering.arithmetic()) {}
    character_initialization_effect::Handle object_slot(unsigned index) override {
        if (!model)
            missing("knuckles_initialization_effect_model");
        if (index < 54 || index > 56)
            missing("knuckles_initialization_effect_object_slot");
        return model->effect_objects[index - 54];
    }
    character_initialization_effect::Handle motion_slot(unsigned index) override {
        if (!model)
            missing("knuckles_initialization_effect_model");
        if (index != 0)
            missing("knuckles_initialization_effect_motion_slot");
        return model->effect_motion;
    }
    void set_object_sibling(character_initialization_effect::Handle object,
                            character_initialization_effect::Handle sibling) override {
        if (!scene)
            missing("knuckles_initialization_effect_scene");
        scene->objects.object(object).sibling = sibling;
    }
    bool player_present(unsigned index) override {
        auto &registry = players.registry;
        return index < registry.primary.size() && registry.primary[index] != nullptr;
    }
    void update_event_face(unsigned index) override {
        auto &registry = players.registry;
        // The effect executor indexes playertwp and reads its +0x3c event work,
        // so borrow the player's primary task work, not the playerwk allocation.
        if (index >= registry.primary.size() || !registry.primary[index] ||
            index >= registry.tasks.size() || !registry.tasks[index])
            missing("knuckles_initialization_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("knuckles_initialization_effect_event_arena");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("knuckles_initialization_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("knuckles_initialization_effect_event_work");
        event_face::Work work;
        if (!arena->read(event, kEventFaceOffset, &work, sizeof(work)))
            missing("knuckles_initialization_effect_event_face");
        event_face::PinnedServices services{&bootstrap.random_seed};
        event_face::update(work, services);
        if (!arena->write(event, kEventFaceOffset, &work, sizeof(work)))
            missing("knuckles_initialization_effect_event_face");
    }
    void store_player_face(unsigned index,
                           const character_initialization_effect::FaceWork *face) override {
        auto &registry = players.registry;
        if (index >= registry.players.size() || !registry.players[index])
            missing("knuckles_initialization_effect_player");
        auto &player = registry.players[index];
        if (!player->physics)
            missing("knuckles_initialization_effect_player_physics");
        player->physics->face_work = face;
    }
    character_initialization_effect::EventFace event_face(unsigned index) override {
        auto &registry = players.registry;
        // The executor's event face is playertwp[index]->ewp (taskwk +0x3c).
        if (index >= registry.primary.size() || !registry.primary[index] ||
            index >= registry.tasks.size() || !registry.tasks[index])
            missing("knuckles_initialization_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("knuckles_initialization_effect_event_arena");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("knuckles_initialization_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("knuckles_initialization_effect_event_work");
        std::array<std::uint8_t, 6> bytes{};
        if (!arena->read(event, kEventFaceOffset, bytes.data(), bytes.size()))
            missing("knuckles_initialization_effect_event_face");
        character_initialization_effect::EventFace face;
        face.last_face = bytes[0];
        face.face = bytes[1];
        face.frame_count = static_cast<std::int16_t>(
            static_cast<std::uint16_t>(bytes[2] | (bytes[3] << 8)));
        face.frame = static_cast<std::int16_t>(
            static_cast<std::uint16_t>(bytes[4] | (bytes[5] << 8)));
        return face;
    }
    character_initialization_effect::FaceTableRow
    face_table_row(character_initialization_effect::Handle table, std::uint8_t index) override {
        if (table == 0)
            return {};
        const auto rows = face_table::sequence(static_cast<std::uint16_t>(table - 1));
        if (index >= rows.count)
            return {};
        return {rows.data[index].frames, rows.data[index].next_face};
    }
    void apply_face_morph(const character_initialization_effect::FaceWork &face,
                          character_initialization_effect::Handle object) override {
        if (!scene)
            missing("knuckles_initialization_effect_scene");
        if (object == 0)
            missing("knuckles_initialization_effect_face_morph_object");
        std::int16_t node_index = 0;
        try {
            face_morph::morph_face_objects(object, face, node_index, scene->objects,
                                           scene->geometry, scene->geometry.pack(), arithmetic);
        } catch (const std::exception &) {
            missing("knuckles_initialization_effect_face_morph");
        }
    }

  private:
    static constexpr std::uint32_t kEventFaceOffset = 0x5c;
};
// NOTSA: Knuckles_ChildTaskB borrows the session scene, the player owner and
// the renderer's matrix/trig owners. KNUCKLES_MODELS 4 and 5 are the two
// original hand models and KNUCKLES_MODELS 6 the shared deformed copy; the
// source picks 4 or 5 from KNUCKLES_OBJECTS rows 0 and 1, as Tails_Jiggle_Main
// does, and the exec swaps object rows 49 and 50 onto the copy.
struct KnucklesChildBCalls final : ChildBCalls {
    native::PlayerSystem &players;
    character_pack::SceneState *scene;
    native::Display &rendering;
    struct Trig final : ChildBTrig {
        native::Display &rendering;
        explicit Trig(native::Display &rendering) : rendering(rendering) {}
        float cosine(std::int32_t angle) override {
            return NinjaMath(ninja_sine_table(), rendering.arithmetic()).cos(angle);
        }
    };
    Trig cosine_owner;
    explicit KnucklesChildBCalls(Context &context)
        : players(context.players), scene(&context.scene), rendering(context.rendering),
          cosine_owner(context.rendering) {}
    ChildBPlayer player(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.primary.size())
            missing("native_knuckles_child_b_player_index");
        if (!registry.primary[index])
            return {};
        if (!registry.motion[index])
            missing("native_knuckles_child_b_player_motion");
        const auto &speed = registry.motion[index]->motion.speed;
        return {true, {speed.x, speed.y, speed.z}, child_b_source(index)};
    }
    void deform(ChildBSource source, std::int32_t angle) override {
        auto &model = knuckles_assets();
        if (!scene)
            missing("native_knuckles_child_b_scene");
        const auto source_model = source == ChildBSource::first ? model.child_b_models[0]
                               : source == ChildBSource::second ? model.child_b_models[1]
                               : 0;
        if (!source_model)
            missing("native_knuckles_child_b_source_model");
        auto &geometry = scene->geometry;
        const auto descriptor = geometry.model(source_model);
        const auto destination = geometry.model(model.child_b_models[2]);
        if (!descriptor.points || !destination.points)
            missing("native_knuckles_child_b_model_points");
        auto &source_words = geometry.vector_words(descriptor.points);
        auto &destination_words = geometry.vector_words(destination.points);
        const auto count = descriptor.vertex_count;
        if (static_cast<std::size_t>(count) * 3 > source_words.size() ||
            static_cast<std::size_t>(count) * 3 > destination_words.size())
            missing("native_knuckles_child_b_point_extent");
        auto &primitives = rendering.matrix_primitives();
        auto &fp = rendering.arithmetic();
        NinjaMatrix full = primitives.unit_matrix();
        if (angle != 0)
            primitives.rotate_z(full, angle, fp);
        // The source shifts the stored signed angle for the two lower regions.
        const auto half_angle = angle >> 1;
        NinjaMatrix half = primitives.unit_matrix();
        if (half_angle != 0)
            primitives.rotate_z(half, half_angle, fp);
        const auto quarter_angle = angle >> 2;
        NinjaMatrix quarter = primitives.unit_matrix();
        if (quarter_angle != 0)
            primitives.rotate_z(quarter, quarter_angle, fp);
        for (std::uint32_t vertex = 0; vertex < count; ++vertex) {
            const auto x = point_word(source_words, vertex, 0);
            const auto y = point_word(source_words, vertex, 1);
            const auto z = point_word(source_words, vertex, 2);
            const auto region = child_b_region(x, y, z, fp);
            if (region == ChildBRegion::none)
                continue;
            const NinjaMatrix &matrix = region == ChildBRegion::full_angle ? full
                                     : region == ChildBRegion::half_angle ? half
                                                                          : quarter;
            // The source rotates about the (1, 3, 0) pivot because the matrix
            // has no translation column.
            const NinjaVector input{
                (fidelity::ExactFloat(fp, x) + 1.0f).rounded(),
                (fidelity::ExactFloat(fp, y) + 3.0f).rounded(), z};
            NinjaVector output{};
            const auto transform = primitives.calculate_vector(matrix, input, output, fp);
            if (!transform)
                missing("native_knuckles_child_b_transform");
            output.x = (fidelity::ExactFloat(fp, output.x) - 1.0f).rounded();
            output.y = (fidelity::ExactFloat(fp, output.y) - 3.0f).rounded();
            write_point(destination_words, vertex, output);
        }
    }
    void set_models_deformed() override {
        auto &model = knuckles_assets();
        if (!scene)
            missing("native_knuckles_child_b_scene");
        for (auto object : model.child_b_objects)
            scene->objects.object(object).model = model.child_b_models[2];
    }
    void set_models_original() override {
        auto &model = knuckles_assets();
        if (!scene)
            missing("native_knuckles_child_b_scene");
        scene->objects.object(model.child_b_objects[0]).model = model.child_b_models[0];
        scene->objects.object(model.child_b_objects[1]).model = model.child_b_models[1];
    }
    ChildBTrig &trig() override { return cosine_owner; }
    fidelity::Context &arithmetic() override { return rendering.arithmetic(); }

  private:
    native::KnucklesActorAssets &knuckles_assets() {
        if (!players.knuckles_assets)
            missing("native_knuckles_child_b_actor_assets");
        return *players.knuckles_assets;
    }
    // The source indexes knuckles_action[playerwk+0x124].actptr->object and
    // compares it with KNUCKLES_OBJECTS rows 0 and 1. The imported declarations,
    // animation table and actions give the same object identity.
    ChildBSource child_b_source(std::uint8_t index) {
        auto &registry = players.registry;
        if (index >= registry.players.size() || !registry.players[index])
            missing("native_knuckles_child_b_player_allocation");
        const auto &player = registry.players[index];
        if (!player->physics)
            missing("native_knuckles_child_b_player_physics");
        const auto &initialized = player_initialization::bind_initialized_player(player);
        auto &assets = knuckles_assets();
        if (!assets.animation_table || !players.knuckles_motion_assets)
            missing("native_knuckles_child_b_animation_assets");
        const auto &table = *assets.animation_table;
        const auto animation = initialized.requested_animation;
        const auto row = table.records.find(animation);
        if (row == table.records.end())
            missing("native_knuckles_child_b_animation_row");
        if (row->second.action.status != animation::ResourceStatus::Loaded)
            missing("native_knuckles_child_b_animation_action");
        const auto &resources = players.knuckles_motion_assets->resources();
        const auto action = resources.actions.find(row->second.action.identity);
        if (action == resources.actions.end() || !action->second.object.id)
            missing("native_knuckles_child_b_action_object");
        const auto object = static_cast<character_pack::ResourceId>(*action->second.object.id);
        if (object == assets.child_b_source_objects[0])
            return ChildBSource::first;
        if (object == assets.child_b_source_objects[1])
            return ChildBSource::second;
        return ChildBSource::none;
    }
    static float point_word(const std::vector<std::uint32_t> &words, std::uint32_t vertex,
                            unsigned component) {
        float value = 0;
        std::memcpy(&value, words.data() + static_cast<std::size_t>(vertex) * 3 + component,
                    sizeof(value));
        return value;
    }
    static void write_point(std::vector<std::uint32_t> &words, std::uint32_t vertex,
                            const NinjaVector &point) {
        const std::array<float, 3> components{point.x, point.y, point.z};
        std::memcpy(words.data() + static_cast<std::size_t>(vertex) * 3, components.data(),
                    sizeof(components));
    }
};
void initialize_auxiliary(Context &context, std::uint8_t index) {
    const auto created = context.scheduler.create_element(2, 2, collision_task);
    if (!created || !created.task)
        return;
    constexpr unsigned kDirectMotionBytes = 0x88;
    auto allocation = arena(context).allocate(kDirectMotionBytes);
    if (!allocation) {
        (void)context.scheduler.destroy_task(created.task);
        return;
    }
    created.task->motion_work = allocation.work;
    store_child_index(context, created.task, index);
    auto work = std::make_shared<CollisionTaskWork>();
    work->allocation = allocation.work;
    work->state.objects = assets(context).direct_ahead_objects;
    work->calls = std::make_shared<KnucklesDirectAheadCalls>(context);
    created.task->auxiliary_native_work = work;
}
character_pack::ObjectResource &equipment_object(Context &context, unsigned table_index) {
    if (table_index < 58 || table_index >= 74)
        missing("native_knuckles_equipment_object_row");
    return context.scene.objects.object(assets(context).equipment_objects[table_index - 58]);
}
character_pack::ResourceId equipment_model(Context &context, unsigned table_index) {
    if (table_index >= 23)
        missing("native_knuckles_equipment_model_row");
    return assets(context).equipment_models[table_index];
}
void stand_tail(Context &, const TaskWorkHandle &) { missing("native_knuckles_stand_tail"); }
void update_held_task(Context &, const TaskWorkHandle &) { missing("native_knuckles_held_task"); }
void update_collision_shape(Context &context, Primary view, const Player &player) {
    // Knuckles_CollisionShape: outside the glide animation range it enables
    // every collision record and rewrites the first damage byte; the glide
    // shape rewrite stays a seam below.
    const auto requested = requested_animation(context, player);
    if (requested >= kFirstGlideAnimation && requested <= kLastGlideAnimation)
        return;
    if (!has_collision(context, context.task->primary_work)) {
        if (requested == kGlideAnimation)
            missing("native_knuckles_collision_shape_info");
        return;
    }
    if (requested == kGlideAnimation)
        missing("native_knuckles_collision_shape_glide");
    constexpr std::uint32_t kEnabled = 16;
    collision_attributes(context, context.task->primary_work, 1) |= kEnabled;
    collision_attributes(context, context.task->primary_work, 2) |= kEnabled;
    collision_attributes(context, context.task->primary_work, 3) |= kEnabled;
    std::uint8_t low = 0;
    std::uint8_t klass = 0;
    if ((item_word(context, player) & kItemHighBit) != 0) {
        low = 3;
        klass = 3;
    } else if ((view.status & kStatusHighBit) != 0) {
        low = 1;
        klass = 1;
    } else if (view.mode == kPunchMode) {
        low = 3;
        klass = 1;
    } else if (view.mode == kDigMode) {
        klass = 1;
    }
    auto &damage = collision_info(context, context.task->primary_work, 0).damage;
    damage = static_cast<std::uint8_t>((klass << 2) | (damage & kDamageLowNibble) | low);
}
void update_reference_position(Context &context, Primary view) {
    auto &arithmetic = context.rendering.arithmetic();
    auto &reference = state(context).position_reference;
    const auto wrapped_x = wrap_reference_axis(context, view.position.x);
    const auto wrapped_z = wrap_reference_axis(context, view.position.z);
    const auto dx = fidelity::ExactFloat(arithmetic, view.position.x) - reference.x;
    const auto dy = fidelity::ExactFloat(arithmetic, view.position.y) - reference.y;
    const auto dz = fidelity::ExactFloat(arithmetic, view.position.z) - reference.z;
    // Named in source order because the two sides of + are not sequenced.
    const auto xx = dx * dx;
    const auto yy = dy * dy;
    const auto zz = dz * dz;
    const auto squared = ((xx + yy) + zz).rounded();
    const auto distance = fidelity::ExactFloat(arithmetic, squared).square_root();
    // The source stores the root before comparing the retained extended value,
    // then reloads the binary32 word for the near-distance decision and ramp.
    const auto stored_distance = distance.rounded();
    if (distance.compare(kReferenceMiddleDistance) == X87Comparison::less) {
        const auto stored = fidelity::ExactFloat(arithmetic, stored_distance);
        if (stored.compare(kReferenceNearDistance) == X87Comparison::less) {
            for (std::size_t index = 0; index < reference.levels.size(); ++index)
                reference.levels[index] =
                    (fidelity::ExactFloat(arithmetic, kReferenceLevels[index]) *
                     fidelity::ExactFloat(arithmetic, 0.0f))
                        .rounded();
            return;
        }
        const auto scale = (stored - kReferenceNearDistance) * kReferenceLevelRamp;
        for (std::size_t index = 0; index < reference.levels.size(); ++index)
            reference.levels[index] =
                (fidelity::ExactFloat(arithmetic, kReferenceLevels[index]) * scale).rounded();
        return;
    }
    const auto wrapped_distance =
        wrapped_offset_distance(context, view, wrapped_x, wrapped_z);
    if (wrapped_distance.compare(kReferenceWrappedFarDistance) != X87Comparison::less) {
        for (std::size_t index = 0; index < reference.levels.size(); ++index)
            reference.levels[index] = kReferenceLevels[index];
        return;
    }
    if (wrapped_distance.compare(kReferenceWrappedNearDistance) == X87Comparison::less) {
        for (std::size_t index = 0; index < reference.levels.size(); ++index)
            reference.levels[index] = kReferenceWrappedNearLevels[index];
        return;
    }
    for (std::size_t index = 0; index < reference.levels.size(); ++index)
        reference.levels[index] = kReferenceWrappedMiddleLevels[index];
}
bool is_in_death_zone(Context &context, Primary) {
    const auto stage_index = static_cast<std::uint8_t>(stage(context));
    if (stage_index >= kDeathZoneCharacters.size())
        missing("native_knuckles_death_zone_stage");
    const auto act_index = static_cast<std::uint8_t>(act(context));
    if (act_index >= kDeathZoneCharacters[stage_index].size())
        missing("native_knuckles_death_zone_act");
    const auto characters = kDeathZoneCharacters[stage_index][act_index];
    if (characters == 0)
        return false;
    const auto player_bit =
        std::uint32_t{1} << (static_cast<unsigned>(context.bootstrap.player_number) & 31U);
    if ((characters & player_bit) == 0)
        return true;
    // TestObjectIntersect is the source's remaining body for a matching record.
    // The native scene has no killing-collision object for the source pointer,
    // so the hit test is the explicit boundary.
    missing("native_knuckles_death_zone_intersection");
}
void other_player_position(Context &, std::uint8_t, std::int8_t, NinjaVector &) {
    missing("native_knuckles_player_position");
}
bool check_view(Context &context, Primary view, float radius) {
    auto &display = context.rendering;
    view_check::Services services{[&display](const NinjaVector &point) {
        return display.calculate_current_point(point);
    }};
    return view_check::check_view(view.position, radius, display.view_check_state(), services,
                                  display.arithmetic());
}
// NOTSA: one render-snapshot view over the display's existing owners.
render_snapshot::View render_view(Context &context) {
    return DisplayContext{context}.render_state();
}
object_draw::State draw_state(Context &context) { return DisplayContext{context}.draw_state(); }
void select_body_textures(Context &context) {
    // Characters_Knuckles holds the effects list first and the body list second;
    // the source selects texlist_knuckles, the KNUCKLES archive.
    constexpr std::uint8_t kKnucklesCharacter = 3;
    const auto &catalog = context.character_textures;
    if (!catalog.tables || catalog.count <= kKnucklesCharacter)
        missing("native_knuckles_display_texture_catalog");
    const auto &table = catalog.tables[kKnucklesCharacter];
    if (!table.entries)
        missing("native_knuckles_display_texture_table");
    for (std::size_t index = 0; index < table.count; ++index) {
        const auto &entry = table.entries[index];
        if (!entry.textures)
            break;
        if (entry.archive && *entry.archive == "KNUCKLES") {
            context.rendering.output().select_texture_list(*entry.textures);
            return;
        }
    }
    missing("native_knuckles_display_knuckles_texture_list");
}
void select_palette(Context &context, std::int32_t value) {
    if (!context.display_palette)
        missing("native_knuckles_display_palette_binding");
    context.display_palette(value);
}
void save_control(Context &context) { render_snapshot::save_control(render_view(context)); }
void set_control(Context &context, std::uint32_t value) {
    render_snapshot::set_control(render_view(context), value);
}
void restore_control(Context &context) { render_snapshot::load_control(render_view(context)); }
void set_white_material(Context &context) { DisplayContext{context}.material(); }
void reset_material(Context &context) { context.rendering.reset_material(); }
void push_current_frame(Context &context) {
    (void)DisplayContext{context}.matrices().push_current_frame();
}
void push_unit_frame(Context &context) {
    (void)DisplayContext{context}.matrices().push_unit_frame();
}
void pop_frame(Context &context) { DisplayContext{context}.matrices().end_frame(); }
void rotate(Context &context, Axis axis, std::int32_t angle) {
    auto &matrices = DisplayContext{context}.matrices();
    auto &matrix = matrices.current_matrix();
    switch (axis) {
    case Axis::X:
        matrices.rotate_x(matrix, angle, context.rendering.arithmetic());
        break;
    case Axis::Y:
        matrices.rotate_y(matrix, angle, context.rendering.arithmetic());
        break;
    case Axis::Z:
        matrices.rotate_z(matrix, angle, context.rendering.arithmetic());
        break;
    }
}
NinjaVector calculate_vector(Context &context, const NinjaVector &input) {
    auto &matrices = DisplayContext{context}.matrices();
    NinjaVector result{};
    if (!matrices.calculate_vector(matrices.current_matrix(), input, result,
                                   context.rendering.arithmetic()))
        missing("native_knuckles_display_vector_transform");
    return result;
}
void translate(Context &context, const NinjaVector &value) {
    auto &matrices = DisplayContext{context}.matrices();
    matrices.translate_matrix(matrices.current_matrix(), value, context.rendering.arithmetic());
}
void scale(Context &context, const NinjaVector &value) {
    auto &matrices = DisplayContext{context}.matrices();
    matrices.scale_matrix(matrices.current_matrix(), value.x, value.y, value.z,
                          context.rendering.arithmetic());
}
void set_z_compare(Context &context, std::uint32_t mode) {
    context.rendering.set_depth_comparison(mode);
}
void reset_z_compare(Context &context) { context.rendering.restore_depth_comparison(); }
void store_collision_center(Context &context, const TaskWorkHandle &primary_work,
                            const NinjaVector &value) {
    collision_info(context, primary_work, 0).center = value;
}
float player_height(Context &, const Player &player) {
    if (!player)
        missing("native_knuckles_display_player_parameters");
    return player->parameters.height;
}
std::int16_t animation_mode(Context &, const Player &player) {
    auto &value = physics(player).animation_mode;
    if (!value)
        missing("native_knuckles_display_animation_mode");
    return *value;
}
float animation_frame(Context &context, const Player &player) {
    animation::detail::NativeAccess access;
    auto fields =
        access.state(animation::View{physics(player), player_allocation(context, player)});
    if (!fields.frame)
        missing("native_knuckles_display_animation_frame");
    return *fields.frame;
}
std::uint16_t &display_counter(Context &context, const Player &player) {
    return extra(context, player).display_counter;
}
bool has_event_action(Context &context, const TaskWorkHandle &primary_work) {
    return event_actions::action_head(arena(context), primary_work) != nullptr;
}
bool paused(Context &context) {
    const auto mode = context.bootstrap.game_mode;
    return mode == 16 || mode == 25;
}
const animation::Table &animation_table(Context &context, const Player &player) {
    animation::View view{physics(player), player_allocation(context, player)};
    try {
        return animation::detail::NativeAccess{}.table(view, animation::Phase::None);
    } catch (const animation::Stop &) {
        missing("native_knuckles_display_animation_table");
    }
}
float animation_frame_count(Context &context, const Player &player,
                            std::uint16_t animation) {
    const auto &table = animation_table(context, player);
    const auto &resource = table.records.at(animation).action;
    if (resource.status == animation::ResourceStatus::Unavailable)
        missing(std::string("native_knuckles_display_animation_count_") +
                resource.unavailable_reason);
    if (resource.status == animation::ResourceStatus::KnownNull)
        return 0;
    if (!context.players.knuckles_motion_assets)
        missing("native_knuckles_display_motion_assets");
    const auto &resources = context.players.knuckles_motion_assets->resources();
    const auto &action = resources.actions.at(resource.identity);
    if (!action.motion.id)
        return 0;
    const auto count = resources.motions.at(*action.motion.id).frame_count;
    auto value = fidelity::ExactFloat(context.rendering.arithmetic(),
                                      static_cast<float>(static_cast<std::int32_t>(count)));
    if (static_cast<std::int32_t>(count) < 0)
        value = value + 4294967296.0f;
    return value.rounded();
}
// NOTSA: imported-action adapter for the animated model owner; the generated
// branch keeps its own seam.
class ImportedMotionView final : public animated_model::Motion {
  public:
    ImportedMotionView(const animation::Motion &motion, const animation::Resources &resources)
        : motion_(&motion), resources_(&resources) {}
    std::uint32_t frame_count() override { return motion_->frame_count; }
    std::uint16_t type() override { return motion_->type; }
    std::uint16_t interpolation() override { return motion_->input_function; }
    bool has_keys(unsigned node, unsigned channel) override {
        return nodes().at(node).keys.at(channel).id.has_value();
    }
    std::uint32_t key_count(unsigned node, unsigned channel) override {
        return nodes().at(node).counts.at(channel);
    }
    std::uint32_t key_word(unsigned node, unsigned channel, unsigned key, unsigned word) override {
        std::uint32_t result;
        const auto offset = std::size_t(key) * 16 + word * 4;
        const auto identity = nodes().at(node).keys.at(channel).id;
        if (!identity)
            missing("native_knuckles_display_motion_keys");
        const auto &keys = resources_->key_arrays.at(*identity);
        if (!keys.bytes || offset + 4 > keys.byte_extent ||
            keys.offset + offset + 4 > keys.bytes->size())
            missing("native_knuckles_display_motion_key_extent");
        std::memcpy(&result, keys.bytes->data() + keys.offset + offset, 4);
        return result;
    }

  private:
    const animation::Motion *motion_;
    const animation::Resources *resources_;
    const std::vector<animation::Node> &nodes() {
        if (!motion_->data.id)
            missing("native_knuckles_display_motion_data");
        return resources_->node_arrays.at(*motion_->data.id);
    }
};
void submit(Context &context, character_pack::ResourceId root, animated_model::Motion *motion,
            float frame) {
    if (!context.model_environment)
        missing("native_knuckles_display_model_environment");
    object_draw::Context draw{context.rendering, *context.model_environment};
    animated_model::action_clip_no_scale(root, motion, frame, draw.animated(),
                                         draw_state(context), draw);
}
void draw_table_action(Context &context, const Player &player, std::uint16_t animation,
                       float frame) {
    const auto &table = animation_table(context, player);
    const auto &resource = table.records.at(animation).action;
    if (!animated_model::drawing_enabled(draw_state(context)))
        return;
    if (resource.status == animation::ResourceStatus::Unavailable)
        missing(std::string("native_knuckles_display_action_") + resource.unavailable_reason);
    if (resource.status == animation::ResourceStatus::KnownNull) {
        submit(context, 0, nullptr, frame);
        return;
    }
    if (!context.players.knuckles_motion_assets)
        missing("native_knuckles_display_motion_assets");
    const auto &resources = context.players.knuckles_motion_assets->resources();
    const auto &action = resources.actions.at(resource.identity);
    if (!action.object.id || !action.motion.id) {
        submit(context, action.object.id ? static_cast<character_pack::ResourceId>(*action.object.id)
                                         : 0,
               nullptr, frame);
        return;
    }
    ImportedMotionView motion(resources.motions.at(*action.motion.id), resources);
    submit(context, static_cast<character_pack::ResourceId>(*action.object.id), &motion, frame);
}
[[noreturn]] void draw_event_model(Context &) { missing("native_knuckles_display_event_model"); }
[[noreturn]] void draw_generated_action(Context &, const Player &, float) {
    missing("native_knuckles_display_generated_action");
}
[[noreturn]] void dig_offset(Context &, Primary, const Player &, NinjaVector &) {
    missing("native_knuckles_display_dig_offset");
}
[[noreturn]] void kill_orientation(Context &, Primary, const Player &) {
    missing("native_knuckles_display_kill_orientation");
}
[[noreturn]] void cart_orientation(Context &, Primary, const Player &) {
    missing("native_knuckles_display_cart_orientation");
}

void destroy(Context &, const TaskHandle &) { missing("native_knuckles_destruct"); }
// NOTSA: the shared ground-physics adapter over the Knuckles task/player/motion/
// display owners. Every value is a borrow; a missing fact names its boundary.
namespace {
class KnucklesGroundAdapter {
  public:
    using Site = sonic::Site;
    using Operation = sonic::Operation;
    struct Reply {
        std::optional<std::uint32_t> value;
    };
    using Result = Reply;
    KnucklesGroundAdapter(Context &context, Primary, const TaskWorkHandle &, const Player &player)
        : context(context), record(player) {
        if (!context.task || !context.task->primary_state)
            missing("native_knuckles_ground_primary");
        if (!record || !record->physics)
            missing("native_knuckles_ground_player");
        if (!record->motion)
            missing("native_knuckles_ground_motion");
        if (!context.input_runtime)
            missing("native_knuckles_ground_input_runtime");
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
        if (!record || !record->physics)
            missing("native_knuckles_ground_player");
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
        if (!value || !value->physics)
            missing("native_knuckles_ground_player");
        return value->physics->motion.speed;
    }
    NinjaVector &world_speed() { return world().motion.speed; }
    std::uint32_t attributes(const Player &value) {
        if (!value || !value->physics)
            missing("native_knuckles_ground_player");
        return value->physics->attributes;
    }
    std::uint32_t attributes(const Player &value, Site) { return attributes(value); }
    std::uint32_t prior_attributes(const Player &value) {
        if (!value || !value->physics || !value->physics->prior_attributes)
            missing("native_knuckles_ground_prior_attributes");
        return *value->physics->prior_attributes;
    }
    std::uint32_t prior_attributes(const Player &value, Site) {
        return prior_attributes(value);
    }
    const NinjaVector &floor_normal(const Player &value, Site) {
        if (!value || !value->physics || !value->physics->floor_normal)
            missing("native_knuckles_ground_floor_normal");
        return *value->physics->floor_normal;
    }
    const NinjaVector &world_gravity(Site) { return gravity_value; }
    std::int32_t &target_yaw() { return world().target_yaw; }
    std::int32_t world_angle(unsigned axis, Site) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle)
            missing(axis == 0 ? "native_knuckles_ground_angle_x"
                              : "native_knuckles_ground_angle_z");
        return *angle;
    }
    void world_angle(unsigned axis, std::int32_t value) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle)
            missing(axis == 0 ? "native_knuckles_ground_angle_x"
                              : "native_knuckles_ground_angle_z");
        *angle = value;
    }
    void alignment(const Player &value, float alignment) {
        if (!value || !value->physics)
            missing("native_knuckles_ground_player");
        value->physics->dotp = alignment;
    }
    PlayerParameters &parameters(const Player &value, Site) {
        if (!value)
            missing("native_knuckles_ground_parameters");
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
        if (!result || !result.active)
            missing("native_knuckles_ground_input");
        return {*result.active, (result.outputs_written & 1) != 0, angle};
    }
    void require_angle(const Input &value, Site) {
        if (!value.angle_written)
            missing("native_knuckles_ground_input_angle");
    }
    std::array<std::int16_t, 2> raw_axes(Site) { missing("native_knuckles_ground_raw_axes"); }
    std::array<std::int32_t, 2> camera_angles(Site) {
        missing("native_knuckles_ground_camera_angles");
    }
    const CoordinateAxisConstants &axis() { return player_coordinate_axis_constants(); }
    double surface_angle_units() { return player_position_constants().angle_units; }
    double surface_positive_factor() { return player_position_constants().positive_factor; }
    std::int32_t project_angle(NinjaVector first, NinjaVector second, const NinjaVector &normal,
                               Site) {
        const auto result = projection_vector_angle(
            first, second, &normal, player_coordinate_axis_constants(),
            player_projection_angle_constants(), player_inverse_math(), fp());
        if (!result)
            missing("native_knuckles_ground_projection");
        return *result.angle;
    }
    void coordinate_result(const CoordinateResult &result, Site) {
        if (!result)
            missing("native_knuckles_ground_coordinate");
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
            missing("native_knuckles_ground_floor_angles");
        return *result.angles;
    }
    void reset_ground_direction(const Player &, Site) {
        missing("native_knuckles_ground_reset_direction");
    }
    void passive_rotation(const Player &, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_passive(owners, fp()))
            missing("native_knuckles_ground_passive_rotation");
    }
    void blended_rotation(const Player &, std::int32_t target, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_blended(owners, target, fp()))
            missing("native_knuckles_ground_blended_rotation");
    }
    void regular_rotation(const Player &, std::int32_t target, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_regular(owners, target, fp()))
            missing("native_knuckles_ground_regular_rotation");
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
} // namespace
// NOTSA: PGetRotation via the shared ground-input template.
void get_rotation(Context &context, Primary task, const TaskWorkHandle &motion,
                  const Player &player) {
    KnucklesGroundAdapter adapter(context, task, motion, player);
    (void)sonic::detail::ground_input(adapter);
}
// NOTSA: PGetAcceleration over the shared rotation owners.
void get_acceleration(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime)
        missing("native_knuckles_ground_acceleration_owner");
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
        missing("native_knuckles_ground_acceleration");
}
// NOTSA: PGetSpeed over the shared movement owner.
void get_speed(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime ||
        !context.task || !context.task->primary_state)
        missing("native_knuckles_ground_speed_owner");
    const auto result = run_player_movement(
        *context.task->primary_state, *context.input_runtime, player->motion->motion,
        *player->physics, player->parameters, context.rendering.player_coordinates(),
        player_floor_angle_constants(), player_inverse_math(), context.rendering.arithmetic());
    if (!result)
        missing("native_knuckles_ground_speed");
}
// NOTSA: PSetPosition over the shared set_player_position and position-scene
// owners. The collision work borrows the canonical primary allocation; the
// CharacterSelect preview has no loaded stage land table, so the empty
// landscape path runs the recovered initial/early exit.
std::int32_t set_position(Context &context, Primary, const TaskWorkHandle &,
                          const Player &player) {
    if (!player || !player->physics || !player->motion || !context.task ||
        !context.task->primary_state)
        missing("native_knuckles_ground_position_owner");
    PlayerTaskState &task = *context.task->primary_state;
    PlayerPhysicsState &body = *player->physics;
    PlayerMotionState &world = *player->motion;

    auto component = collision(context, context.task->primary_work);
    PlayerPositionCollisionScene scene;
    scene.task_collision = PositionResourceRef{std::size_t{0}};
    PositionCollisionWork own;
    own.flags = component->flags;
    own.hit_count = component->hit_count;
    own.my_info_index = component->own_number;
    own.info_count = component->info_count;
    own.info = PositionResourceRef{std::size_t{0}};
    if (component->other.lock()) {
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
    owners.player = &body;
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
    const auto result = set_player_position(task, &world, body, player->parameters, scene,
                                            player_position_constants(), player_rotation_constants(),
                                            runtime, callees, &coordinates, fp);
    if (!result)
        missing(seam ? seam : "native_knuckles_ground_position");
    if (!result.outcome)
        missing("native_knuckles_ground_position_outcome");
    return *result.outcome;
}
// NOTSA: PResetPosition via the shared copy-local-speed template.
void reset_position(Context &context, Primary primary, const TaskWorkHandle &motion,
                    const Player &player) {
    KnucklesGroundAdapter adapter(context, primary, motion, player);
    (void)sonic::detail::copy_local_speed(adapter);
}
// NOTSA: PResetAngle over the shared reset-angle owner. The source orientation
// is the task rotation; the transform callees are the canonical PConvertVector
// pair and the gravity targets are the bootstrap owner.
void reset_angle(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !context.task || !context.task->primary_state)
        missing("native_knuckles_fall_reset_angle_owner");
    ResetAngleCallees callees;
    callees.player_to_world = [&context](const PlayerOrientation *orientation, NinjaVector &vector,
                                         fidelity::Context &fp) {
        return context.rendering.player_coordinates().task_to_world(orientation, vector, fp);
    };
    callees.world_to_player = [&context](const PlayerOrientation &orientation, NinjaVector &vector,
                                         fidelity::Context &fp) {
        return context.rendering.player_coordinates().world_to_player(orientation, vector, fp);
    };
    auto &orientation = context.task->primary_state->orientation;
    switch (reset_player_angle(physics(player), player->parameters, orientation,
                               context.bootstrap.gravity_angle_x, context.bootstrap.gravity_angle_z,
                               callees, context.rendering.arithmetic())) {
    case ResetAngleResult::skipped:
    case ResetAngleResult::reset:
        return;
    case ResetAngleResult::unavailable_speed:
        missing("native_knuckles_fall_reset_angle_speed");
    case ResetAngleResult::unavailable_equipment:
        missing("native_knuckles_fall_reset_angle_equipment");
    case ResetAngleResult::unavailable_transform:
        missing("native_knuckles_fall_reset_angle_transform");
    }
}
// NOTSA: PResetAccelerationAir. The source declines while the signed player
// island number is not positive; the reached preview is zero, so it returns
// zero and PGetAccelerationAir runs. The positive-island body stays a seam.
std::int32_t reset_acceleration_air(Context &, Primary, const TaskWorkHandle &,
                                    const Player &player) {
    if (!player || !player->physics)
        missing("native_knuckles_fall_reset_acceleration_air_owner");
    const auto island = player_initialization::bind_underwater_player(player).island_number;
    if (static_cast<std::int16_t>(island) <= 0)
        return 0;
    missing("native_knuckles_fall_reset_acceleration_air_body");
}
// NOTSA: PGetAccelerationAir through the shared air-acceleration owner. The
// reached preview has clear gravity-flag and inactive input, so only the
// gravity term, world transform and inactive-input store are consumed.
void get_acceleration_air(Context &context, Primary, const TaskWorkHandle &,
                          const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime ||
        !context.task || !context.task->primary_state)
        missing("native_knuckles_fall_acceleration_air_owner");
    PlayerAccelerationRuntime runtime;
    const auto &gravity = context.bootstrap.gravity;
    runtime.world_gravity = NinjaVector{gravity[0], gravity[1], gravity[2]};
    runtime.input = *context.input_runtime;
    AirAccelerationCallees callees;
    callees.world_to_player = [&context](const PlayerOrientation &orientation, NinjaVector &vector,
                                         fidelity::Context &fp) {
        return context.rendering.player_coordinates().world_to_player(orientation, vector, fp);
    };
    const AirAccelerationConstants constants{0.0f}; // observed source zero word
    const auto result =
        get_player_acceleration_air(*context.task->primary_state, *player->motion, *player->physics,
                                    player->parameters, constants, runtime, callees,
                                    context.rendering.arithmetic());
    if (!result)
        missing("native_knuckles_fall_acceleration_air");
}
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t) {
    missing("native_knuckles_unrecovered_mode");
}
TaskHandle create_child_task(Context &context, unsigned kind, std::int32_t level,
                             std::uint8_t index) {
    TaskCallback callback = nullptr;
    std::uint32_t flags = 0;
    switch (kind) {
    case 0:
        flags = 2;
        callback = initialize_child_a;
        break;
    case 1:
        flags = 3;
        callback = child_b_task;
        break;
    case 2:
        flags = 2;
        callback = heat_attack_initialize;
        // The source stores a pointer to the player idle timer at primary
        // +0x10 for this child. The typed work resolves that live timer by
        // player identity instead of publishing a raw pointer.
        break;
    default:
        missing("native_knuckles_child_task_kind");
    }
    const auto created = context.scheduler.create_element(flags, level, callback);
    if (!created || !created.task)
        return {};
    store_child_index(context, created.task, index);
    if (kind == 0) {
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = std::make_shared<KnucklesEffectCalls>(context);
        created.task->auxiliary_native_work = work;
    } else if (kind == 1) {
        auto work = std::make_shared<ChildBTaskWork>();
        work->calls = std::make_shared<KnucklesChildBCalls>(context);
        created.task->auxiliary_native_work = work;
    } else if (kind == 2) {
        auto work = std::make_shared<HeatAttackTaskWork>();
        work->calls = std::make_shared<KnucklesHeatAttackCalls>(context);
        created.task->auxiliary_native_work = work;
    }
    return created.task;
}
TaskHandle create_radar_task(Context &context) {
    const auto created = context.scheduler.create_element(2, 6, unrecovered_radar);
    if (!created || !created.task)
        return {};
    return created.task;
}
} // namespace sadx::knuckles_selection
