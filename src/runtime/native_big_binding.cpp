#include "runtime/native_player_system.hpp"
#include "runtime/native_character_shadow_draw.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_underwater_binding.hpp"
#include "runtime/object_draw_context.hpp"
#include "engine/animated_model.hpp"
#include "engine/collision_component.hpp"
#include "engine/render_state_snapshot.hpp"
#include "player/animation/animation_native_access.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/event_face.hpp"
#include "player/face_morph.hpp"
#include "player/face_table.hpp"
#include "player/event_actions.hpp"
#include "player/player_vertex_weld.hpp"
#include "player/character_shadow.hpp"
#include "player/player_movement.hpp"
#include "player/player_acceleration_air.hpp"
#include "player/player_physics_constants.hpp"
#include "player/player_position.hpp"
#include "player/player_scene_position_composition.hpp"
#include "player/player_reset_angle.hpp"
#include "player/sonic_player_internal.hpp"
#include "engine/view_check.hpp"
#include "game/game_mode.hpp"
#include "math/ninja_math.hpp"
#include "runtime/native_sonic_fields.hpp"
#include <cstring>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace sadx::big_selection {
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
};

namespace {
[[noreturn]] void missing(const char *boundary) {
    throw flow::UnrecoveredGameFlowCall(boundary);
}
[[noreturn]] void missing(const std::string &boundary) {
    throw flow::UnrecoveredGameFlowCall(boundary.c_str());
}
TaskWorkArena &arena(Context &context) {
    const auto owner = context.scheduler.work_arena();
    if (!owner)
        missing("native_big_task_arena");
    return *owner;
}
native::BigActorAssets &assets(Context &context) {
    if (!context.players.big_assets)
        missing("native_big_actor_assets");
    return *context.players.big_assets;
}
PlayerPhysicsState &physics(const Player &player) {
    if (!player || !player->physics)
        missing("native_big_player_physics");
    return *player->physics;
}
std::shared_ptr<collision_component::Work> collision(Context &context,
                                                     const TaskWorkHandle &primary_work) {
    auto component = collision_component::component(arena(context), primary_work);
    if (!component)
        missing("native_big_null_collision_component");
    return component;
}
collision_component::Info &collision_info(Context &context, const TaskWorkHandle &primary_work,
                                          unsigned record) {
    auto component = collision(context, primary_work);
    if (record >= component->info_count || record >= component->info.size())
        missing("native_big_collision_info_record");
    return component->info[record];
}
// NOTSA: the typed free-work fields share the actual player allocation identity.
native::PlayerSystem::BigExtraWork &extra(Context &context, const Player &player) {
    if (!player)
        missing("native_big_null_player_free_work");
    for (auto &work : context.players.big_work)
        if (work.allocation == player->allocation)
            return work;
    context.players.big_work.push_back({player->allocation, 0, {}});
    return context.players.big_work.back();
}
constexpr unsigned kMotionPlayerField = 0, kCollisionField = 56;
constexpr unsigned kDirectMotionBytes = 0x88;
constexpr std::int32_t kHalfTurn = 0x8000;
// NOTSA: store the source player-index byte into a created child's primary.
void store_child_index(Context &context, const TaskHandle &child, std::uint8_t index) {
    player_initialization::establish_zeroed_primary(context.scheduler, child);
    player_initialization::bind_primary_view(child).player_index = index;
}
// NOTSA: the checker ABI reads Controllers[task.player_index].held against the
// source jump/attack/grab mask globals.
std::uint32_t held_buttons(Context &context, std::uint8_t index) {
    if (!context.held_buttons)
        missing("native_big_held_buttons");
    return context.held_buttons(index);
}
std::uint32_t jump_buttons(Context &context) {
    if (!context.jump_buttons)
        missing("native_big_jump_buttons");
    return context.jump_buttons();
}
std::uint32_t attack_buttons(Context &context) {
    if (!context.attack_buttons)
        missing("native_big_attack_buttons");
    return context.attack_buttons();
}
std::uint32_t grab_buttons(Context &context) {
    if (!context.grab_buttons)
        missing("native_big_grab_buttons");
    return context.grab_buttons();
}
// NOTSA: playerwk status word. A missing optional is an unobserved source byte,
// never a supplied zero.
std::uint16_t player_status_flags(Context &, const Player &player) {
    const auto flags = sadx::player_status_flags(physics(player));
    if (!flags)
        missing("native_big_player_status_flags");
    return *flags;
}
// NOTSA: taskwk secondary mode, the source byte SetInputP stores.
std::uint8_t secondary_mode(Context &context) {
    if (!context.task || !context.task->primary_state)
        missing("native_big_secondary_mode_primary");
    const auto mode = player_initialization::secondary_mode(*context.task->primary_state);
    if (!mode)
        missing("native_big_secondary_mode");
    return *mode;
}
} // namespace

State &state(Context &context) { return context.players.big; }
CurrentView current(Context &context) {
    return {context.players.current.primary, context.players.current.player};
}
Primary primary(Context &context, const TaskWorkHandle &work) {
    if (work != context.task->primary_work)
        missing("native_big_primary_identity");
    return player_initialization::bind_primary_view(context.task);
}
Player player_for_motion(Context &context, const TaskWorkHandle &motion) {
    const auto reference = arena(context).reference(motion, kMotionPlayerField);
    if (!reference)
        missing("native_big_motion_player_reference");
    if (!reference.work)
        return {};
    const auto found = context.players.registry.allocations.find(reference.work.get());
    if (found == context.players.registry.allocations.end())
        missing("native_big_player_allocation_identity");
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
std::uint16_t &previous_animation(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.previous_animation)
        missing("native_big_previous_animation");
    return *fields.previous_animation;
}
std::uint16_t &player_flags(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).flags;
}
std::uint16_t &equipment(Context &, const Player &player) {
    auto &value = physics(player).equipment;
    if (!value)
        missing("native_big_equipment");
    return *value;
}
std::uint16_t &item_word(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).flags;
}
std::uint32_t &free_flags(Context &context, const Player &player) {
    return extra(context, player).free_flags;
}
TaskHandle &lure_handle(Context &context, const Player &player) {
    return extra(context, player).lure;
}
std::uint16_t &idle_timer(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.idle_timer)
        missing("native_big_idle_timer");
    return *fields.idle_timer;
}
bool has_collision(Context &context, const TaskWorkHandle &primary_work) {
    const auto reference = arena(context).reference(primary_work, kCollisionField);
    if (!reference)
        missing("native_big_collision_reference");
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
    if (!task)
        missing("native_big_collision_task_backlink");
    return player_initialization::bind_primary_view(task).rotation.at(axis);
}
bool has_held_task(Context &, const Player &player) {
    return bool(player_initialization::bind_initialized_player(player).held_task);
}
float vertical_speed(Context &context, const TaskWorkHandle &motion) {
    if (motion != context.task->motion_work)
        missing("native_big_motion_identity");
    return player_initialization::bind_existing_motion(context.task)->motion.speed.y;
}
float player_radius(Context &, const Player &player) {
    if (!player)
        missing("native_big_player_parameters");
    return player->parameters.rad;
}
TaskCallback display_callback(Context &context) {
    if (!context.display)
        missing("native_big_display_callback");
    return context.display;
}
TaskCallback destructor_callback(Context &context) {
    if (!context.destructor)
        missing("native_big_destructor_callback");
    return context.destructor;
}
fidelity::ExactFloat exact(Context &context, float value) {
    return {context.rendering.arithmetic(), value};
}
std::int32_t game_mode(Context &context) { return context.bootstrap.game_mode; }
std::int16_t stage(Context &context) { return context.stage; }
std::uint16_t act(Context &context) { return context.act; }

