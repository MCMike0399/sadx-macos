#include "engine/animated_model.hpp"
#include "engine/collision_component.hpp"
#include "engine/model_matrices.hpp"
#include "engine/render_state_snapshot.hpp"
#include "game/editor_state.hpp"
#include "game/game_mode.hpp"
#include "math/ninja_sine_table.hpp"
#include "player/animation/animation_native_access.hpp"
#include "player/model_motion_matrices.hpp"
#include "player/model_motion_source.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/event_face.hpp"
#include "player/face_morph.hpp"
#include "player/face_table.hpp"
#include "player/character_shadow.hpp"
#include "player/event_actions.hpp"
#include "player/event_model.hpp"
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
#include "runtime/native_display.hpp"
#include "runtime/native_player_system.hpp"
#include "runtime/native_sonic_fields.hpp"
#include "runtime/native_underwater_binding.hpp"
#include "runtime/object_draw_context.hpp"
#include <cstring>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace sadx::amy_selection {
namespace {
[[noreturn]] void missing(const std::string &boundary) { throw flow::UnrecoveredGameFlowCall(boundary.c_str()); }
TaskWorkArena &arena(Context &context) {
    const auto owner = context.scheduler.work_arena();
    if (!owner)
        missing("native_amy_task_arena");
    return *owner;
}
native::AmyActorAssets &assets(Context &context) {
    if (!context.players.amy_assets)
        missing("native_amy_actor_assets");
    return *context.players.amy_assets;
}
PlayerPhysicsState &physics(const Player &player) {
    if (!player || !player->physics)
        missing("native_amy_player_physics");
    return *player->physics;
}
std::shared_ptr<collision_component::Work> collision(Context &context,
                                                     const TaskWorkHandle &primary_work) {
    auto component = collision_component::component(arena(context), primary_work);
    if (!component)
        missing("native_amy_null_collision_component");
    return component;
}
collision_component::Info &collision_info(Context &context, const TaskWorkHandle &primary_work,
                                          unsigned record) {
    auto component = collision(context, primary_work);
    if (record >= component->info_count || record >= component->info.size())
        missing("native_amy_collision_info_record");
    return component->info[record];
}
// NOTSA: the typed free-work fields share the actual player allocation identity.
native::PlayerSystem::AmyExtraWork &extra_work(Context &context, const Player &player) {
    if (!player)
        missing("native_amy_null_player_free_work");
    for (auto &work : context.players.amy_work)
        if (work.allocation == player->allocation)
            return work;
    context.players.amy_work.push_back({player->allocation, 0, 0, 0, 0, 0});
    return context.players.amy_work.back();
}
constexpr unsigned kMotionPlayerField = 0, kCollisionField = 56;
constexpr std::uint8_t kSpecialBodyModeA = 17, kSpecialBodyModeB = 18;
constexpr std::uint16_t kPlayerFacingMask = 0x80;
// AmyPostDisplay/AmyPostShadow source literals.
constexpr std::uint16_t kHammerEquipment = 0x100;
constexpr std::uint16_t kPostShadowRequestA = 0x56;
constexpr std::uint16_t kPostShadowRequestB = 0x5a;
constexpr std::uint16_t kPostShadowRequestC = 0x5d;
constexpr std::uint16_t kPostShadowRequestD = 99;
constexpr std::uint16_t kStatusClearAttack = 0x0400;
constexpr std::uint16_t kItemHighBit = 0x8000;
constexpr std::uint8_t kPostShadowMode30 = 0x30;
constexpr std::uint8_t kDamageClassMask = 0xf0;
// NOTSA: store the source player-index byte into a created child's primary.
void store_child_index(Context &context, const TaskHandle &child, std::uint8_t index) {
    player_initialization::establish_zeroed_primary(context.scheduler, child);
    player_initialization::bind_primary_view(child).player_index = index;
}
} // namespace

// NOTSA: one display invocation borrows the captured renderer owners. The
// render-snapshot and animation state remain the Display's existing owners.
struct DisplayContext {
    Context &owner;
    explicit DisplayContext(Context &owner) : owner(owner) {}
    render_snapshot::View render_state() {
        auto &display = owner.rendering;
        return {display.render_snapshot_, display.control_3d_, display.constant_attribute_mask_,
                display.constant_attributes_};
    }
    auto &matrices() { return *owner.rendering.coordinates_; }
    auto &arithmetic() { return owner.rendering.arithmetic_; }
    void material() {
        auto &display = owner.rendering;
        render_snapshot::set_material(display.render_snapshot_, {1, 1, 1, 1}, display.queue_state_,
                                      display.queue_services(), display.arithmetic_);
    }
    object_draw::State draw_state() {
        auto &display = owner.rendering;
        return {display.fog_.special_flags,    display.fog_.active,
                display.queued_depth_,         display.frame_mode_.pending_logic_ticks,
                display.simple_model_enabled_, display.queue_state_.values.lighting_palette};
    }
    auto &animation_state() { return owner.rendering.animated_state_; }
};

ExtraView extra(Context &context, const Player &player) {
    auto &work = extra_work(context, player);
    return {work.display_target, work.display_current, work.byte_80, work.byte_81, work.byte_82};
}
Primary primary(Context &context, const TaskWorkHandle &work) {
    if (work != context.task->primary_work)
        missing("native_amy_primary_identity");
    return player_initialization::bind_primary_view(context.task);
}
Player player_for_motion(Context &context, const TaskWorkHandle &motion) {
    const auto reference = arena(context).reference(motion, kMotionPlayerField);
    if (!reference)
        missing("native_amy_motion_player_reference");
    if (!reference.work)
        return {};
    const auto found = context.players.registry.allocations.find(reference.work.get());
    if (found == context.players.registry.allocations.end())
        missing("native_amy_player_allocation_identity");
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
std::uint16_t &equipment(Context &, const Player &player) {
    auto &value = physics(player).equipment;
    if (!value)
        missing("native_amy_equipment");
    return *value;
}
std::uint16_t &item_word(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.item)
        missing("native_amy_item_word");
    return *fields.item;
}
std::uint16_t &wait_timer(Context &context) {
    try {
        return player_initialization::bind_wait_timer(context.task);
    } catch (const player_initialization::Error &) {
        missing("native_amy_wait_timer");
    }
}
bool has_held_task(Context &, const Player &player) {
    return bool(player_initialization::bind_initialized_player(player).held_task);
}
bool has_collision(Context &context, const TaskWorkHandle &primary_work) {
    const auto reference = arena(context).reference(primary_work, kCollisionField);
    if (!reference)
        missing("native_amy_collision_reference");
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
        missing("native_amy_collision_task_backlink");
    return player_initialization::bind_primary_view(task).rotation.at(axis);
}
float vertical_speed(Context &context, const TaskWorkHandle &motion) {
    if (motion != context.task->motion_work)
        missing("native_amy_motion_identity");
    return player_initialization::bind_existing_motion(context.task)->motion.speed.y;
}
float horizontal_speed(Context &context, const TaskWorkHandle &motion) {
    if (motion != context.task->motion_work)
        missing("native_amy_motion_identity");
    return player_initialization::bind_existing_motion(context.task)->motion.speed.x;
}
float player_radius(Context &, const Player &player) {
    if (!player)
        missing("native_amy_player_parameters");
    return player->parameters.rad;
}
TaskCallback display_callback(Context &context) {
    if (!context.display)
        missing("native_amy_display_callback");
    return context.display;
}
TaskCallback destructor_callback(Context &context) {
    if (!context.destructor)
        missing("native_amy_destructor_callback");
    return context.destructor;
}
fidelity::ExactFloat exact(Context &context, float value) {
    return {context.rendering.arithmetic(), value};
}
std::int32_t check_edit_mode(Context &context) {
    if (!context.editor_state)
        missing("native_amy_check_edit_mode");
    return editor::check_mode(*context.editor_state);
}
std::int16_t stage(Context &context) { return context.stage; }