void initialize_player(Context &context, std::int32_t index, const TaskHandle &task) {
    if (!context.players.gamma_assets)
        missing("native_big_parameters");
    player_initialization::NativeAccess access(context.players.gamma_assets->parameters,
                                               context.bootstrap.event_work, context.auxiliary);
    Player record;
    player_initialization::initialize(index, task,
        player_initialization::bind_existing_motion(task), context.scheduler,
        context.players.registry, access, context.rendering.arithmetic(), record);
}
void bind_animation_table(Context &context, const Player &player) {
    const auto &table = assets(context).animation_table;
    if (!table || table->records.size() != 105)
        missing("native_big_complete_animation_table");
    player_initialization::bind_initialized_player(player).animation_table = table;
}
void bind_weld_table(Context &context, const Player &player) {
    if (context.players.big_weld.rows.size() != 17)
        missing("native_big_imported_weld_table");
    player_initialization::bind_initialized_player(player).join_table = &context.players.big_weld;
}
void initialize_collision(Context &context, const TaskHandle &task, unsigned records,
                          std::uint8_t id) {
    auto view = player_initialization::bind_primary_view(task);
    (void)collision_component::initialize(arena(context), task, view.status,
        assets(context).collision_info, static_cast<std::int32_t>(records), id,
        context.rendering.arithmetic());
}
void load_character_textures(Context &context, std::uint8_t character) {
    if (!context.texture_state || !context.texture_services)
        missing("native_big_character_texture_owner");
    regular_textures::load_character(character, context.character_textures,
                                     *context.texture_state, *context.texture_services);
}
void load_big_pvm_textures(Context &) { missing("native_big_pvm_textures"); }
void calculate_collision_range(Context &context, Primary) {
    if (!context.task)
        missing("native_big_calculate_collision_range");
    auto work = collision(context, context.task->primary_work);
    collision_component::calculate_range(work.get(), context.rendering.arithmetic());
}
void enter_collision_list(Context &context, Primary view) {
    if (!context.task)
        missing("native_big_null_collision_task");
    if (!context.collision_entries)
        missing("native_big_collision_entries");
    auto work = collision(context, context.task->primary_work);
    collision_component::enter_list(*context.collision_entries, work, view.status, context.stage);
}
// NOTSA: native boundary for RunUnderwaterStuff; the shared product owner is
// native::run_underwater.
void underwater(Context &context, Primary primary, const TaskWorkHandle &motion_work,
                const Player &player) {
    if (motion_work != context.task->motion_work)
        missing("native_big_motion_identity");
    auto &body = physics(player);
    native::run_underwater(context.players, context.rendering, context.task, primary, body,
                           player);
}
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t) {
    missing("native_big_unrecovered_mode");
}
// NOTSA: BigTheCat's mode-eight body, shared with the fall modes 4 and 23.
// The six callees run in exact source order: PResetAngle, the conditional
// PResetAccelerationAir / PGetAccelerationAir pair, PGetSpeed, PSetPosition and
// PResetPosition. The angle, air-reset and position bodies keep their own named
// boundaries so an incomplete leaf names the exact fact it is missing.
void fall_mode(Context &context, Primary task, const TaskWorkHandle &motion,
               const Player &player) {
    reset_angle(context, task, motion, player);
    if (reset_acceleration_air(context, task, motion, player) == 0)
        get_acceleration_air(context, task, motion, player);
    get_speed(context, task, motion, player);
    (void)set_position(context, task, motion, player);
    reset_position(context, task, motion, player);
}
// NOTSA: the recovered guards are the source early-outs and the
// player/attribute gate; the damage transition body stays a named seam.
bool check_damage(Context &context, Primary task, const TaskWorkHandle &, const Player &player) {
    constexpr std::uint16_t kHurt = 4;
    constexpr std::uint16_t kNextAction = 0x1000;
    constexpr std::uint32_t kDamageAttribute = 0x10000;
    constexpr std::int8_t kCartMode = 0x37;
    constexpr std::int8_t kMissMode = 0x27;
    constexpr std::int8_t kHurtSubMode = 0x13;
    constexpr std::int8_t kLowFirstMode = 0x23, kLowLastMode = 0x25;
    constexpr std::int8_t kHighFirstMode = 0x2b, kHighLastMode = 0x2d;
    const auto mode = static_cast<std::int8_t>(task.mode);
    if (mode == kCartMode || mode == kMissMode)
        return false;
    if ((task.status & kNextAction) != 0 && secondary_mode(context) == kHurtSubMode)
        return false;
    if (mode >= kLowFirstMode && mode <= kLowLastMode)
        return false;
    if (mode >= kHighFirstMode && mode <= kHighLastMode)
        return false;
    if ((task.status & kHurt) == 0) {
        if (!player)
            return false;
        if ((physics(player).attributes & kDamageAttribute) == 0)
            return false;
    }
    missing("native_big_check_damage_body");
}
void hurt_reaction(Context &, const TaskWorkHandle &) { missing("native_big_hurt_reaction"); }
void scatter_rings(Context &, std::uint8_t) { missing("native_big_scatter_rings"); }
// NOTSA: the source event-work prefix and next-action gate are exact; the
// reached sub-mode is the shared PLON case, and the other sub-mode cases stay
// a named seam.
bool check_next_action(Context &context, Primary task, const TaskWorkHandle &,
                       const Player &player) {
    constexpr std::uint16_t kNextAction = 0x1000;
    constexpr std::uint16_t kEventRetainedFlags = 0xdbff; // byte taskwk+5 & 0xdb
    constexpr std::uint8_t kEventMode = 0x38;
    constexpr std::uint8_t kPlonMode = 0x0e;
    constexpr std::uint8_t kPlonSubMode = 0x0c;
    constexpr std::uint32_t kLastSubModeIndex = 0x31;
    auto &memory = arena(context);
    const auto primary_work = context.task->primary_work;
    std::uint8_t move = 0;
    try {
        move = event_actions::move_mode(memory, primary_work);
    } catch (...) {
        missing("native_big_check_next_action_event_mode");
    }
    if (move != 0)
        missing("native_big_check_next_action_event_move");
    bool path = false;
    try {
        path = event_actions::has_path(memory, primary_work);
    } catch (...) {
        missing("native_big_check_next_action_event_path");
    }
    if (path) {
        task.status = static_cast<std::uint16_t>(task.status & kEventRetainedFlags);
        task.mode = kEventMode;
        return true;
    }
    if ((task.status & kNextAction) == 0)
        return false;
    const auto smode = secondary_mode(context);
    const auto index = static_cast<std::uint32_t>(
        static_cast<std::int32_t>(static_cast<std::int8_t>(smode)) - 1);
    if (index > kLastSubModeIndex)
        return false;
    if (smode != kPlonSubMode)
        missing("native_big_check_next_action_submode");
    // The reached sub-mode stores MD_BIG_PLON, request zero, copies the aim
    // angles into the task, clears both speed owners and the 0x24 flag bits.
    task.mode = kPlonMode;
    requested_animation(context, player) = 0;
    if (!player || !player->motion)
        missing("native_big_check_next_action_motion");
    auto &aim_x = sonic::native_fields::motion_angle(*player->motion, 0);
    auto &aim_z = sonic::native_fields::motion_angle(*player->motion, 2);
    if (!aim_x || !aim_z)
        missing("native_big_check_next_action_aim");
    task.rotation[0] = *aim_x;
    task.rotation[2] = *aim_z;
    clear_speed(&player->motion->motion, &physics(player).motion);
    task.status = static_cast<std::uint16_t>(task.status & kEventRetainedFlags);
    return true;
}
// NOTSA: the in-place helper's rod, jump-button and water-attribute guards are
// exact; the swim-wait store is reached only past all three.
bool check_water_entry(Context &context, Primary task, const Player &player) {
    constexpr std::uint32_t kRodEquipment = 0x1000;
    constexpr std::uint32_t kWaterAttribute = 0x2;
    constexpr std::uint8_t kSwimWaitMode = 0x2f;
    constexpr std::uint16_t kSwimWaitAnimation = 0x5c;
    constexpr float kWaterAboveOffset = 5.0f;
    constexpr std::uint16_t kGrounded = 3;
    if ((equipment(context, player) & kRodEquipment) == 0)
        return false;
    if ((held_buttons(context, task.player_index) & jump_buttons(context)) != 0)
        return false;
    if ((physics(player).shadow_attributes_top & kWaterAttribute) == 0)
        return false;
    const auto &top = physics(player).shadow_top_y;
    if (!top)
        missing("native_big_check_water_entry_top_y");
    auto &arithmetic = context.rendering.arithmetic();
    const auto center = collision_info(context, context.task->primary_work, 0).center.y;
    const auto compare =
        (fidelity::ExactFloat(arithmetic, center) + kWaterAboveOffset).compare(*top);
    if (compare != X87Comparison::less &&
        (player_status_flags(context, player) & kGrounded) != 0)
        return false;
    task.mode = kSwimWaitMode;
    requested_animation(context, player) = kSwimWaitAnimation;
    return true;
}
// NOTSA: the grounded guard is exact; the held branch's object query stays a
// named seam, and the reached fall branch stores its mode and request.
bool check_fall(Context &context, Primary task, const Player &player) {
    constexpr std::uint16_t kGrounded = 3;
    constexpr std::uint16_t kHolding = 0x800;
    constexpr std::uint8_t kFallMode = 8;
    constexpr std::uint16_t kFallAnimation = 0x0e;
    if (((player_status_flags(context, player) | task.status) & kGrounded) != 0)
        return false;
    if ((task.status & kHolding) != 0)
        missing("native_big_check_fall_holding");
    task.mode = kFallMode;
    requested_animation(context, player) = kFallAnimation;
    return true;
}
// NOTSA: JumpAllowed returns zero under the control-lock bit or when the held
// word has no JumpButtons bit; the preview holds neither.
bool check_jump(Context &context, Primary task, const Player &) {
    constexpr std::uint16_t kDisableControl = 0x4000;
    if ((task.status & kDisableControl) != 0)
        return false;
    if ((held_buttons(context, task.player_index) & jump_buttons(context)) == 0)
        return false;
    missing("native_big_check_jump_allowed");
}
// NOTSA: the first guard tests GrabButtons before any holder query; the preview
// holds no grab button.
bool check_grab(Context &context, Primary task, const Player &) {
    if ((held_buttons(context, task.player_index) & grab_buttons(context)) == 0)
        return false;
    missing("native_big_check_grab");
}
// NOTSA: the stage/act gate runs before the AttackButtons test; the selection
// stage is outside the two gated Boss acts and holds no button.
bool check_attack(Context &context, Primary task, const Player &) {
    constexpr std::int16_t kBossStage = 0x1a;
    constexpr std::uint32_t kBossActZero = 0x1a00, kBossActThree = 0x1a03;
    if (context.stage == kBossStage)
        missing("native_big_check_attack_stage_gate");
    const auto packed =
        static_cast<std::uint32_t>((static_cast<std::uint32_t>(context.stage) << 8) |
                                   static_cast<std::uint16_t>(context.act));
    if (packed == kBossActZero || packed == kBossActThree)
        missing("native_big_check_attack_stage_scan");
    if ((held_buttons(context, task.player_index) & attack_buttons(context)) == 0)
        return false;
    missing("native_big_check_attack");
}
bool stage_pickup(Context &context, Primary, const TaskWorkHandle &, const Player &) {
    // The recovered owner returns zero outside the Chao stages.
    if (context.stage < 39 || context.stage > 42)
        return false;
    missing("native_big_stage_pickup");
}
bool stage_action(Context &context, Primary, const Player &) {
    if (context.stage < 39 || context.stage > 42)
        return false;
    missing("native_big_stage_action");
}
void chao_setup(Context &, const TaskWorkHandle &, std::uint8_t) { missing("native_big_chao_setup"); }
bool analog_input(Context &, Primary) { missing("native_big_analog_input"); }
float analog_magnitude(Context &) { missing("native_big_analog_magnitude"); }
float contact_depth(Context &, const Player &player) {
    const auto &contact = physics(player).contact_work;
    if (!contact)
        missing("native_big_contact_depth");
    const auto &[direction, radius, center, displacement, angle_x, angle_z, count, selected,
                 v1, v2, v3, v4, v5, v6] = *contact;
    (void)radius;
    (void)center;
    (void)displacement;
    (void)angle_x;
    (void)angle_z;
    (void)count;
    (void)selected;
    (void)v1;
    (void)v2;
    (void)v3;
    (void)v4;
    (void)v5;
    (void)v6;
    if (!direction)
        missing("native_big_contact_depth");
    return direction->y;
}
float &slide_threshold(Context &context, const Player &player) {
    return extra(context, player).slide_threshold;
}
std::uint16_t &wait_timer(Context &context) {
    try {
        return player_initialization::bind_wait_timer(context.task);
    } catch (const player_initialization::Error &) {
        missing("native_big_wait_timer");
    }
}
TaskHandle create_flag_task(Context &, const TaskHandle &) {
    missing("native_big_create_flag_task");
}
// NOTSA: live player, event and imported sensor owners for BigDirectAhead.
struct BigDirectAheadCalls final : DirectAheadCalls {
    native::PlayerSystem &players;
    TaskScheduler &scheduler;
    character_pack::SceneState &scene;
    native::Display &rendering;
    explicit BigDirectAheadCalls(Context &context)
        : players(context.players), scheduler(context.scheduler), scene(context.scene),
          rendering(context.rendering) {}
    DirectAheadPlayer player(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.primary.size())
            missing("native_big_direct_ahead_player_index");
        const auto &primary = registry.primary[index];
        if (!primary)
            return {};
        const auto &motion = registry.motion[index];
        if (!motion)
            missing("native_big_direct_ahead_player_motion");
        return {true, primary->orientation.angles[1], motion->target_yaw};
    }
    std::uint8_t event_flag(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.tasks.size())
            missing("native_big_direct_ahead_player_index");
        // The source reads playertwp[index]->ewp (taskwk +0x3c), so borrow
        // the primary task's event owner rather than the playerwk block.
        const auto &task = registry.tasks[index];
        if (!task)
            missing("native_big_direct_ahead_player_task");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("native_big_direct_ahead_task_arena");
        return event_actions::look_mode(*arena, task->primary_work);
    }
    std::array<std::int32_t, 3> &
    object_angles(character_pack::ResourceId id) override {
        return scene.objects.object(id).rotation;
    }
    std::array<float, 3> &object_position(character_pack::ResourceId id) override {
        return scene.objects.object(id).position;
    }
    NinjaMatrixPrimitives &matrix_primitives() override {
        return rendering.matrix_primitives();
    }
    fidelity::Context &arithmetic() override { return rendering.arithmetic(); }
};
void setup_for_player(Context &context, std::uint8_t index) {
    // BigSetupForPlayer copies the static BIG_OBJECTS sensor identities.
    const auto objects = assets(context).direct_ahead_objects;
    const auto created = context.scheduler.create_element(2, 2, direct_ahead_task);
    if (!created || !created.task)
        return;
    auto allocation = arena(context).allocate(kDirectMotionBytes);
    if (!allocation) {
        (void)context.scheduler.destroy_task(created.task);
        return;
    }
    auto work = std::make_shared<DirectAheadWork>();
    work->allocation = allocation.work;
    work->objects = objects;
    work->calls = std::make_shared<BigDirectAheadCalls>(context);
    created.task->motion_work = allocation.work;
    store_child_index(context, created.task, index);
    created.task->auxiliary_native_work = work;
}
void get_rotation(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_big_get_rotation");
}
void get_acceleration(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_big_get_acceleration");
}
// NOTSA: PResetAngle over the shared reset-angle owner. The source
// orientation is the task rotation; the transform callees are the canonical
// PConvertVector pair and the gravity-angle targets are the bootstrap owner.
void reset_angle(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !context.task || !context.task->primary_state)
        missing("native_big_fall_reset_angle_owner");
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
        missing("native_big_fall_reset_angle_speed");
    case ResetAngleResult::unavailable_equipment:
        missing("native_big_fall_reset_angle_equipment");
    case ResetAngleResult::unavailable_transform:
        missing("native_big_fall_reset_angle_transform");
    }
}
// NOTSA: PResetAccelerationAir. The source declines while the signed
// player island number (playerwk +0x12) is not positive; the reached preview is
// zero, so it returns zero and PGetAccelerationAir runs. The positive-island
// body stays a named seam.
std::int32_t reset_acceleration_air(Context &, Primary, const TaskWorkHandle &,
                                    const Player &player) {
    if (!player || !player->physics)
        missing("native_big_fall_reset_acceleration_air_owner");
    const auto island = player_initialization::bind_underwater_player(player).island_number;
    if (static_cast<std::int16_t>(island) <= 0)
        return 0;
    missing("native_big_fall_reset_acceleration_air_body");
}
// NOTSA: PGetAccelerationAir through the shared air-acceleration owner.
// The reached preview has clear 0x4000 and inactive input, so only the gravity
// term, world transform and inactive-input store are consumed; event and yaw
// callees stay named seams of the owner.
void get_acceleration_air(Context &context, Primary, const TaskWorkHandle &,
                          const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime ||
        !context.task || !context.task->primary_state)
        missing("native_big_fall_acceleration_air_owner");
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
        missing("native_big_fall_acceleration_air");
}
// NOTSA: PGetSpeed through the shared movement owner.
void get_speed(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime ||
        !context.task || !context.task->primary_state)
        missing("native_big_fall_speed_owner");
    const auto result = run_player_movement(
        *context.task->primary_state, *context.input_runtime, player->motion->motion,
        *player->physics, player->parameters, context.rendering.player_coordinates(),
        player_floor_angle_constants(), player_inverse_math(), context.rendering.arithmetic());
    if (!result)
        missing("native_big_fall_speed");
}
// NOTSA: PSetPosition over the shared set_player_position and
// position_player_in_scene owners. The collision work borrows the canonical
// primary allocation; the CharacterSelect preview has no loaded stage land
// table, so the empty landscape path runs the recovered initial/early exit.
std::int32_t set_position(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.task ||
        !context.task->primary_state)
        missing("native_big_fall_set_position_owner");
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
        missing(seam ? seam : "native_big_fall_set_position");
    if (!result.outcome)
        missing("native_big_fall_set_position_outcome");
    return *result.outcome;
}
// NOTSA: PResetPosition over the shared copy-local-speed template. The
// adapter borrows the live Big task/player/motion/coordinate owners; a missing
// fact names the exact boundary instead of supplying a copy.
namespace {
class BigGroundAdapter {
  public:
    using Site = sonic::Site;
    struct Scope {
        ~Scope() {}
    };
    struct Result {};
    BigGroundAdapter(Context &context, Primary, const TaskWorkHandle &, const Player &player)
        : context(context), record(player) {
        if (!context.task || !context.task->primary_state) missing("native_big_fall_reset_position_primary");
        if (!record || !record->physics) missing("native_big_fall_reset_position_player");
        if (!record->motion) missing("native_big_fall_reset_position_motion");
        if (!context.input_runtime) missing("native_big_fall_reset_position_input");
        const auto &gravity = context.bootstrap.gravity;
        gravity_value = NinjaVector{gravity[0], gravity[1], gravity[2]};
    }
    Scope capture_motion() { return {}; }
    Result done(std::optional<std::uint32_t> = {}) { return {}; }
    PlayerTaskState &task() { return *context.task->primary_state; }
    PlayerMotionState &world() { return *record->motion; }
    PlayerOrientation &orientation() { return task().orientation; }
    Player require_player(Site) {
        if (!record || !record->physics) missing("native_big_fall_reset_position_player");
        return record;
    }
    Player player_unchecked() { return record; }
    void require_speed_frame(Site site) {
        (void)task();
        (void)world();
        (void)site;
    }
    NinjaVector &speed(const Player &value) {
        if (!value || !value->physics) missing("native_big_fall_reset_position_player");
        return value->physics->motion.speed;
    }
    NinjaVector &world_speed() { return world().motion.speed; }
    std::uint32_t attributes(const Player &value) {
        if (!value || !value->physics) missing("native_big_fall_reset_position_player");
        return value->physics->attributes;
    }
    std::uint32_t attributes(const Player &value, Site) { return attributes(value); }
    std::uint32_t prior_attributes(const Player &value, Site) {
        if (!value || !value->physics || !value->physics->prior_attributes)
            missing("native_big_fall_reset_position_prior_attributes");
        return *value->physics->prior_attributes;
    }
    const NinjaVector &floor_normal(const Player &value, Site) {
        if (!value || !value->physics || !value->physics->floor_normal)
            missing("native_big_fall_reset_position_floor_normal");
        return *value->physics->floor_normal;
    }
    const NinjaVector &world_gravity(Site) { return gravity_value; }
    std::int32_t &target_yaw() { return world().target_yaw; }
    std::int32_t world_angle(unsigned axis, Site) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle) missing("native_big_fall_reset_position_world_angle");
        return *angle;
    }
    void world_angle(unsigned axis, std::int32_t value) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle) missing("native_big_fall_reset_position_world_angle");
        *angle = value;
    }
    void alignment(const Player &value, float alignment) {
        if (!value || !value->physics) missing("native_big_fall_reset_position_player");
        value->physics->dotp = alignment;
    }
    PlayerParameters &parameters(const Player &value, Site) {
        if (!value) missing("native_big_fall_reset_position_parameters");
        return value->parameters;
    }
    PlayerCoordinates &coordinates() { return context.rendering.player_coordinates(); }
    auto &fp() { return context.rendering.arithmetic(); }
    void coordinate_result(const CoordinateResult &result, Site) {
        if (!result) missing("native_big_fall_reset_position_coordinate");
    }
    void world_to_player(NinjaVector &vector, Site site) {
        coordinate_result(coordinates().world_to_player(orientation(), vector, fp()), site);
    }
    NormalAngles floor_angles(const NinjaVector &normal, Site) {
        const auto result = floor_normal_angles(normal, player_floor_angle_constants(),
                                                player_inverse_math(), fp());
        if (!result.angles || result.failure != CrtAsinFailure::none)
            missing("native_big_fall_reset_position_floor_angles");
        return *result.angles;
    }

  private:
    Context &context;
    Player record;
    NinjaVector gravity_value{};
};
} // namespace
void reset_position(Context &context, Primary primary, const TaskWorkHandle &motion,
                    const Player &player) {
    BigGroundAdapter adapter(context, primary, motion, player);
    (void)sonic::detail::copy_local_speed(adapter);
}
void set_motion(Context &context, const Player &player) {
    if (!context.players.big_motion_assets)
        missing("native_big_set_motion");
    animation::View view{physics(player), player_allocation(context, player)};
    animation::Runtime runtime{&arena(context), context.players.big_motion_assets->resources(),
                               &context.scene.objects};
    const auto result = animation::update(view, runtime, context.rendering.arithmetic());
    if (!result)
        missing("native_big_set_motion_failed");
}
void join_vertices(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    auto &join_mode = player_initialization::bind_join_vertex_mode(player);
    const auto mode = join_mode;
    auto &table = physics(player).animation_tail.join_table;
    if (!table)
        missing("native_big_weld_table_field");
    if (!*table)
        missing("native_big_weld_null_table");
    if (mode == 1) {
        if (!context.model_matrices)
            missing("native_big_join_vertices_model_matrices");
        if (!context.players.big_motion_assets)
            missing("native_big_join_vertices_motion_assets");
        if (!vertex_weld::run_active(**table, arena(context), context.scene, physics(player),
                                     *context.model_matrices, context.rendering.matrix_primitives(),
                                     context.players.big_motion_assets->resources(),
                                     context.players.weld_matrices,
                                     context.rendering.arithmetic()))
            missing("native_big_join_vertices_motion_source");
        return;
    }
    if (mode == 0) {
        vertex_weld::initialize(**table, arena(context), context.scene);
        join_mode = 1;
    } else {
        vertex_weld::restore(**table, arena(context), context.scene);
    }
}
void update_rod(Context &context, const TaskWorkHandle &) {
    const auto view = player_initialization::bind_primary_view(context.task);
    auto work = collision(context, context.task->primary_work);
    if (work->info.size() < 2)
        missing("native_big_rod_collision_info");
    auto &display = context.rendering;
    if (!display.push_current_matrix())
        missing("native_big_rod_matrix_capacity");
    if (view.rotation[2] != 0)
        display.rotate_current_z(view.rotation[2]);
    if (view.rotation[0] != 0)
        display.rotate_current_x(view.rotation[0]);
    if (view.rotation[1] != kHalfTurn)
        display.rotate_current_y(view.rotation[1]);
    auto &first = work->info[0].center;
    first = display.calculate_current_vector(first);
    const auto add = [&display](float left, float right) {
        return fidelity::ExactFloat(display.arithmetic(), left) + right;
    };
    first.x = add(first.x, view.position.x).rounded();
    first.y = add(first.y, view.position.y).rounded();
    first.z = add(first.z, view.position.z).rounded();
    auto &second = work->info[1].center;
    second = display.calculate_current_vector(second);
    second.x = add(second.x, first.x).rounded();
    second.y = add(second.y, first.y).rounded();
    second.z = add(second.z, first.z).rounded();
    display.pop_current_matrix();
}
bool check_view(Context &context, Primary view) {
    auto &display = context.rendering;
    view_check::Services services{[&display](const NinjaVector &point) {
        return display.calculate_current_point(point);
    }};
    constexpr float kViewRadius = 25.0f;
    return view_check::check_view(view.position, kViewRadius, display.view_check_state(), services,
                                  display.arithmetic());
}
void set_z_compare(Context &context, std::uint32_t mode) {
    context.rendering.set_depth_comparison(mode);
}
void reset_z_compare(Context &context) { context.rendering.restore_depth_comparison(); }
void select_palette(Context &context, std::int32_t value) {
    if (!context.display_palette)
        missing("native_big_display_palette_binding");
    context.display_palette(value);
}
void save_attributes(Context &context) {
    render_snapshot::save_attributes(DisplayContext{context}.render_state());
}
void on_attributes(Context &context, std::uint32_t mask, std::uint32_t attributes) {
    render_snapshot::on_attributes(DisplayContext{context}.render_state(), mask, attributes);
}
void load_attributes(Context &context) {
    render_snapshot::load_attributes(DisplayContext{context}.render_state());
}
void save_control(Context &context) {
    render_snapshot::save_control(DisplayContext{context}.render_state());
}
void set_control(Context &context, std::uint32_t value) {
    render_snapshot::set_control(DisplayContext{context}.render_state(), value);
}
void load_control(Context &context) {
    render_snapshot::load_control(DisplayContext{context}.render_state());
}
void push_current_frame(Context &context) {
    if (!context.rendering.push_current_matrix())
        missing("native_big_display_matrix_capacity");
}
void translate_to_collision_center(Context &context, const TaskWorkHandle &primary_work) {
    auto work = collision(context, primary_work);
    if (work->info.empty())
        missing("native_big_display_collision_record");
    const auto &center = work->info[0].center;
    context.rendering.translate_current_matrix(center.x, center.y, center.z);
}
void rotate(Context &context, Axis axis, std::uint16_t angle) {
    switch (axis) {
    case Axis::X:
        context.rendering.rotate_current_x(angle);
        break;
    case Axis::Y:
        context.rendering.rotate_current_y(angle);
        break;
    case Axis::Z:
        context.rendering.rotate_current_z(angle);
        break;
    default:
        missing("native_big_display_rotation_axis");
    }
}
void scale(Context &context, const NinjaVector &value) {
    context.rendering.scale_current_matrix(value.x, value.y, value.z);
}
void pop_frame(Context &context) { context.rendering.pop_current_matrix(); }
void select_body_textures(Context &context) {
    constexpr std::size_t kBig = 7;
    // BigDisplay selects texlist_big, the second BIG-family binding. The first
    // binding is FISHING; the source list pointer names the BIG archive.
    constexpr std::size_t kBigTextureBinding = 1;
    const auto &catalog = context.character_textures;
    if (!catalog.tables || catalog.count <= kBig)
        missing("native_big_display_texture_catalog");
    const auto &table = catalog.tables[kBig];
    if (!table.entries || table.count <= kBigTextureBinding)
        missing("native_big_display_big_texture_list");
    const auto &binding = table.entries[kBigTextureBinding];
    if (!binding.textures || binding.archive != std::string_view("BIG"))
        missing("native_big_display_big_texture_list");
    context.rendering.output().select_texture_list(*binding.textures);
}
void set_white_material(Context &context) { DisplayContext{context}.material(); }
void reset_material(Context &context) { context.rendering.reset_material(); }
std::uint16_t animation_mode(Context &, const Player &player) {
    auto &value = physics(player).animation_mode;
    if (!value)
        missing("native_big_display_animation_mode");
    return static_cast<std::uint16_t>(*value);
}
float animation_frame(Context &context, const Player &player) {
    animation::View view{physics(player), player_allocation(context, player)};
    auto fields = animation::detail::NativeAccess{}.state(view);
    if (!fields.frame)
        missing("native_big_display_animation_frame");
    return *fields.frame;
}
bool has_event_action(Context &context, const TaskWorkHandle &primary_work) {
    try {
        return event_actions::action_head(arena(context), primary_work) != nullptr;
    } catch (const event_actions::Error &) {
        missing("native_big_display_event_work");
    }
}
[[noreturn]] void draw_event_model(Context &) { missing("native_big_display_event_model"); }
[[noreturn]] void draw_edit_object(Context &, std::uint16_t) {
    missing("native_big_display_edit_mode");
}
namespace {
// NOTSA: imported-action adapter for the animated model owner.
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
            missing("native_big_display_motion_keys");
        const auto &keys = resources_->key_arrays.at(*identity);
        if (!keys.bytes || offset + 4 > keys.byte_extent ||
            keys.offset + offset + 4 > keys.bytes->size())
            missing("native_big_display_motion_key_extent");
        std::memcpy(&result, keys.bytes->data() + keys.offset + offset, 4);
        return result;
    }

  private:
    const animation::Motion *motion_;
    const animation::Resources *resources_;
    const std::vector<animation::Node> &nodes() {
        if (!motion_->data.id)
            missing("native_big_display_motion_data");
        return resources_->node_arrays.at(*motion_->data.id);
    }
};
void submit_action(Context &context, character_pack::ResourceId root,
                   animated_model::Motion *motion, float frame) {
    if (!context.model_environment)
        missing("native_big_display_model_environment");
    object_draw::Context draw{context.rendering, *context.model_environment};
    // The source ds_ActionClip computes the scale magnitude and passes it, but
    // this build stores zero in CallbackModelScale before and after the draw,
    // so the canonical no-scale owner is the same arithmetic.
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
        missing("native_big_display_animation_table");
    }
    const auto &resource = content->records.at(animation).action;
    if (!animated_model::drawing_enabled(DisplayContext{context}.draw_state()))
        return;
    if (resource.status == animation::ResourceStatus::Unavailable)
        missing("native_big_display_action_" + resource.unavailable_reason);
    if (resource.status == animation::ResourceStatus::KnownNull) {
        submit_action(context, 0, nullptr, frame);
        return;
    }
    if (!context.players.big_motion_assets)
        missing("native_big_display_animation_runtime");
    const auto &resources = context.players.big_motion_assets->resources();
    const auto &action = resources.actions.at(resource.identity);
    if (!action.object.id || !action.motion.id) {
        submit_action(context,
                      action.object.id ? static_cast<character_pack::ResourceId>(*action.object.id) : 0,
                      nullptr, frame);
        return;
    }
    ImportedMotionView motion(resources.motions.at(*action.motion.id), resources);
    submit_action(context, static_cast<character_pack::ResourceId>(*action.object.id), &motion,
                  frame);
}
bool paused(Context &context) {
    const auto mode = context.bootstrap.game_mode;
    return mode == 16 || mode == 25;
}
void destroy(Context &, const TaskHandle &) { missing("native_big_destruct"); }
void update_held_task(Context &, const TaskWorkHandle &) { missing("native_big_held_task"); }
// NOTSA: native boundary for CharacterShadow; source seam declared in the Big core.
void character_shadow(Context &context, Primary task, const Player &player) {
    auto &state = physics(player);
    const auto field = [](auto &value, const char *boundary) -> auto & {
        if (!value)
            missing(boundary);
        return *value;
    };
    namespace shadow = sadx::character_shadow;
    shadow::ShadowWork work{
        field(state.shadow_angle_x, "native_big_shadow_angle_x"),
        field(state.shadow_angle_z, "native_big_shadow_angle_z"),
        state.shadow_attributes_top,
        field(state.shadow_attributes_bottom, "native_big_shadow_attributes_bottom"),
        field(state.shadow_top_y, "native_big_shadow_top_y"),
        field(state.shadow_bottom_y, "native_big_shadow_bottom_y"),
        field(state.shadow_prior_attributes_top, "native_big_shadow_prior_attributes_top"),
        field(state.shadow_prior_attributes_bottom, "native_big_shadow_prior_attributes_bottom"),
        field(state.shadow_scale, "native_big_shadow_scale")};
    const shadow::Body body{task.position.x, task.position.y, task.position.z,
                            task.rotation[1], task.player_index};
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
                missing("native_big_shadow_land_list");
            return {};
        }
        fidelity::ExactFloat horizontal_distance(const NinjaVector &) override {
            missing("native_big_shadow_distance");
        }
        shadow::ShadowHit get_zx_shadow(const NinjaVector &,
                                        const shadow::LandCandidate &) override {
            missing("native_big_shadow_water_polygon");
        }
        shadow::ShadowHit polygon_test(const NinjaVector &, const shadow::LandCandidate &) override {
            missing("native_big_shadow_polygon");
        }
        void splash() override { missing("native_big_shadow_splash"); }
        void ripple(std::uint8_t, const NinjaVector &,
                    const std::array<std::int32_t, 3> &) override {
            missing("native_big_shadow_ripple");
        }
        // NOTSA: the shared native DrawCharacterShadow body; BigActorAssets has
        // no shadow object of its own, so the common import is borrowed from the
        // Gamma actor content.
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
void stand_tail(Context &, const TaskWorkHandle &) { missing("native_big_stand_tail"); }
character_pack::ObjectResource &equipment_object(Context &context, unsigned table_index) {
    if (table_index < 31 || table_index >= 37)
        missing("native_big_equipment_object_row");
    return context.scene.objects.object(assets(context).equipment_objects[table_index - 31]);
}
character_pack::ResourceId equipment_identity(Context &context, unsigned table_index) {
    if (table_index < 31 || table_index >= 37)
        missing("native_big_equipment_object_row");
    return assets(context).equipment_objects[table_index - 31];
}
character_pack::ResourceId equipment_model(Context &context, unsigned table_index) {
    if (table_index < 2 || table_index >= 4)
        missing("native_big_equipment_model_row");
    return assets(context).equipment_models[table_index - 2];
}
float &morph_amount(Context &context, const Player &player) {
    return extra(context, player).morph_amount;
}
bool check_morph(Context &, const TaskWorkHandle &) { missing("native_big_check_morph"); }
void morph_vertices(Context &, unsigned, float) { missing("native_big_morph_vertices"); }
// NOTSA: the Big initialization-effect child reads BIG_OBJECTS rows 26..28 and
// BIG_MOTIONS row 0. The shared executor owns the rest.
struct BigEffectCalls final : character_initialization_effect::Calls {
    native::PlayerSystem &players;
    character_pack::SceneState *scene;
    TaskScheduler &scheduler;
    bootstrap::State &bootstrap;
    native::Display &rendering;
    explicit BigEffectCalls(Context &context)
        : players(context.players), scene(&context.scene), scheduler(context.scheduler),
          bootstrap(context.bootstrap), rendering(context.rendering) {}
    character_initialization_effect::Handle object_slot(unsigned index) override {
        const auto &objects = actor_assets().effect_objects;
        if (index < 26 || index > 28)
            missing("native_big_effect_object_slot");
        return objects[index - 26];
    }
    character_initialization_effect::Handle motion_slot(unsigned index) override {
        if (index != 0)
            missing("native_big_effect_motion_slot");
        return actor_assets().effect_motion;
    }
    void set_object_sibling(character_initialization_effect::Handle object,
                            character_initialization_effect::Handle sibling) override {
        if (!scene)
            missing("native_big_effect_scene");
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
            missing("native_big_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("native_big_effect_event_arena");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("native_big_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("native_big_effect_event_work");
        event_face::Work work;
        if (!arena->read(event, kEventFaceOffset, &work, sizeof(work)))
            missing("native_big_effect_event_face");
        event_face::PinnedServices services{&bootstrap.random_seed};
        event_face::update(work, services);
        if (!arena->write(event, kEventFaceOffset, &work, sizeof(work)))
            missing("native_big_effect_event_face");
    }
    void store_player_face(unsigned index,
                           const character_initialization_effect::FaceWork *face) override {
        auto &registry = players.registry;
        if (index >= registry.players.size() || !registry.players[index])
            missing("native_big_effect_player");
        auto &player = registry.players[index];
        if (!player->physics)
            missing("native_big_effect_player_physics");
        player->physics->face_work = face;
    }
    character_initialization_effect::EventFace event_face(unsigned index) override {
        auto &registry = context.players.registry;
        // The executor's event face is playertwp[index]->ewp (taskwk +0x3c).
        if (index >= registry.primary.size() || !registry.primary[index] ||
            index >= registry.tasks.size() || !registry.tasks[index])
            missing("native_big_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("native_big_effect_event_arena");
        const auto arena = context.scheduler.work_arena();
        if (!arena)
            missing("native_big_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("native_big_effect_event_work");
        event_face::Work work;
        if (!arena->read(event, kEventFaceOffset, &work, sizeof(work)))
            missing("native_big_effect_event_face");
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
            missing("native_big_effect_face_morph_object");
        std::int16_t node_index = 0;
        try {
            face_morph::morph_face_objects(object, face, node_index, context.scene.objects,
                                           context.scene.geometry,
                                           context.scene.geometry.pack(),
                                           context.rendering.arithmetic());
        } catch (const std::exception &) {
            missing("native_big_effect_face_morph");
        }
    }

  private:
    native::BigActorAssets &actor_assets() {
        if (!players.big_assets)
            missing("native_big_actor_assets");
        return *players.big_assets;
    }
    static constexpr std::uint32_t kEventFaceOffset = 0x5c;
};
// NOTSA: Big child B reads the player task presence, the player's vertical
// speed, and the imported BIG_MODELS rows 0/1. The rod chain deformation
// borrows the scene geometry and the engine matrix owner.
struct BigChildCalls final : ChildCalls {
    native::PlayerSystem &players;
    character_pack::SceneState *scene;
    native::Display &rendering;
    explicit BigChildCalls(Context &context)
        : players(context.players), scene(&context.scene), rendering(context.rendering) {
        math_ = std::make_unique<NinjaMath>(
            rendering.matrix_primitives().source_math(rendering.arithmetic()));
    }
    bool player_present(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.primary.size())
            missing("native_big_child_player_index");
        return registry.primary[index] != nullptr;
    }
    void set_object_model(character_pack::ResourceId object,
                          character_pack::ResourceId model) override {
        if (!scene)
            missing("native_big_child_scene");
        scene->objects.object(object).model = model;
    }
    float player_vertical_speed(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.motion.size() || !registry.motion[index])
            missing("native_big_child_player_motion");
        return registry.motion[index]->motion.speed.y;
    }
    ChildRodTrig &rod_trig() override { return trig_; }
    fidelity::Context &arithmetic() override { return rendering.arithmetic(); }
    void deform_rod(std::int32_t angle) override {
        if (!scene)
            missing("native_big_child_scene");
        if (!players.big_assets)
            missing("native_big_child_actor_assets");
        const auto &asset = *players.big_assets;
        const auto source_model = scene->geometry.model(asset.swap_models[0]);
        const auto destination_model = scene->geometry.model(asset.swap_models[1]);
        auto &source_points = scene->geometry.vector_words(source_model.points);
        auto &destination_points = scene->geometry.vector_words(destination_model.points);
        const ChildRodGeometry geometry{source_points.data(), source_model.vertex_count,
                                        destination_points.data(), destination_model.vertex_count};
        const auto result = deform_rod_vertices(geometry, angle,
                                                rendering.matrix_primitives(),
                                                rendering.arithmetic());
        if (result == ChildRodFailure::geometry)
            missing("native_big_child_rod_geometry");
        if (result == ChildRodFailure::transform)
            missing("native_big_child_rod_transform");
    }
    struct Trig final : ChildRodTrig {
        explicit Trig(const std::unique_ptr<NinjaMath> &math) : math(math) {}
        const std::unique_ptr<NinjaMath> &math;
        X87Value cosine(std::int32_t angle) override {
            if (!math)
                missing("native_big_child_rod_trig");
            return math->cos_extended(angle);
        }
    };
    std::unique_ptr<NinjaMath> math_;
    Trig trig_{math_};
};
// NOTSA: the fishing HUD's guard owners. MissedFrames is the session's pending
// logic ticks; HideHud, IsTwinkleCircuit, ulGlobalMode and GetMiClearStatus are
// guest-only owners that no native state owns yet. The HUD task is created only
// for Big at player index zero, so the CharacterSelect preview never reaches
// this callback.
struct BigHudCalls final : HudCalls {
    native::Display &rendering;
    explicit BigHudCalls(Context &context) : rendering(context.rendering) {}
    HudGuardState guards() override {
        (void)rendering;
        missing("native_big_hud_guards");
    }
    void draw_weight_and_life() override { missing("native_big_hud_draw_body"); }
};
namespace {
std::shared_ptr<ChildSwapWork> make_child_swap(Context &context, unsigned object,
                                               unsigned original_model,
                                               unsigned swapped_model) {
    const auto &asset = assets(context);
    if (object >= asset.swap_objects.size() || original_model >= asset.swap_models.size() ||
        swapped_model >= asset.swap_models.size())
        missing("native_big_child_swap_rows");
    auto work = std::make_shared<ChildSwapWork>();
    work->object = asset.swap_objects[object];
    work->original_model = asset.swap_models[original_model];
    work->swapped_model = asset.swap_models[swapped_model];
    work->calls = std::make_shared<BigChildCalls>(context);
    return work;
}
} // namespace
TaskHandle create_child_task(Context &context, unsigned kind, std::int32_t level, std::uint8_t index) {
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
        // BIG_OBJECTS row 27 swaps BIG_MODELS row 1 and restores row 0.
        swap = make_child_swap(context, 0, 0, 1);
        break;
    case 2:
        flags = 2;
        callback = hud_main;
        break;
    default:
        missing("native_big_child_task_kind");
    }
    const auto created = context.scheduler.create_element(flags, level, callback);
    if (!created || !created.task)
        return {};
    store_child_index(context, created.task, index);
    if (kind == 0) {
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = std::make_shared<BigEffectCalls>(context);
        created.task->auxiliary_native_work = std::move(work);
    } else if (kind == 1) {
        created.task->auxiliary_native_work = std::move(swap);
    } else if (kind == 2) {
        auto work = std::make_shared<HudWork>();
        work->calls = std::make_shared<BigHudCalls>(context);
        created.task->auxiliary_native_work = std::move(work);
    }
    return created.task;
}
TaskHandle create_lure_task(Context &, const TaskHandle &) { missing("native_big_lure_task"); }
} // namespace sadx::big_selection