void initialize_player(Context &context, std::int32_t index, const TaskHandle &task) {
    if (!context.players.gamma_assets)
        missing("native_amy_parameters");
    player_initialization::NativeAccess access(context.players.gamma_assets->parameters,
                                               context.bootstrap.event_work, context.auxiliary);
    Player record;
    player_initialization::initialize(
        index, task, player_initialization::bind_existing_motion(task), context.scheduler,
        context.players.registry, access, context.rendering.arithmetic(), record);
}
void bind_animation_table(Context &context, const Player &player) {
    const auto &table = assets(context).animation_table;
    if (!table || table->records.size() != 102)
        missing("native_amy_complete_animation_table");
    player_initialization::bind_initialized_player(player).animation_table = table;
}
void bind_weld_table(Context &context, const Player &player) {
    if (context.players.amy_weld.rows.size() != 18)
        missing("native_amy_imported_weld_table");
    player_initialization::bind_initialized_player(player).join_table = &context.players.amy_weld;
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
        missing("native_amy_character_texture_owner");
    regular_textures::load_character(character, context.character_textures, *context.texture_state,
                                     *context.texture_services);
}
void calculate_collision_range(Context &context, Primary) {
    if (!context.task)
        missing("native_amy_calculate_collision_range");
    auto work = collision(context, context.task->primary_work);
    collision_component::calculate_range(work.get(), context.rendering.arithmetic());
}
void enter_collision_list(Context &context, Primary view) {
    if (!context.task)
        missing("native_amy_null_collision_task");
    if (!context.collision_entries)
        missing("native_amy_collision_entries");
    auto work = collision(context, context.task->primary_work);
    collision_component::enter_list(*context.collision_entries, work, view.status, context.stage);
}
// NOTSA: native boundary for RunUnderwaterStuff; the shared product owner is
// native::run_underwater.
void underwater(Context &context, Primary primary, const TaskWorkHandle &motion_work,
                const Player &player) {
    if (motion_work != context.task->motion_work)
        missing("native_amy_motion_identity");
    auto &body = physics(player);
    native::run_underwater(context.players, context.rendering, context.task, primary, body, player);
}
void set_motion(Context &context, const Player &player) {
    if (!context.players.amy_motion_assets)
        missing("native_amy_set_motion");
    animation::View view{physics(player), player_allocation(context, player)};
    animation::Runtime runtime{&arena(context), context.players.amy_motion_assets->resources(),
                               &context.scene.objects};
    const auto result = animation::update(view, runtime, context.rendering.arithmetic());
    if (!result)
        missing("native_amy_set_motion_failed");
}
void join_vertices(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    auto &join_mode = player_initialization::bind_join_vertex_mode(player);
    const auto mode = join_mode;
    auto &table = physics(player).animation_tail.join_table;
    if (!table)
        missing("native_amy_weld_table_field");
    if (!*table)
        missing("native_amy_weld_null_table");
    if (mode == 1) {
        if (!context.model_matrices)
            missing("native_amy_join_vertices_model_matrices");
        if (!context.players.amy_motion_assets)
            missing("native_amy_join_vertices_motion_assets");
        if (!vertex_weld::run_active(**table, arena(context), context.scene, physics(player),
                                     *context.model_matrices, context.rendering.matrix_primitives(),
                                     context.players.amy_motion_assets->resources(),
                                     context.players.weld_matrices,
                                     context.rendering.arithmetic()))
            missing("native_amy_join_vertices_motion_source");
        return;
    }
    if (mode == 0) {
        vertex_weld::initialize(**table, arena(context), context.scene);
        join_mode = 1;
    } else {
        vertex_weld::restore(**table, arena(context), context.scene);
    }
}
// NOTSA: common-tail sibling selection. Row 36 receives row 37 unless the
// player facing byte's high bit selects row 38.
void update_tail_objects(Context &context, const Player &player) {
    const auto &objects = assets(context).tail_objects;
    auto &root = context.scene.objects.object(objects[0]);
    const auto side = (equipment(context, player) & kPlayerFacingMask) != 0 ? 2u : 1u;
    root.sibling = objects[side];
}
// NOTSA: the checker ABI reads Controllers[task.player_index].held against the
// source AttackButtons/JumpButtons/GrabButtons globals.
std::uint32_t held_buttons(Context &context, std::uint8_t index) {
    if (!context.held_buttons)
        missing("native_amy_held_buttons");
    return context.held_buttons(index);
}
std::uint32_t jump_buttons(Context &context) {
    if (!context.jump_buttons)
        missing("native_amy_jump_buttons");
    return context.jump_buttons();
}
std::uint32_t attack_buttons(Context &context) {
    if (!context.attack_buttons)
        missing("native_amy_attack_buttons");
    return context.attack_buttons();
}
std::uint32_t grab_buttons(Context &context) {
    if (!context.grab_buttons)
        missing("native_amy_grab_buttons");
    return context.grab_buttons();
}
void chao_setup(Context &, const TaskWorkHandle &, const Player &, std::uint8_t) {
    missing("native_amy_chao_setup");
}
// NOTSA: AmyCheckDamage. It returns zero when the player is absent, the task
// hurt bit (status&4) and the player attribute 0x10000 are both clear, or the
// mode is 0x30; the transition body stays a named seam.
bool check_damage(Context &, Primary task, const TaskWorkHandle &, const Player &player) {
    constexpr std::uint16_t kHurt = 4;
    constexpr std::uint32_t kDamageAttribute = 0x10000;
    constexpr std::uint8_t kNoDamageMode = 0x30;
    constexpr std::uint8_t kDamageModeA = 0x11, kDamageModeB = 0x12;
    if (!player)
        return false;
    if ((task.status & kHurt) == 0 && (physics(player).attributes & kDamageAttribute) == 0)
        return false;
    if (task.mode == kNoDamageMode)
        return false;
    if (task.mode == kDamageModeA || task.mode == kDamageModeB)
        missing("native_amy_check_damage_position_copy");
    missing("native_amy_check_damage_body");
}
void hurt_reaction(Context &, Primary, const Player &) {
    missing("native_amy_hurt_reaction");
}
void scatter_rings(Context &, std::uint8_t) { missing("native_amy_scatter_rings"); }
// NOTSA: AmyCheckNextAction. The recovered event-action prefix guards on the
// idle move mode and an active path link; the kNextAction flag selects a
// sub-mode through the source's two-level table. Only the reached sub-mode and
// the shared no-op entry are recovered; the rest stay named seams.
bool check_next_action(Context &context, Primary task, const Player &player,
                       const TaskWorkHandle &) {
    constexpr std::uint16_t kNextAction = 0x1000;
    constexpr std::uint16_t kEventRetainedFlags = 0xdaff; // byte taskwk+5 & 0xda
    constexpr std::uint8_t kEventMode = 0x2d;
    // Source taskwk+1 is a signed sub-mode byte; the entry prefix rejects
    // anything outside 1..50 before indexing the byte table.
    constexpr std::int8_t kFirstSubmode = 1, kLastSubmode = 50;
    // The reached sub-mode 12 stores MD_AMY_PLON and request zero, clears the
    // task pitch/roll and both speed owners, then takes the shared return-1
    // tail.
    constexpr std::uint8_t kPlonMode = 0x0d;
    constexpr std::uint16_t kTransitionStatus = 0x100;
    constexpr std::uint16_t kTransitionClear = 0x500; // the 0x100 and 0x400 pair
    constexpr std::uint16_t kPlonRetained = 0x2000;
    // The source's 50 sub-mode bytes index a 24-entry jump table. Entry 7 is
    // the reached PLON store; entry 23 is the shared "return zero" target.
    // Other entries name unrecovered transition bodies.
    constexpr std::array<std::uint8_t, 50> kSubmodeEntry{
        0x00, 0x17, 0x01, 0x02, 0x17, 0x03, 0x04, 0x01, 0x05, 0x17,
        0x06, 0x07, 0x17, 0x17, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d,
        0x0e, 0x0f, 0x17, 0x10, 0x17, 0x11, 0x17, 0x17, 0x17, 0x17,
        0x12, 0x17, 0x13, 0x17, 0x17, 0x17, 0x14, 0x17, 0x15, 0x17,
        0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x16};
    auto &memory = arena(context);
    const auto primary_work = context.task->primary_work;
    std::uint8_t move = 0;
    try {
        move = event_actions::move_mode(memory, primary_work);
    } catch (...) {
        missing("native_amy_check_next_action_event_mode");
    }
    if (move != 0)
        missing("native_amy_check_next_action_event_move");
    bool path = false;
    try {
        path = event_actions::has_path(memory, primary_work);
    } catch (...) {
        missing("native_amy_check_next_action_event_path");
    }
    if (path) {
        task.status = static_cast<std::uint16_t>(task.status & kEventRetainedFlags);
        task.mode = kEventMode;
        return true;
    }
    if ((task.status & kNextAction) == 0)
        return false;
    if (!context.task || !context.task->primary_state)
        missing("native_amy_check_next_action_submode_state");
    const auto stored = player_initialization::secondary_mode(*context.task->primary_state);
    if (!stored)
        missing("native_amy_check_next_action_submode_state");
    const auto submode = static_cast<std::int8_t>(*stored);
    if (submode < kFirstSubmode || submode > kLastSubmode)
        return false;
    switch (kSubmodeEntry[static_cast<std::size_t>(submode - kFirstSubmode)]) {
    case 7: // sub-mode 12
        if (!player || !player->motion)
            missing("native_amy_check_next_action_motion");
        task.mode = kPlonMode;
        requested_animation(context, player) = 0;
        task.rotation[0] = 0;
        task.rotation[2] = 0;
        clear_speed(&player->motion->motion, &physics(player).motion);
        if ((task.status & kTransitionStatus) != 0)
            task.status = static_cast<std::uint16_t>(task.status & ~kTransitionClear);
        task.status = static_cast<std::uint16_t>(task.status & ~kPlonRetained);
        return true;
    case 23: // shared no-op entry
        return false;
    default:
        missing("native_amy_check_next_action_submode");
    }
}
// NOTSA: AmyCheckFall. The low status bits select the fall/landing branches;
// the reached preview has them clear and stores MD_AMY_FALL plus request 0x12.
bool check_fall(Context &context, Primary task, const Player &player, const TaskWorkHandle &) {
    constexpr std::uint16_t kFallEntryStatus = 0x100;
    constexpr std::uint16_t kHoldingStatus = 0x800;
    constexpr std::uint8_t kFallMode = 8;
    constexpr std::uint8_t kSoftLandingMode = 5;
    constexpr std::uint16_t kFallAnimation = 0x12;
    if ((task.status & 3) != 0)
        return false;
    if ((task.status & kFallEntryStatus) != 0) {
        task.mode = kSoftLandingMode;
        return true;
    }
    if ((task.status & kHoldingStatus) != 0)
        missing("native_amy_check_fall_holding");
    task.mode = kFallMode;
    requested_animation(context, player) = kFallAnimation;
    return true;
}
bool check_drop_off(Context &context, Primary task, const Player &player) {
    // AmyCheckDropOff requires playerwk+0x80 == 1, then the attack or jump pad
    // bit. Mode zero clears that byte, so the drop-off body stays unreached.
    if (extra(context, player).byte_80 != 1)
        return false;
    if ((held_buttons(context, task.player_index) &
         (attack_buttons(context) | jump_buttons(context))) == 0)
        return false;
    missing("native_amy_check_drop_off_body");
}
bool check_drtk(Context &context, Primary task, const Player &player) {
    // AmyCheckDrtk returns 0 immediately when playerwk+0x80 == 1. Below that the
    // event-global read and the attack-pad gate decide; both stay a named seam
    // (the global has no native owner in this preview).
    if (extra(context, player).byte_80 == 1)
        return false;
    (void)task;
    missing("native_amy_check_drtk_body");
}
bool check_jump(Context &context, Primary task, const Player &) {
    // AmyCheckJump's JumpAllowed call returns zero under the disable-control bit
    // or when the held word has no JumpButtons bit; the preview holds neither.
    constexpr std::uint16_t kDisableControl = 0x4000;
    if ((task.status & kDisableControl) != 0)
        return false;
    if ((held_buttons(context, task.player_index) & jump_buttons(context)) == 0)
        return false;
    missing("native_amy_check_jump_allowed");
}
bool check_grab(Context &context, Primary task, const Player &, const TaskWorkHandle &) {
    // AmyCheckGrab tests GrabButtons before any holder query; the preview holds
    // no grab button.
    if ((held_buttons(context, task.player_index) & grab_buttons(context)) == 0)
        return false;
    missing("native_amy_check_grab_body");
}
bool check_handle(Context &context, Primary task, const Player &player, const TaskWorkHandle &) {
    // AmyCheckHandle needs the held attack bit and playerwk+0x82 bit 0.
    if ((held_buttons(context, task.player_index) & attack_buttons(context)) == 0)
        return false;
    if ((extra(context, player).byte_82 & 1) == 0)
        return false;
    missing("native_amy_check_handle_body");
}
bool check_balance(Context &context, Primary, const Player &player) {
    // AmyCheckBalance's first guard is playerwk+0x82 bit 1; the common tail
    // clears that byte at the end of every frame.
    if ((extra(context, player).byte_82 & 2) == 0)
        return false;
    missing("native_amy_check_balance_body");
}
bool check_hat(Context &context, Primary task, const Player &) {
    // AmyCheckHat starts with the held attack mask.
    if ((held_buttons(context, task.player_index) & attack_buttons(context)) == 0)
        return false;
    missing("native_amy_check_hat_body");
}
bool stage_pickup(Context &context, Primary, const TaskWorkHandle &, const Player &) {
    // The recovered owner returns zero outside the Chao stages.
    if (context.stage < 39 || context.stage > 42)
        return false;
    missing("native_amy_stage_pickup");
}
bool stage_action(Context &context, Primary, const TaskWorkHandle &, const Player &) {
    if (context.stage < 39 || context.stage > 42)
        return false;
    missing("native_amy_stage_action");
}
// NOTSA: binds GetAnalog to the canonical recovered input owner. The source
// passes null angle and magnitude outputs, so only activity is returned.
bool analog_input(Context &context, Primary) {
    if (!context.task || !context.task->primary_state)
        missing("native_amy_analog_primary");
    if (!context.input_runtime)
        missing("native_amy_analog_input_runtime");
    const auto result = get_player_input(input_task_view(*context.task->primary_state),
                                         *context.input_runtime, context.rendering.arithmetic(),
                                         nullptr, nullptr, {});
    if (!result)
        missing("native_amy_analog_input");
    return result.active.value_or(false);
}
// NOTSA: live player, event and imported sensor owners for AmyDirectAhead.
struct AmyDirectAheadCalls final : DirectAheadCalls {
    native::PlayerSystem &players;
    TaskScheduler &scheduler;
    character_pack::SceneState &scene;
    explicit AmyDirectAheadCalls(Context &context)
        : players(context.players), scheduler(context.scheduler), scene(context.scene) {}
    DirectAheadPlayer player(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.primary.size())
            missing("native_amy_direct_ahead_player_index");
        const auto &primary = registry.primary[index];
        if (!primary)
            return {};
        const auto &motion = registry.motion[index];
        if (!motion)
            missing("native_amy_direct_ahead_player_motion");
        return {true, primary->orientation.angles[1], motion->target_yaw};
    }
    std::uint8_t event_flag(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.tasks.size())
            missing("native_amy_direct_ahead_player_index");
        // The source reads playertwp[index]->ewp (taskwk +0x3c), so borrow
        // the primary task's event owner rather than the playerwk block.
        const auto &task = registry.tasks[index];
        if (!task)
            missing("native_amy_direct_ahead_player_task");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("native_amy_direct_ahead_task_arena");
        return event_actions::look_mode(*arena, task->primary_work);
    }
    std::array<std::int32_t, 3> &
    object_angles(character_pack::ResourceId id) override {
        return scene.objects.object(id).rotation;
    }
};
void setup_for_player(Context &context, std::uint8_t index) {
    // AmySetupForPlayer copies the static AMY_OBJECTS sensor identities; the
    // first copy clears bit 1 of that object's evaluation flags.
    const auto objects = assets(context).direct_ahead_objects;
    const auto created = context.scheduler.create_element(2, 2, direct_ahead_task);
    if (!created || !created.task)
        return;
    constexpr unsigned kDirectMotionBytes = 0x88;
    auto allocation = arena(context).allocate(kDirectMotionBytes);
    if (!allocation) {
        (void)context.scheduler.destroy_task(created.task);
        return;
    }
    auto work = std::make_shared<DirectAheadWork>();
    work->allocation = allocation.work;
    work->objects = objects;
    work->calls = std::make_shared<AmyDirectAheadCalls>(context);
    created.task->motion_work = allocation.work;
    store_child_index(context, created.task, index);
    created.task->auxiliary_native_work = work;
    auto &first = context.scene.objects.object(objects[0]);
    first.evaluation_flags &= ~2u;
}
void initialize_auxiliary_a(Context &context) {
    // Amy-only event task creation: current character, global mode and the
    // stage word must all match before any task is created.
    if (context.bootstrap.player_number != 5)
        return;
    const auto mode = static_cast<std::uint32_t>(context.bootstrap.game_mode);
    if (mode != 4 && mode != 5 && mode != 9)
        return;
    missing("native_amy_event_task");
}
void initialize_auxiliary_b(Context &context) { context.players.amy_event_word = 0; }
void initialize_auxiliary_c(Context &context) {
    // Stage-event table scan: no entry matches the CharacterSelect stage word.
    constexpr std::array<std::uint16_t, 3> kStageWords{0x0a00, 0x0a00, 0x0301};
    const auto stage_word = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(context.stage) << 8) |
        static_cast<std::uint16_t>(context.act));
    for (const auto entry : kStageWords)
        if (entry == stage_word)
            missing("native_amy_stage_event");
}
void initialize_auxiliary_d(Context &context) {
    // Amy-only stage list task creation; the character gate runs first.
    if (context.bootstrap.player_number != 5)
        return;
    missing("native_amy_stage_list_task");
}
void initialize_auxiliary_e(Context &context) {
    // One stage word creates its task; CharacterSelect matches none.
    constexpr std::uint16_t kEventStageWord = 0x0c00;
    const auto stage_word = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(context.stage) << 8) |
        static_cast<std::uint16_t>(context.act));
    if (stage_word == kEventStageWord)
        missing("native_amy_stage_event_task");
}
void stand_tail(Context &, const TaskWorkHandle &) { missing("native_amy_stand_tail"); }
void post_display(Context &context, const TaskWorkHandle &) {
    // The hammer-matrix update runs only with the equipment bit set on a
    // non-catch-up tick; the preview equipment word is clear.
    const auto player = player_for_motion(context, context.task->motion_work);
    if (!player || (equipment(context, player) & kHammerEquipment) == 0 ||
        context.rendering.pending_logic_ticks() != 0)
        return;
    missing("native_amy_post_display_matrix");
}
void update_held_task(Context &, const TaskWorkHandle &) { missing("native_amy_held_task"); }
void post_shadow(Context &context) {
    // Collision-info adjustments after CharacterShadow; the special
    // animation matrix work stays a seam for its four reqactions.
    auto view = player_initialization::bind_primary_view(context.task);
    const auto player = player_for_motion(context, context.task->motion_work);
    const auto requested = requested_animation(context, player);
    if (requested == kPostShadowRequestA || requested == kPostShadowRequestB ||
        requested == kPostShadowRequestC || requested == kPostShadowRequestD)
        missing("native_amy_post_shadow_matrix");
    if (!has_collision(context, context.task->primary_work))
        return;
    collision_attributes(context, context.task->primary_work, 1) |= 16;
    view.status = view.status & ~kStatusClearAttack;
    const bool item_high = (item_word(context, player) & kItemHighBit) != 0;
    const std::uint8_t low = item_high ? 3 : 0;
    const std::uint8_t klass = item_high ? 3 : (view.mode == kPostShadowMode30 ? 1 : 0);
    auto &damage = collision_info(context, context.task->primary_work, 0).damage;
    damage = static_cast<std::uint8_t>((klass << 2) | (damage & kDamageClassMask) | low);
}
void finish_frame(Context &context) { context.players.amy_finish_word = 0; }
void set_z_compare(Context &context, std::uint32_t mode) {
    context.rendering.set_depth_comparison(mode);
}
void reset_z_compare(Context &context) { context.rendering.restore_depth_comparison(); }
std::int32_t event_cancel(Context &context) {
    return selection_player_queries::event_cancel(context.bootstrap.cutscene_task);
}
std::uint16_t animation_mode(Context &, const Player &player) {
    auto &value = physics(player).animation_mode;
    if (!value)
        missing("native_amy_display_animation_mode");
    return static_cast<std::uint16_t>(*value);
}
float animation_frame(Context &context, const Player &player) {
    animation::View view{physics(player), player_allocation(context, player)};
    auto fields = animation::detail::NativeAccess{}.state(view);
    if (!fields.frame)
        missing("native_amy_display_animation_frame");
    return *fields.frame;
}
float player_height(Context &, const Player &player) {
    if (!player)
        missing("native_amy_display_player_height");
    return player->parameters.height;
}
bool has_event_action(Context &context, const TaskWorkHandle &primary_work) {
    return event_actions::action_head(arena(context), primary_work) != nullptr;
}
character_pack::ObjectResource &tail_sibling(Context &context) {
    auto &row = context.scene.objects.object(assets(context).tail_objects[0]);
    if (!row.sibling)
        missing("native_amy_display_tail_sibling");
    return context.scene.objects.object(row.sibling);
}
character_pack::ObjectResource &tail_sibling_child(Context &context) {
    auto &sibling = tail_sibling(context);
    if (!sibling.child)
        missing("native_amy_display_tail_child");
    return context.scene.objects.object(sibling.child);
}
void select_palette(Context &context, std::int32_t value) {
    if (!context.display_palette)
        missing("native_amy_display_palette_binding");
    context.display_palette(value);
}
void select_body_textures(Context &context) {
    constexpr unsigned kAmy = 5;
    const auto &catalog = context.character_textures;
    if (!catalog.tables || catalog.count <= kAmy)
        missing("native_amy_display_texture_catalog");
    const auto &table = catalog.tables[kAmy];
    if (!table.entries || table.count == 0 || !table.entries[0].textures ||
        !table.entries[0].archive || *table.entries[0].archive != "AMY")
        missing("native_amy_display_amy_texture_list");
    context.rendering.output().select_texture_list(*table.entries[0].textures);
}
void save_control(Context &context) {
    render_snapshot::save_control(DisplayContext{context}.render_state());
}
void set_control(Context &context, std::uint32_t value) {
    render_snapshot::set_control(DisplayContext{context}.render_state(), value);
}
void restore_control(Context &context) {
    render_snapshot::load_control(DisplayContext{context}.render_state());
}
void set_white_material(Context &context) { DisplayContext{context}.material(); }
void restore_material(Context &context) { context.rendering.reset_material(); }
void push_current_frame(Context &context) {
    (void)DisplayContext{context}.matrices().push_current_frame();
}
void push_unit_frame(Context &context) {
    (void)DisplayContext{context}.matrices().push_unit_frame();
}
void pop_frame(Context &context) { DisplayContext{context}.matrices().end_frame(); }
void rotate(Context &context, Axis axis, std::int32_t angle) {
    DisplayContext display{context};
    auto &matrix = display.matrices().current_matrix();
    switch (axis) {
    case Axis::X:
        display.matrices().rotate_x(matrix, angle, display.arithmetic());
        break;
    case Axis::Y:
        display.matrices().rotate_y(matrix, angle, display.arithmetic());
        break;
    case Axis::Z:
        display.matrices().rotate_z(matrix, angle, display.arithmetic());
        break;
    default:
        missing("native_amy_display_rotation_axis");
    }
}
NinjaVector calculate_vector(Context &context, const NinjaVector &input) {
    DisplayContext display{context};
    NinjaVector result{};
    if (!display.matrices().calculate_vector(display.matrices().current_matrix(), input, result,
                                             display.arithmetic()))
        missing("native_amy_display_vector_transform");
    return result;
}
void translate(Context &context, const NinjaVector &value) {
    DisplayContext display{context};
    display.matrices().translate_matrix(display.matrices().current_matrix(), value,
                                        display.arithmetic());
}
void scale(Context &context, const NinjaVector &value) {
    DisplayContext display{context};
    display.matrices().scale_matrix(display.matrices().current_matrix(), value.x, value.y, value.z,
                                    display.arithmetic());
}
void store_collision_center(Context &context, const TaskWorkHandle &primary_work,
                            const NinjaVector &value) {
    auto work = collision(context, primary_work);
    if (work->info.empty())
        missing("native_amy_display_collision_record");
    work->info[0].center = value;
}
namespace {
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
            missing("native_amy_display_motion_keys");
        const auto &keys = resources_->key_arrays.at(*identity);
        if (!keys.bytes || offset + 4 > keys.byte_extent ||
            keys.offset + offset + 4 > keys.bytes->size())
            missing("native_amy_display_motion_key_extent");
        std::memcpy(&result, keys.bytes->data() + keys.offset + offset, 4);
        return result;
    }

  private:
    const animation::Motion *motion_;
    const animation::Resources *resources_;
    const std::vector<animation::Node> &nodes() {
        if (!motion_->data.id)
            missing("native_amy_display_motion_data");
        return resources_->node_arrays.at(*motion_->data.id);
    }
};
void submit(Context &context, character_pack::ResourceId root, animated_model::Motion *motion,
            float frame) {
    if (!context.model_environment)
        missing("native_amy_display_model_environment");
    object_draw::Context draw{context.rendering, *context.model_environment};
    animated_model::action_clip_no_scale(root, motion, frame, draw.animated(),
                                         DisplayContext{context}.draw_state(), draw);
}
} // namespace
void draw_action(Context &context, const Player &player, std::uint16_t animation, float frame) {
    animation::View view{physics(player), player_allocation(context, player)};
    const animation::Table *content;
    try {
        content = &animation::detail::NativeAccess{}.table(view, animation::Phase::None);
    } catch (const animation::Stop &) {
        missing("native_amy_display_animation_table");
    }
    const auto &resource = content->records.at(animation).action;
    if (!animated_model::drawing_enabled(DisplayContext{context}.draw_state()))
        return;
    if (resource.status == animation::ResourceStatus::Unavailable)
        missing("native_amy_display_action_" + resource.unavailable_reason);
    if (resource.status == animation::ResourceStatus::KnownNull) {
        submit(context, 0, nullptr, frame);
        return;
    }
    if (!context.players.amy_motion_assets)
        missing("native_amy_display_animation_runtime");
    const auto &resources = context.players.amy_motion_assets->resources();
    const auto &action = resources.actions.at(resource.identity);
    if (!action.object.id || !action.motion.id) {
        submit(context,
               action.object.id ? static_cast<character_pack::ResourceId>(*action.object.id) : 0,
               nullptr, frame);
        return;
    }
    ImportedMotionView motion(resources.motions.at(*action.motion.id), resources);
    submit(context, static_cast<character_pack::ResourceId>(*action.object.id), &motion, frame);
}
namespace {
// NOTSA: the transition-frame generated action read through the recovered
// allocated-action layout. Per-node channel words reference key arrays and the
// per-channel counts live in the node header; the recovered ds_ActionClipNoScale
// consumes them exactly as the imported ActionClip does.
class GeneratedMotion final : public animated_model::Motion {
  public:
    GeneratedMotion(const PlayerAnimationAllocatedAction &action, TaskWorkArena &arena)
        : action_(action), arena_(arena) {}
    std::uint32_t frame_count() override {
        const auto &motion = value();
        if (!motion.frame_count) missing("native_amy_generated_frame_count");
        return *motion.frame_count;
    }
    std::uint16_t type() override { return value().type.value_or(0); }
    std::uint16_t interpolation() override {
        const auto &motion = value();
        if (!motion.input_function) missing("native_amy_generated_interpolation");
        return *motion.input_function;
    }
    bool has_keys(unsigned node, unsigned channel) override {
        return bool(channel_keys(node, channel));
    }
    std::uint32_t key_count(unsigned node, unsigned channel) override {
        const auto &motion = value();
        if (!motion.data) missing("native_amy_generated_data");
        const auto three_channels = (motion.type.value_or(0) & 4U) != 0;
        const unsigned stride = three_channels ? 24U : 16U;
        const unsigned count_offset =
            node * stride + (three_channels ? 12U : 8U) + channel * 4U;
        std::uint32_t count = 0;
        if (!arena_.read(*motion.data, count_offset, &count, sizeof(count)))
            missing("native_amy_generated_key_count");
        return count;
    }
    std::uint32_t key_word(unsigned node, unsigned channel, unsigned key, unsigned word) override {
        const auto keys = channel_keys(node, channel);
        if (!keys) missing("native_amy_generated_keys");
        std::uint32_t result = 0;
        if (!arena_.read(keys, std::size_t(key) * 16 + word * 4, &result, sizeof(result)))
            missing("native_amy_generated_key_word");
        return result;
    }

  private:
    const PlayerAnimationAllocatedMotion &value() {
        if (!action_.motion || !*action_.motion) missing("native_amy_generated_motion");
        return **action_.motion;
    }
    TaskWorkHandle channel_keys(unsigned node, unsigned channel) {
        const auto &motion = value();
        if (!motion.data) missing("native_amy_generated_data");
        const unsigned stride = (motion.type.value_or(0) & 4U) ? 24U : 16U;
        const auto reference = arena_.reference(*motion.data, node * stride + channel * 4U);
        return reference ? reference.work : TaskWorkHandle{};
    }
    const PlayerAnimationAllocatedAction &action_;
    TaskWorkArena &arena_;
};
} // namespace
// NOTSA: the transition frame draws the allocated generated action through the
// recovered ds_ActionClipNoScale. The object, allocated motion and arena key
// layout are the live owners the animation update built.
void draw_generated_action(Context &context, const Player &player, float frame) {
    animation::View view{physics(player), player_allocation(context, player)};
    auto fields = animation::detail::NativeAccess{}.state(view);
    if (!fields.buffer || !*fields.buffer)
        missing("native_amy_generated_action_buffer");
    const auto &action = **fields.buffer;
    if (!action.object || !action.object->id)
        missing("native_amy_generated_action_object");
    const auto root = static_cast<character_pack::ResourceId>(*action.object->id);
    GeneratedMotion motion(action, arena(context));
    submit(context, root, &motion, frame);
}
namespace {
// NOTSA: binds the shared event-model body to Amy's display owners. The event
// node carries imported identity pairs, so the reached pose uses the same
// animated-model renderer as the installed table action.
class EventModelCalls final : public event_model::Services {
  public:
    explicit EventModelCalls(Context &context) : context_(context) {}
    void select_textures(texture_lifetime::List &list) override {
        context_.rendering.output().select_texture_list(list);
    }
    void select_light(std::int32_t light) override { select_palette(context_, light); }
    std::uint32_t motion_frame_count(character_pack::ResourceId motion) override {
        return find_motion(motion).frame_count;
    }
    void draw_pose(character_pack::ResourceId object, character_pack::ResourceId motion,
                   float frame, std::uint32_t flags) override {
        // late_Action and late_ActionMesh carry other queue flags; the reached
        // single PLON pose is the flag-zero late_ActionEx shape.
        if (flags != 0)
            missing("native_amy_display_event_flags");
        ImportedMotionView view(find_motion(motion), motion_resources());
        submit(context_, object, &view, frame);
    }
    [[noreturn]] void unrecovered(const char *reason) override { missing(reason); }

  private:
    const animation::Motion &find_motion(character_pack::ResourceId motion) {
        const auto &resources = motion_resources();
        const auto found = resources.motions.find(static_cast<std::size_t>(motion));
        if (found == resources.motions.end())
            missing("native_amy_display_event_motion");
        return found->second;
    }
    const animation::Resources &motion_resources() {
        if (!context_.players.amy_motion_assets)
            missing("native_amy_display_event_assets");
        return context_.players.amy_motion_assets->resources();
    }
    Context &context_;
};
} // namespace
void draw_event_model(Context &context) {
    if (!context.task || !context.task->primary_work)
        missing("native_amy_display_event_primary");
    event_model::Inputs inputs;
    inputs.missed_frames = context.rendering.pending_logic_ticks() != 0;
    inputs.loop_count = context.rendering.logic_increment();
    EventModelCalls calls{context};
    event_model::draw_event_model(arena(context), context.task->primary_work, calls, inputs);
}
bool special_body(Context &context, std::uint8_t mode) {
    // The source draws AMY_ACTIONS[75] for modes 17/18 and AMY_ACTIONS[74] for
    // the free-byte-1 pose. Both declaration rows are unavailable in the
    // imported pack; mode 1 (the reached preview) returns without a draw.
    auto fields = extra(context, player_for_motion(context, context.task->motion_work));
    if (mode == kSpecialBodyModeA || mode == kSpecialBodyModeB || fields.byte_80 == 1)
        missing("native_amy_display_special_body");
    return false;
}
bool paused(Context &context) {
    const auto mode = context.bootstrap.game_mode;
    return mode == 16 || mode == 25;
}
// NOTSA: the direct source call uses the shared native DrawCharacterShadow
// body; the unrecovered land walk is not part of this call.
void draw_character_shadow(Context &context, const Player &player, const TaskHandle &object) {
    // The source gate precedes any shadowwk read; keep it ahead of the binding.
    if (context.rendering.pending_logic_ticks() != 0)
        return;
    auto &state = physics(player);
    const auto field = [](auto &value, const char *boundary) -> auto & {
        if (!value)
            missing(boundary);
        return *value;
    };
    namespace shadow = sadx::character_shadow;
    shadow::ShadowWork work{
        field(state.shadow_angle_x, "native_amy_display_shadow_angle_x"),
        field(state.shadow_angle_z, "native_amy_display_shadow_angle_z"),
        state.shadow_attributes_top,
        field(state.shadow_attributes_bottom, "native_amy_display_shadow_attributes_bottom"),
        field(state.shadow_top_y, "native_amy_display_shadow_top_y"),
        field(state.shadow_bottom_y, "native_amy_display_shadow_bottom_y"),
        field(state.shadow_prior_attributes_top, "native_amy_display_shadow_prior_top"),
        field(state.shadow_prior_attributes_bottom, "native_amy_display_shadow_prior_bottom"),
        field(state.shadow_scale, "native_amy_display_shadow_scale")};
    const auto primary = player_initialization::bind_primary_view(object);
    const shadow::Body body{primary.position.x, primary.position.y, primary.position.z,
                            primary.rotation[1], primary.player_index};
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

void destroy(Context &, const TaskHandle &) { missing("native_amy_destruct"); }
// NOTSA: the shared ground-physics adapter over the Amy task/player/motion/
// display owners. Every value is a borrow; a missing fact names its boundary.
namespace {
class AmyGroundAdapter {
  public:
    using Site = sonic::Site;
    using Operation = sonic::Operation;
    struct Reply {
        std::optional<std::uint32_t> value;
    };
    using Result = Reply;
    AmyGroundAdapter(Context &context, Primary, const TaskWorkHandle &, const Player &player)
        : context(context), record(player) {
        if (!context.task || !context.task->primary_state) missing("native_amy_ground_primary");
        if (!record || !record->physics) missing("native_amy_ground_player");
        if (!record->motion) missing("native_amy_ground_motion");
        if (!context.input_runtime) missing("native_amy_ground_input_runtime");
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
        if (!record || !record->physics) missing("native_amy_ground_player");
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
        if (!value || !value->physics) missing("native_amy_ground_player");
        return value->physics->motion.speed;
    }
    NinjaVector &world_speed() { return world().motion.speed; }
    std::uint32_t attributes(const Player &value) {
        if (!value || !value->physics) missing("native_amy_ground_player");
        return value->physics->attributes;
    }
    std::uint32_t attributes(const Player &value, Site) { return attributes(value); }
    std::uint32_t prior_attributes(const Player &value) {
        if (!value || !value->physics || !value->physics->prior_attributes)
            missing("native_amy_ground_prior_attributes");
        return *value->physics->prior_attributes;
    }
    std::uint32_t prior_attributes(const Player &value, Site) {
        return prior_attributes(value);
    }
    const NinjaVector &floor_normal(const Player &value, Site) {
        if (!value || !value->physics || !value->physics->floor_normal)
            missing("native_amy_ground_floor_normal");
        return *value->physics->floor_normal;
    }
    const NinjaVector &world_gravity(Site) { return gravity_value; }
    std::int32_t &target_yaw() { return world().target_yaw; }
    std::int32_t world_angle(unsigned axis, Site) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle) missing(axis == 0 ? "native_amy_ground_angle_x"
                                      : "native_amy_ground_angle_z");
        return *angle;
    }
    void world_angle(unsigned axis, std::int32_t value) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle) missing(axis == 0 ? "native_amy_ground_angle_x"
                                      : "native_amy_ground_angle_z");
        *angle = value;
    }
    void alignment(const Player &value, float alignment) {
        if (!value || !value->physics) missing("native_amy_ground_player");
        value->physics->dotp = alignment;
    }
    PlayerParameters &parameters(const Player &value, Site) {
        if (!value) missing("native_amy_ground_parameters");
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
        if (!result || !result.active) missing("native_amy_ground_input");
        return {*result.active, (result.outputs_written & 1) != 0, angle};
    }
    void require_angle(const Input &value, Site) {
        if (!value.angle_written) missing("native_amy_ground_input_angle");
    }
    std::array<std::int16_t, 2> raw_axes(Site) { missing("native_amy_ground_raw_axes"); }
    std::array<std::int32_t, 2> camera_angles(Site) {
        missing("native_amy_ground_camera_angles");
    }
    const CoordinateAxisConstants &axis() { return player_coordinate_axis_constants(); }
    double surface_angle_units() { return player_position_constants().angle_units; }
    double surface_positive_factor() { return player_position_constants().positive_factor; }
    std::int32_t project_angle(NinjaVector first, NinjaVector second, const NinjaVector &normal,
                               Site) {
        const auto result = projection_vector_angle(
            first, second, &normal, player_coordinate_axis_constants(),
            player_projection_angle_constants(), player_inverse_math(), fp());
        if (!result) missing("native_amy_ground_projection");
        return *result.angle;
    }
    void coordinate_result(const CoordinateResult &result, Site) {
        if (!result) missing("native_amy_ground_coordinate");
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
            missing("native_amy_ground_floor_angles");
        return *result.angles;
    }
    void reset_ground_direction(const Player &, Site) {
        missing("native_amy_ground_reset_direction");
    }
    void passive_rotation(const Player &, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_passive(owners, fp()))
            missing("native_amy_ground_passive_rotation");
    }
    void blended_rotation(const Player &, std::int32_t target, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_blended(owners, target, fp()))
            missing("native_amy_ground_blended_rotation");
    }
    void regular_rotation(const Player &, std::int32_t target, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_regular(owners, target, fp()))
            missing("native_amy_ground_regular_rotation");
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
    AmyGroundAdapter adapter(context, task, motion, player);
    (void)sonic::detail::ground_input(adapter);
}
// NOTSA: PGetAcceleration over the shared rotation owners.
void get_acceleration(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime)
        missing("native_amy_ground_acceleration_owner");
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
        missing("native_amy_ground_acceleration");
}
// NOTSA: PGetSpeed over the shared movement owner.
void get_speed(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime ||
        !context.task || !context.task->primary_state)
        missing("native_amy_ground_speed_owner");
    const auto result = run_player_movement(
        *context.task->primary_state, *context.input_runtime, player->motion->motion,
        *player->physics, player->parameters, context.rendering.player_coordinates(),
        player_floor_angle_constants(), player_inverse_math(), context.rendering.arithmetic());
    if (!result)
        missing("native_amy_ground_speed");
}
// NOTSA: PSetPosition over the shared set_player_position and position-scene
// owners. The collision work borrows the canonical primary allocation; the
// CharacterSelect preview has no loaded stage land table, so the empty
// landscape path runs the recovered initial/early exit.
std::int32_t set_position(Context &context, Primary, const TaskWorkHandle &,
                          const Player &player) {
    if (!player || !player->physics || !player->motion || !context.task ||
        !context.task->primary_state)
        missing("native_amy_ground_position_owner");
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
        missing(seam ? seam : "native_amy_ground_position");
    if (!result.outcome)
        missing("native_amy_ground_position_outcome");
    return *result.outcome;
}
// NOTSA: PResetPosition via the shared copy-local-speed template.
void reset_position(Context &context, Primary primary, const TaskWorkHandle &motion,
                    const Player &player) {
    AmyGroundAdapter adapter(context, primary, motion, player);
    (void)sonic::detail::copy_local_speed(adapter);
}
// NOTSA: PResetAngle over the shared reset-angle owner. The source orientation
// is the task rotation; the transform callees are the canonical PConvertVector
// pair and the gravity targets are the bootstrap owner.
void reset_angle(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !context.task || !context.task->primary_state)
        missing("native_amy_fall_reset_angle_owner");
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
        missing("native_amy_fall_reset_angle_speed");
    case ResetAngleResult::unavailable_equipment:
        missing("native_amy_fall_reset_angle_equipment");
    case ResetAngleResult::unavailable_transform:
        missing("native_amy_fall_reset_angle_transform");
    }
}
// NOTSA: PResetAccelerationAir. The source declines while the signed player
// island number is not positive; the reached preview is zero, so it returns
// zero and PGetAccelerationAir runs. The positive-island body stays a seam.
std::int32_t reset_acceleration_air(Context &, Primary, const TaskWorkHandle &,
                                    const Player &player) {
    if (!player || !player->physics)
        missing("native_amy_fall_reset_acceleration_air_owner");
    const auto island = player_initialization::bind_underwater_player(player).island_number;
    if (static_cast<std::int16_t>(island) <= 0)
        return 0;
    missing("native_amy_fall_reset_acceleration_air_body");
}
// NOTSA: PGetAccelerationAir through the shared air-acceleration owner. The
// reached preview has clear gravity-flag and inactive input, so only the
// gravity term, world transform and inactive-input store are consumed.
void get_acceleration_air(Context &context, Primary, const TaskWorkHandle &,
                          const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime ||
        !context.task || !context.task->primary_state)
        missing("native_amy_fall_acceleration_air_owner");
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
        missing("native_amy_fall_acceleration_air");
}
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t) {
    missing("native_amy_unrecovered_mode");
}
void character_shadow(Context &context, Primary task, const Player &player) {
    auto &state = physics(player);
    const auto field = [](auto &value, const char *boundary) -> auto & {
        if (!value)
            missing(boundary);
        return *value;
    };
    namespace shadow = sadx::character_shadow;
    shadow::ShadowWork work{
        field(state.shadow_angle_x, "native_amy_shadow_angle_x"),
        field(state.shadow_angle_z, "native_amy_shadow_angle_z"),
        state.shadow_attributes_top,
        field(state.shadow_attributes_bottom, "native_amy_shadow_attributes_bottom"),
        field(state.shadow_top_y, "native_amy_shadow_top_y"),
        field(state.shadow_bottom_y, "native_amy_shadow_bottom_y"),
        field(state.shadow_prior_attributes_top, "native_amy_shadow_prior_attributes_top"),
        field(state.shadow_prior_attributes_bottom, "native_amy_shadow_prior_attributes_bottom"),
        field(state.shadow_scale, "native_amy_shadow_scale")};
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
                missing("native_amy_shadow_land_list");
            return {};
        }
        fidelity::ExactFloat horizontal_distance(const NinjaVector &) override {
            missing("native_amy_shadow_distance");
        }
        shadow::ShadowHit get_zx_shadow(const NinjaVector &,
                                        const shadow::LandCandidate &) override {
            missing("native_amy_shadow_water_polygon");
        }
        shadow::ShadowHit polygon_test(const NinjaVector &,
                                       const shadow::LandCandidate &) override {
            missing("native_amy_shadow_polygon");
        }
        void splash() override { missing("native_amy_shadow_splash"); }
        void ripple(std::uint8_t, const NinjaVector &,
                    const std::array<std::int32_t, 3> &) override {
            missing("native_amy_shadow_ripple");
        }
        // NOTSA: the shared native DrawCharacterShadow body.
        void draw_shadow() override {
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
    } services(context, body, work);
    shadow::update(body, work, services, context.rendering.arithmetic());
}
// NOTSA: the Amy initialization-effect child reads the imported AMY_OBJECTS
// rows 30..32 and AMY_MOTIONS row 0. The shared executor owns the rest.
struct AmyEffectCalls final : character_initialization_effect::Calls {
    native::PlayerSystem &players;
    character_pack::SceneState *scene;
    TaskScheduler &scheduler;
    bootstrap::State &bootstrap;
    native::Display &rendering;
    explicit AmyEffectCalls(Context &context)
        : players(context.players), scene(&context.scene), scheduler(context.scheduler),
          bootstrap(context.bootstrap), rendering(context.rendering) {}
    character_initialization_effect::Handle object_slot(unsigned index) override {
        const auto &objects = actor_assets().effect_objects;
        if (index < 30 || index > 32)
            missing("native_amy_effect_object_slot");
        return objects[index - 30];
    }
    character_initialization_effect::Handle motion_slot(unsigned index) override {
        if (index != 0)
            missing("native_amy_effect_motion_slot");
        return actor_assets().effect_motion;
    }
    void set_object_sibling(character_initialization_effect::Handle object,
                            character_initialization_effect::Handle sibling) override {
        if (!scene)
            missing("native_amy_effect_scene");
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
            missing("native_amy_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("native_amy_effect_event_arena");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("native_amy_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("native_amy_effect_event_work");
        event_face::Work work;
        if (!arena->read(event, kEventFaceOffset, &work, sizeof(work)))
            missing("native_amy_effect_event_face");
        event_face::PinnedServices services{&bootstrap.random_seed};
        event_face::update(work, services);
        if (!arena->write(event, kEventFaceOffset, &work, sizeof(work)))
            missing("native_amy_effect_event_face");
    }
    void store_player_face(unsigned index,
                           const character_initialization_effect::FaceWork *face) override {
        auto &registry = players.registry;
        if (index >= registry.players.size() || !registry.players[index])
            missing("native_amy_effect_player");
        auto &player = registry.players[index];
        if (!player->physics)
            missing("native_amy_effect_player_physics");
        player->physics->face_work = face;
    }
    character_initialization_effect::EventFace event_face(unsigned index) override {
        auto &registry = players.registry;
        // The executor's event face is playertwp[index]->ewp (taskwk +0x3c).
        if (index >= registry.primary.size() || !registry.primary[index] ||
            index >= registry.tasks.size() || !registry.tasks[index])
            missing("native_amy_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("native_amy_effect_event_arena");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("native_amy_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("native_amy_effect_event_work");
        event_face::Work work;
        if (!arena->read(event, kEventFaceOffset, &work, sizeof(work)))
            missing("native_amy_effect_event_face");
        return {work.last_face, work.face, work.frame_count, work.frame};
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
        if (object == 0)
            missing("native_amy_effect_face_morph_object");
        std::int16_t node_index = 0;
        try {
            face_morph::morph_face_objects(object, face, node_index, scene->objects,
                                           scene->geometry,
                                           scene->geometry.pack(),
                                           rendering.arithmetic());
        } catch (const std::exception &) {
            missing("native_amy_effect_face_morph");
        }
    }

  private:
    native::AmyActorAssets &actor_assets() {
        if (!players.amy_assets)
            missing("native_amy_actor_assets");
        return *players.amy_assets;
    }
    static constexpr std::uint32_t kEventFaceOffset = 0x5c;
};
// NOTSA: children B and C read the player's requested action and compare its
// bound object to the AMY_OBJECTS[0] root before swapping one object's model.
struct AmyChildCalls final : ChildCalls {
    native::PlayerSystem &players;
    character_pack::SceneState *scene;
    native::Display &rendering;
    model_matrices::State *model_matrices;
    explicit AmyChildCalls(Context &context)
        : players(context.players), scene(&context.scene), rendering(context.rendering),
          model_matrices(context.model_matrices) {}
    ChildPlayer player(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.primary.size())
            missing("native_amy_child_player_index");
        if (!registry.primary[index])
            return {};
        if (index >= registry.players.size() || !registry.players[index])
            missing("native_amy_child_player_allocation");
        return {true, player_initialization::bind_initialized_player(registry.players[index])
                         .requested_animation};
    }
    character_pack::ResourceId action_object(std::uint16_t action) override {
        const auto &objects = actor_assets().action_objects;
        if (action >= objects.size())
            missing("native_amy_child_action_index");
        if (!objects[action])
            missing("native_amy_child_action_object");
        return objects[action];
    }
    character_pack::ResourceId root_object() override { return actor_assets().root_object; }
    void set_object_model(character_pack::ResourceId object,
                          character_pack::ResourceId model) override {
        if (!scene)
            missing("native_amy_child_scene");
        scene->objects.object(object).model = model;
    }
    NinjaVector motion_speed(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.motion.size() || !registry.motion[index])
            missing("native_amy_child_motion_speed");
        const auto &speed = registry.motion[index]->motion.speed;
        return {speed.x, speed.y, speed.z};
    }
    float cosine(std::int32_t angle) override {
        return NinjaMath(ninja_sine_table(), rendering.arithmetic()).cos(angle);
    }
    fidelity::Context &arithmetic() override { return rendering.arithmetic(); }
    // NOTSA: AmyChildTaskB's inline point loop. AMY_MODELS row 1 is the source
    // mesh and row 2 the deformed copy; the two Z rotations use the whole and
    // half stored angle. Only points inside the two source regions move.
    void deform_trail_b(std::uint8_t, character_pack::ResourceId source,
                        character_pack::ResourceId destination, std::int32_t angle) override {
        if (!scene)
            missing("native_amy_child_b_scene");
        auto &geometry = scene->geometry;
        const auto descriptor = geometry.model(source);
        const auto target = geometry.model(destination);
        if (!descriptor.points || !target.points)
            missing("native_amy_child_b_points");
        auto &source_words = geometry.vector_words(descriptor.points);
        auto &destination_words = geometry.vector_words(target.points);
        const auto count = descriptor.vertex_count;
        if (static_cast<std::size_t>(count) * 3 > source_words.size() ||
            static_cast<std::size_t>(count) * 3 > destination_words.size())
            missing("native_amy_child_b_point_extent");
        auto &primitives = rendering.matrix_primitives();
        auto &fp = rendering.arithmetic();
        NinjaMatrix full = primitives.unit_matrix();
        if (angle != 0)
            primitives.rotate_z(full, angle, fp);
        const auto half_angle = angle >> 1;
        NinjaMatrix half = primitives.unit_matrix();
        if (half_angle != 0)
            primitives.rotate_z(half, half_angle, fp);
        for (std::uint32_t vertex = 0; vertex < count; ++vertex) {
            const auto x = point_word(source_words, vertex, 0);
            const auto y = point_word(source_words, vertex, 1);
            const auto z = point_word(source_words, vertex, 2);
            const auto region = amy_trails::child_b_region(x, y, z, fp);
            if (region == amy_trails::ChildBRegion::none)
                continue;
            const auto pivot = amy_trails::child_b_pivot(region);
            const NinjaMatrix &matrix =
                region == amy_trails::ChildBRegion::full_angle ? full : half;
            const NinjaVector input{
                (fidelity::ExactFloat(fp, x) + pivot.x).rounded(),
                (fidelity::ExactFloat(fp, y) + pivot.y).rounded(), z};
            NinjaVector output{};
            const auto transform = primitives.calculate_vector(matrix, input, output, fp);
            if (!transform)
                missing("native_amy_child_b_transform");
            output.x = (fidelity::ExactFloat(fp, output.x) - pivot.x).rounded();
            output.y = (fidelity::ExactFloat(fp, output.y) - pivot.y).rounded();
            write_point(destination_words, vertex, output);
        }
    }
    // NOTSA: AmyChildTaskC's afterimage point trail. CalcMMMatrix samples the
    // requested PL_ACTION at the player animation frame up to node 62; the four
    // recovered node positions are the falloff references the source reads.
    void update_trail_c(std::uint8_t index, character_pack::ResourceId source,
                        character_pack::ResourceId destination) override {
        auto &registry = players.registry;
        if (index >= registry.players.size() || !registry.players[index])
            missing("native_amy_child_c_player_allocation");
        auto &player = registry.players[index];
        if (!player->physics)
            missing("native_amy_child_c_player_physics");
        auto &body = *player->physics;
        animation::View view{body, {}};
        auto fields = animation::detail::NativeAccess{}.state(view);
        const auto &table =
            animation::detail::NativeAccess{}.table(view, animation::Phase::None);
        if (!fields.requested || !fields.frame)
            missing("native_amy_child_c_animation_frame");
        const auto found = table.records.find(*fields.requested);
        if (found == table.records.end())
            missing("native_amy_child_c_animation_row");
        if (found->second.action.status != animation::ResourceStatus::Loaded)
            missing("native_amy_child_c_animation_action");
        if (!players.amy_motion_assets)
            missing("native_amy_child_c_motion_assets");
        const auto &resources = players.amy_motion_assets->resources();
        const auto action = resources.actions.find(found->second.action.identity);
        if (action == resources.actions.end())
            missing("native_amy_child_c_action_resource");
        if (!scene)
            missing("native_amy_child_c_scene");
        if (!model_matrices)
            missing("native_amy_child_c_model_matrices");
        auto &primitives = rendering.matrix_primitives();
        auto &fp = rendering.arithmetic();
        model_matrices::NativeMotionSource motion(action->second, resources, scene->objects);
        NinjaMatrix node_62{};
        (void)model_matrices::calculate(*model_matrices, primitives, motion,
                                        &primitives.unit_matrix(), *fields.frame, 62U, &node_62,
                                        fp);
        const NinjaVector origin{0, 0, 0};
        const auto position = [&](const NinjaMatrix &matrix) {
            NinjaVector result{};
            primitives.calculate_point(matrix, origin, result, fp);
            return result;
        };
        std::array<NinjaVector, 4> references{};
        references[2] = position(node_62);
        NinjaMatrix node{};
        if (!model_matrices::get(*model_matrices, 61U, node))
            missing("native_amy_child_c_node_61");
        references[0] = position(node);
        if (!model_matrices::get(*model_matrices, 51U, node))
            missing("native_amy_child_c_node_51");
        references[1] = position(node);
        if (!model_matrices::get(*model_matrices, 52U, node))
            missing("native_amy_child_c_node_52");
        references[3] = position(node);
        auto &geometry = scene->geometry;
        const auto descriptor = geometry.model(source);
        const auto target = geometry.model(destination);
        if (!descriptor.points || !target.points)
            missing("native_amy_child_c_points");
        auto &source_words = geometry.vector_words(descriptor.points);
        auto &destination_words = geometry.vector_words(target.points);
        const auto count = descriptor.vertex_count;
        if (static_cast<std::size_t>(count) * 3 > source_words.size() ||
            static_cast<std::size_t>(count) * 3 > destination_words.size())
            missing("native_amy_child_c_point_extent");
        const NinjaVector speed = body.motion.speed;
        for (std::uint32_t vertex = 0; vertex < count; ++vertex) {
            amy_trails::ChildCPointInputs inputs;
            inputs.source = {point_word(source_words, vertex, 0),
                             point_word(source_words, vertex, 1),
                             point_word(source_words, vertex, 2)};
            inputs.speed = speed;
            inputs.references = references;
            const NinjaVector current{point_word(destination_words, vertex, 0),
                                      point_word(destination_words, vertex, 1),
                                      point_word(destination_words, vertex, 2)};
            write_point(destination_words, vertex,
                        amy_trails::advance_child_c_point(current, inputs, fp));
        }
    }

  private:
    native::AmyActorAssets &actor_assets() {
        if (!players.amy_assets)
            missing("native_amy_actor_assets");
        return *players.amy_assets;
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
namespace {
std::shared_ptr<ChildSwapWork> make_child_swap(Context &context, unsigned object,
                                               unsigned original_model,
                                               unsigned swapped_model) {
    const auto &asset = assets(context);
    if (object >= asset.swap_objects.size() || swapped_model >= asset.swap_models.size() ||
        original_model >= asset.swap_models.size())
        missing("native_amy_child_swap_rows");
    auto work = std::make_shared<ChildSwapWork>();
    work->object = asset.swap_objects[object];
    work->original_model = asset.swap_models[original_model];
    work->swapped_model = asset.swap_models[swapped_model];
    work->calls = std::make_shared<AmyChildCalls>(context);
    return work;
}
} // namespace
TaskHandle create_child_task(Context &context, unsigned kind, std::int32_t level,
                             std::uint8_t index) {
    TaskCallback callback = nullptr;
    std::uint32_t flags = 0;
    std::shared_ptr<ChildSwapWork> swap;
    switch (kind) {
    case 0:
        flags = 2;
        callback = child_a_task;
        break;
    case 1:
        flags = 3;
        callback = child_b_task;
        // AMY_OBJECTS row 4 swaps AMY_MODELS row 2 and restores row 1.
        swap = make_child_swap(context, 0, 0, 1);
        break;
    case 2:
        flags = 3;
        callback = child_c_task;
        // AMY_OBJECTS row 5 swaps AMY_MODELS row 4 and restores row 3.
        swap = make_child_swap(context, 1, 2, 3);
        break;
    default:
        missing("native_amy_child_task_kind");
    }
    const auto created = context.scheduler.create_element(flags, level, callback);
    if (!created || !created.task)
        return {};
    store_child_index(context, created.task, index);
    if (kind == 0) {
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = std::make_shared<AmyEffectCalls>(context);
        created.task->auxiliary_native_work = std::move(work);
    } else {
        created.task->auxiliary_native_work = std::move(swap);
    }
    return created.task;
}
} // namespace sadx::amy_selection
