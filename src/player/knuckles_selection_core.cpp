#include "player/knuckles_selection_core.hpp"

#include "engine/sprite_registry.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/animation/animation_engine.hpp"
#include "player/player_heading.hpp"

#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>

namespace sadx::knuckles_selection {
namespace {
constexpr std::uint8_t kKnuckles = 3;
constexpr std::uint16_t kFollowFloorReference = 32;
constexpr std::uint16_t kOnCollision = 2;
constexpr std::uint16_t kSkipVertexJoin = 256;
constexpr std::uint32_t kCollisionEnable = 16;
constexpr std::uint16_t kIdleTimerReset = 65535;
constexpr std::uint16_t kIdleTimerLimit = 0x78;
constexpr std::uint16_t kIdleEquipmentFlag = 0x20;
constexpr std::uint16_t kActionBitsMask = 3;
constexpr std::uint16_t kIdleLoopMask = 15;
constexpr std::uint16_t kIdleTaskTimer = 0x00b4;
constexpr std::uint16_t kIdleRequestedAnimation = 0x23;
constexpr std::int32_t kIdleCameraStageLimit = 0xf00;
constexpr std::int16_t kIdleCameraMode = 0x44;
constexpr std::int32_t kIdleTransitionSound = 0x319;
constexpr std::int32_t kIdleLoopSound = 0x318;
constexpr std::int32_t kIdleClampSound = 0x15;
constexpr std::uint16_t kThruAnimation = 39;
constexpr std::uint16_t kShakAnimation = 40;
constexpr float kViewRadius = 20.0f;
// KnucklesDisplay's source literals and gates.
constexpr std::uint32_t kDisplayZCompare = 1;
constexpr std::uint16_t kDisplayCounterStatus = 0x100;
constexpr std::uint16_t kDisplaySpecialRequest = 0x22;
constexpr std::uint8_t kDisplayCounterMask = 0x11;
constexpr std::uint8_t kDisplayCounterSpecialMask = 1;
constexpr std::uint16_t kDisplayAnimationOverride = 0x10;
constexpr std::uint16_t kSkipDisplayBody = 2; // taskwk + 0x06 wtimer bit
constexpr std::int16_t kGeneratedAnimationMode = 2;
constexpr std::uint32_t kEnableConstantMaterial = 0x10;
constexpr std::uint8_t kDigMode = 19;   // MD_KNUCK_DIGD
constexpr std::uint8_t kDigUpMode = 20; // MD_KNUCK_DIGU
constexpr float kModelCenterHeight = 0.5f;
constexpr std::uint32_t kHalfTurn = 0x8000;
constexpr std::uint32_t kStatusLowBits = 3;
constexpr std::uint16_t kGlideAnimation = 0x0e;
constexpr std::int32_t kGlideRotation = 0x2000;
constexpr float kGlideScaleX = 0.7f, kGlideScaleY = 1.1f, kGlideScaleZ = 0.8f;
constexpr std::uint16_t kTrailingAnimationA = 0x0d;
constexpr std::uint16_t kTrailingAnimationB = 0x0e;
constexpr float kTrailingFrameStep = 2.0f;
// Knuckles_Act1's damage gate and stand-chain literals.
constexpr std::uint16_t kHurt = 4;
constexpr std::uint16_t kHurtReactionStatus = 0x800;
constexpr std::uint16_t kStatusHighBit = 0x8000;
constexpr std::uint16_t kStatusHighClear = 0x7fff;
constexpr std::uint16_t kItemHighBit = 0x8000;
constexpr std::uint16_t kItemLowBitsClear = 0xfffc;
constexpr std::uint16_t kDamageHighByteKeep = 0xc6ff;
// Knuckles_Act1 case 16's held-object bit, tested before the next-action gate.
constexpr std::uint16_t kHeldObjectStatus = 0x800;
constexpr std::uint16_t kWaitTimerKeep = 0x7ff0;
constexpr std::uint8_t kStagePickupMode = 0x35;   // MD_KNUCK_CNADE_START
constexpr std::uint16_t kStagePickupAnimation = 0x6f;
constexpr std::uint32_t kStageActionArgument = 0x723801;
constexpr std::uint16_t kWalkAnimation = 9;
// KnucklesMaximumHeatAttack_Main's source gate and binary32 constants:
// 120 is the idle clamp, 3 selects every fourth tick, and the three pinned
// binary32 words are 1/120, 1.0 and 0.5.
constexpr std::int16_t kHeatAttackTimerMax = 0x78;
constexpr std::int16_t kHeatAttackParticleMask = 3;
constexpr float kHeatAttackParticleStep = 0.008333334f;
// Knuckles_Upgrades: playerwk+4 equipment bits and the two model lists they
// select. KNUCKLES_OBJECTS rows 58..73 receive one model each in table order.
constexpr std::uint16_t kUpgradeMask = 0x60;
constexpr std::uint16_t kFightingGloves = 0x20;
constexpr std::uint16_t kShovelClaw = 0x40;
constexpr unsigned kFirstEquipmentObjectRow = 58;
using EquipmentModels = std::array<std::uint8_t, 16>;
constexpr EquipmentModels kNoUpgradeModels = {
    7, 8, 9, 10, 11, 12, 13, 14, 7, 8, 9, 10, 11, 12, 13, 14};
constexpr EquipmentModels kFightingGlovesModels = {
    15, 16, 17, 18, 19, 20, 21, 22, 15, 16, 17, 18, 19, 20, 21, 22};
constexpr EquipmentModels kShovelClawModels = {
    7, 8, 0, 10, 11, 12, 2, 14, 7, 8, 0, 10, 11, 12, 2, 14};
constexpr EquipmentModels kFightingGlovesShovelClawModels = {
    15, 16, 1, 18, 19, 20, 3, 22, 15, 16, 1, 18, 19, 20, 3, 22};
// The death-zone rescue probes the other player positions within 0.01 units.
constexpr float kDeathZoneSeparation = 0.010000001f;
enum class Mode : std::uint8_t { // MD_KNUCK, SADXEnumsNew.h names
    Initialize = 0,              // MD_KNUCK_INIT
    Stand = 1,                   // MD_KNUCK_STND
    Walk = 2,                    // MD_KNUCK_WALK
    Roll = 4,                    // MD_KNUCK_ROLL
    Fall = 9,                    // MD_KNUCK_FALL
    Stop = 10,                   // MD_KNUCK_STOP
    Glide = 11,                  // MD_KNUCK_GLID
    Turn = 12,                   // MD_KNUCK_GTRN
    Plon = 16,                   // MD_KNUCK_PLON
    Hmg0 = 18,                   // MD_KNUCK_HMG0
    Dig = 19,                    // MD_KNUCK_DIGD
    Punch = 26,                  // MD_KNUCK_PUNC
    Doza = 50,                   // MD_KNUCK_DOZA
    Kill = 51,                   // MD_KNUCK_KILL
    S3a2Cart = 52,               // MD_KNUCK_S3A2_CART
    CnadeLoop = 54,              // MD_KNUCK_CNADE_LOOP
    Edit = 57                    // MD_KNUCK_EDIT forced by CheckEditMode
};
enum class GameMode : std::int32_t { // MD_GameMode, SADXEnumsNew.h names
    Action = 4,                      // MD_ACTION
    Adventure = 5,                   // MD_ADVENTURE
    Trial = 9,                       // MD_TRIAL
    Mission = 10                     // MD_MISSION
};

// NOTSA: named entry step; captured primary/motion/player are source locals.
void enter(Context &context, Primary task, const TaskWorkHandle &primary_work,
           const TaskWorkHandle &motion, const Player &player) {
    const auto flags = task.status;
    bool aligned = false;
    if ((flags & kFollowFloorReference) != 0) {
        const auto comparison = exact(context, vertical_speed(context, motion)).compare(0.0f);
        aligned = comparison == X87Comparison::less || comparison == X87Comparison::equal;
    }
    if (!aligned) {
        task.status = flags & ~kOnCollision;
    } else {
        task.status = flags | kOnCollision;
        task.rotation[0] = floor_angle(context, primary_work, 0);
        task.rotation[2] = floor_angle(context, primary_work, 2);
    }
    // The idle timer runs before the edit-mode gate and the action update.
    update_idle_state(context, task, player);
    if (check_edit_mode(context) != 0)
        task.mode = static_cast<std::uint8_t>(Mode::Edit);
    else if (static_cast<Mode>(task.mode) != Mode::Kill)
        update_action_state(context, task, motion, player);
    if (!has_collision(context, primary_work))
        return;
    auto &attributes = collision_attributes(context, primary_work, 2);
    attributes = static_cast<Mode>(task.mode) == Mode::CnadeLoop ? attributes & ~kCollisionEnable
                                                                 : attributes | kCollisionEnable;
}

// NOTSA: mode 0 is one named source step, not a replacement actor factory.
Player initialize(Context &context, const TaskHandle &object, Primary task,
                  const TaskWorkHandle &primary_work, const TaskWorkHandle &motion) {
    const auto index = task.player_index; // captured before the character store
    task.character = kKnuckles;
    initialize_player(context, index, object);
    auto player = player_for_motion(context, motion);
    bind_animation_table(context, player);
    requested_animation(context, player) = 0;
    initialize_collision(context, object, 5, 0);
    collision_first_extent(context, primary_work) = player_radius(context, player);
    task.mode = static_cast<std::uint8_t>(Mode::Stand);
    load_character_textures(context, kKnuckles);
    bind_weld_table(context, player);
    idle_timer(context, player) = kIdleTimerReset;
    initialize_auxiliary(context, index);
    (void)create_child_task(context, 0, 3, index);
    (void)create_child_task(context, 1, 3, index);
    object->destructor = destructor_callback(context);
    object->display = display_callback(context);
    if (event_cancel(context) != 1 &&
        (game_mode(context) == static_cast<std::int32_t>(GameMode::Action) ||
         game_mode(context) == static_cast<std::int32_t>(GameMode::Mission) ||
         game_mode(context) == static_cast<std::int32_t>(GameMode::Trial))) {
        (void)create_radar_task(context);
    }
    // The heat-attack child also receives a source pointer to the idle timer.
    // Its consumer is unrecovered and the timer is not a task allocation, so
    // the binding publishes the player index only.
    (void)create_child_task(context, 2, 3, index);
    // Source order: z, y, then x.
    auto &reference = state(context).position_reference;
    reference.z = 0;
    reference.y = 0;
    reference.x = 0;
    return player;
}

// NOTSA: the source guards each full angle word before narrowing the store.
void rotate_task(Context &context, Primary task, Axis axis) {
    const auto value = task.rotation.at(static_cast<unsigned>(axis));
    if (value != 0)
        rotate(context, axis, static_cast<std::uint16_t>(value));
}
// NOTSA: the source's placement carry negates the full yaw word.
void rotate_task_yaw(Context &context, Primary task) {
    const auto value = 0U - static_cast<std::uint32_t>(task.rotation[1]);
    if (value != 0)
        rotate(context, Axis::Y, static_cast<std::uint16_t>(value));
}
// NOTSA: the ordinary body orientation carries a half turn before the yaw.
void rotate_orientation_yaw(Context &context, Primary task) {
    const auto value = kHalfTurn - static_cast<std::uint32_t>(task.rotation[1]);
    if (value != 0)
        rotate(context, Axis::Y, static_cast<std::uint16_t>(value));
}
// NOTSA: the source's unit-frame carry places the player center at half height.
void place_body(Context &context, Primary task, const TaskWorkHandle &primary_work,
                const Player &player) {
    push_unit_frame(context);
    const auto center =
        (exact(context, player_height(context, player)) * kModelCenterHeight).rounded();
    const NinjaVector local{0, center, 0};
    rotate_task(context, task, Axis::Z);
    rotate_task(context, task, Axis::X);
    rotate_task_yaw(context, task);
    auto offset = calculate_vector(context, local);
    pop_frame(context);
    offset.x = (exact(context, offset.x) + task.position.x).rounded();
    offset.y = (exact(context, offset.y) + task.position.y).rounded();
    offset.z = (exact(context, offset.z) + task.position.z).rounded();
    if (task.mode == kDigMode || task.mode == kDigUpMode)
        dig_offset(context, task, player, offset);
    translate(context, offset);
    store_collision_center(context, primary_work, offset);
}
// NOTSA: ordinary action orientation; KILL and CART keep their source branches.
void draw_orientation(Context &context, Primary task, const Player &player,
                      std::uint16_t animation) {
    if (animation == static_cast<std::uint16_t>(Mode::Kill))
        kill_orientation(context, task, player);
    if (animation == static_cast<std::uint16_t>(Mode::S3a2Cart))
        cart_orientation(context, task, player);
    rotate_task(context, task, Axis::Z);
    rotate_task(context, task, Axis::X);
    rotate_orientation_yaw(context, task);
    if (animation == kGlideAnimation && (task.status & kStatusLowBits) != 0) {
        translate(context, {0, -1.0f, 0});
        rotate(context, Axis::Z, kGlideRotation);
        scale(context, {kGlideScaleX, kGlideScaleY, kGlideScaleZ});
    }
}
// NOTSA: the source draws two earlier frames for the slide/ice animations.
// The wrap count comes from the requested action, the drawn action from the
// effective animation word.
void draw_trailing(Context &context, const Player &player, std::uint16_t requested,
                   std::uint16_t animation, float frame) {
    const auto count = animation_frame_count(context, player, requested);
    auto current = frame;
    for (unsigned copy = 0; copy < 2; ++copy) {
        current = (exact(context, current) - kTrailingFrameStep).rounded();
        if (exact(context, current).compare(0.0f) == X87Comparison::less)
            current = (exact(context, current) + count).rounded();
        draw_table_action(context, player, animation, current);
    }
}
// NOTSA: the ordinary body frame; the special branches remain named seams.
void draw_body(Context &context, Primary task, const TaskWorkHandle &primary_work,
               const Player &player, std::uint16_t animation) {
    select_palette(context, 2);
    save_control(context);
    set_control(context, kEnableConstantMaterial);
    set_white_material(context);
    push_current_frame(context);
    place_body(context, task, primary_work, player);
    draw_orientation(context, task, player, animation);
    if (has_event_action(context, primary_work)) {
        draw_event_model(context);
    } else if (animation_mode(context, player) == kGeneratedAnimationMode) {
        draw_generated_action(context, player, animation_frame(context, player));
    } else {
        const auto frame = animation_frame(context, player);
        draw_table_action(context, player, animation, frame);
        if ((animation == kTrailingAnimationA || animation == kTrailingAnimationB) &&
            (task.status & kStatusLowBits) != 0) {
            draw_trailing(context, player, requested_animation(context, player), animation,
                          frame);
            // The trailing branch resets material before the common pop.
            reset_material(context);
        }
    }
    pop_frame(context);
    reset_material(context);
    restore_control(context);
    select_palette(context, 0);
}

// NOTSA: the death-zone rescue walks the other player positions until one is
// far enough away, then nudges out over the frame history. IsInDeathZone_ and
// GetPlayerPosition stay seams until their bodies land.
void rescue_from_death_zone(Context &context, Primary task) {
    if (!is_in_death_zone(context, task))
        return;
    std::uint8_t frame = 1;
    float dx = 0, dz = 0;
    do {
        NinjaVector position{};
        other_player_position(context, task.player_index, static_cast<std::int8_t>(frame), position);
        dx = position.x - task.position.x;
        dz = position.z - task.position.z;
        if (kDeathZoneSeparation < dx * dx + dz * dz)
            break;
        ++frame;
    } while (frame < 128);
    frame = 128;
    task.position.x = dx + task.position.x;
    task.position.z = dz + task.position.z;
    do {
        if (!is_in_death_zone(context, task))
            break;
        --frame;
        task.position.x = dx + task.position.x;
        task.position.z = dz + task.position.z;
    } while (frame != 0);
}

// NOTSA: named common tail step; runs after every mode in source order.
void common_tail(Context &context, const TaskHandle &object, Primary task,
                 const TaskWorkHandle &motion, const Player &player) {
    set_motion(context, player);
    update_upgrades(context, player);
    if ((task.status & kSkipVertexJoin) == 0)
        join_vertices(context, task, motion, player);
    display(context, object);
    if (has_held_task(context, player))
        update_held_task(context, motion);
    character_shadow(context, task, player);
    update_collision_shape(context, task, player);
    update_reference_position(context, task);
    state(context).tail_word = 0;
    if (requested_animation(context, player) != kThruAnimation &&
        requested_animation(context, player) != kShakAnimation) {
        calculate_collision_range(context, task);
        enter_collision_list(context, task);
    }
    underwater(context, task, motion, player);
}
} // namespace

void display(Context &context, const TaskHandle &object) {
    const auto player = player_for_motion(context, object->motion_work);
    const auto primary_work = object->primary_work;
    auto task = primary(context, primary_work);
    if (!check_view(context, task, kViewRadius))
        return;
    set_z_compare(context, kDisplayZCompare);
    auto animation = requested_animation(context, player);
    if (animation_mode(context, player) == kGeneratedAnimationMode)
        animation = current_animation(context, player);
    if ((task.status & kDisplayCounterStatus) != 0 && !paused(context)) {
        auto &counter = display_counter(context, player);
        counter = static_cast<std::uint16_t>(counter + 1U);
        const auto mask = requested_animation(context, player) == kDisplaySpecialRequest
                              ? kDisplayCounterSpecialMask
                              : kDisplayCounterMask;
        if ((static_cast<std::uint8_t>(counter) & mask) != 0)
            animation = kDisplayAnimationOverride;
    }
    if ((wait_timer(context) & kSkipDisplayBody) == 0) {
        select_body_textures(context);
        draw_body(context, task, primary_work, player, animation);
    }
    reset_z_compare(context);
    if (paused(context))
        draw_character_shadow(context, task, player);
}

void update_idle_state(Context &context, Primary task, const Player &player) {
    if (!player)
        return;
    if ((equipment(context, player) & kIdleEquipmentFlag) == 0) {
        idle_timer(context, player) = kIdleTimerReset;
        return;
    }
    const auto mode = static_cast<Mode>(task.mode);
    if (mode == Mode::Doza || mode == Mode::Kill || mode == Mode::Punch ||
        mode == Mode::Hmg0)
        return;
    const auto timer = static_cast<std::int16_t>(idle_timer(context, player));
    if (timer < 0)
        return;
    const auto attack_held =
        (held_buttons(context, task.player_index) & attack_buttons(context)) != 0;
    const auto action_bits = (task.status & kActionBitsMask) != 0;
    const auto action_mode = mode == Mode::Stand || mode == Mode::Walk || mode == Mode::Stop;
    if (!attack_held || !action_bits || !action_mode) {
        if (timer == static_cast<std::int16_t>(kIdleTimerLimit)) {
            const auto stage_word = (static_cast<std::int32_t>(stage(context)) << 8) |
                                    static_cast<std::int32_t>(act(context));
            if (stage_word < kIdleCameraStageLimit)
                set_event_camera(context, kIdleCameraMode, 0);
            start_idle_camera_effect(context);
            reset_idle_camera_effect(context);
            task_timer(context, task) = kIdleTaskTimer;
            task.mode = static_cast<std::uint8_t>(Mode::Hmg0);
            requested_animation(context, player) = kIdleRequestedAnimation;
        }
        idle_timer(context, player) = kIdleTimerReset;
        stop_id(context);
        if (static_cast<Mode>(task.mode) != Mode::Dig)
            play_one_shot(context, kIdleTransitionSound, 0, 0, 0);
        return;
    }
    // The source increments through the 16-bit timer word, then tests the signed result.
    const auto incremented = static_cast<std::uint16_t>(static_cast<std::uint16_t>(timer) + 1U);
    idle_timer(context, player) = incremented;
    if (static_cast<std::int16_t>(incremented) < static_cast<std::int16_t>(kIdleTimerLimit)) {
        if ((incremented & kIdleLoopMask) == 0)
            play_loop(context, kIdleLoopSound, 0, 0, 0);
    } else {
        idle_timer(context, player) = kIdleTimerLimit;
        if (timer != static_cast<std::int16_t>(kIdleTimerLimit)) {
            start_held_camera_effect(context);
            stop_id(context);
            play_one_shot(context, kIdleClampSound, 0, 0, 0);
        }
    }
    auto &speed = speed_x(context, player);
    if (0.5f < speed) {
        const auto half = exact(context, 0.5f);
        auto adjusted = half - speed;
        adjusted = adjusted * 0.5f;
        adjusted = adjusted + speed;
        speed = adjusted.rounded();
    }
}

// The reached prefix of Knuckles_Act1: the Chao branch, the damage gate and
// MD_KNUCK_STND's transition chain. The chain's first nonzero result stops the
// frame; every later mode body stays unrecovered and fails loudly.
void update_action_state(Context &context, Primary task, const TaskWorkHandle &motion,
                         const Player &player) {
    const auto current_stage = stage(context);
    if (current_stage >= 39 && current_stage <= 42)
        chao_setup(context, motion, player, task.player_index);
    // The source takes the no-damage branch when playerwk is null (the
    // pre-initialization frame) or when the item high bit is clear.
    const bool damage_item = player && (item_word(context, player) & kItemHighBit) != 0;
    if (!damage_item) {
        auto &wait = wait_timer(context);
        if (wait == 0) {
            if (!check_damage(context, task, player)) {
                task.status = static_cast<std::uint16_t>(task.status & kStatusHighClear);
            } else {
                task.status = static_cast<std::uint16_t>(task.status | kStatusHighBit);
                if ((task.status & kHurtReactionStatus) != 0)
                    hurt_reaction(context, motion);
                task.status = static_cast<std::uint16_t>(task.status & kDamageHighByteKeep);
                auto &item = item_word(context, player);
                if ((item & 3) == 0)
                    scatter_rings(context, task.player_index);
                else
                    item = static_cast<std::uint16_t>(item & kItemLowBitsClear);
            }
        } else if (wait != kWaitTimerKeep) {
            task.status = static_cast<std::uint16_t>(task.status & ~kHurt);
            wait = static_cast<std::uint16_t>(wait - 1U);
        }
    } else {
        task.status = static_cast<std::uint16_t>(task.status | kStatusHighBit);
        wait_timer(context) = 0;
    }
    switch (static_cast<Mode>(task.mode)) {
    case Mode::Initialize:
        // The source switch has no case 0; mode zero's work is the run switch.
        break;
    case Mode::Stand:
        // Source order: the six transition checkers, then the Chao-stage
        // pickup/action pair, then the analog/speed walk gate.
        if (check_next_action(context, task, motion, player) ||
            check_fall(context, task, motion, player) ||
            check_dig(context, motion, player) ||
            check_jump(context, task, player) || check_grab(context, task, motion) ||
            check_attack(context, task))
            return;
        if (stage_pickup(context, task, motion, player)) {
            task.mode = kStagePickupMode;
            requested_animation(context, player) = kStagePickupAnimation;
        } else if (stage_action(context, task, motion, player, kStageActionArgument)) {
            return;
        }
        if (analog_input(context, task, motion, player) ||
            exact(context, speed_x(context, player)).compare(0.0f) != X87Comparison::equal) {
            task.mode = static_cast<std::uint8_t>(Mode::Walk);
            requested_animation(context, player) = kWalkAnimation;
            return;
        }
        // Source case 1 ends here; the idle path has no timer or animation store.
        break;
    case Mode::Fall:
        // Source case 9 (shared with MD_KNUCK_DIGT) re-tests the next-action
        // gate first. The reached preview carries kNextAction, so the action
        // transition runs and the fall continuation is not entered.
        if (check_next_action(context, task, motion, player))
            return;
        unrecovered_mode(context, task.mode);
    case Mode::Plon:
        // Source case 16 tests the held-object bit before the next-action gate;
        // the reached status is clear, so only KnucklesCheckNextAction runs and
        // its result is discarded (the case always returns).
        if ((task.status & kHeldObjectStatus) != 0)
            unrecovered_mode(context, task.mode);
        (void)check_next_action(context, task, motion, player);
        break;
    default:
        unrecovered_mode(context, task.mode);
    }
}

// The source switch masks the equipment byte with the two Knuckles upgrade
// bits. It writes the model rows first, then the shared hand-index block.
void update_upgrades(Context &context, const Player &player) {
    const EquipmentModels *models = nullptr;
    auto hand_index_set = HandIndexSet::Hand;
    switch (equipment(context, player) & kUpgradeMask) {
    case 0:
        models = &kNoUpgradeModels;
        break;
    case kFightingGloves:
        models = &kFightingGlovesModels;
        break;
    case kShovelClaw:
        models = &kShovelClawModels;
        hand_index_set = HandIndexSet::ShovelClaw;
        break;
    case kFightingGloves | kShovelClaw:
        models = &kFightingGlovesShovelClawModels;
        hand_index_set = HandIndexSet::ShovelClaw;
        break;
    }
    if (!models)
        return;
    for (std::size_t index = 0; index < models->size(); ++index) {
        auto &object = equipment_object(
            context, kFirstEquipmentObjectRow + static_cast<unsigned>(index));
        object.model = equipment_model(context, (*models)[index]);
    }
    state(context).hand_index_set = hand_index_set;
}

// The reached MD_KNUCK_FALL body shares BigTheCat's and Amy's fall composition:
// the six callees run in source order and each leaf keeps its own owner boundary.
void fall_mode(Context &context, Primary task, const TaskWorkHandle &motion,
               const Player &player) {
    reset_angle(context, task, motion, player);
    if (reset_acceleration_air(context, task, motion, player) == 0)
        get_acceleration_air(context, task, motion, player);
    get_speed(context, task, motion, player);
    (void)set_position(context, task, motion, player);
    reset_position(context, task, motion, player);
}

void run(Context &context, const TaskHandle &object) {
    const auto motion = object->motion_work;
    auto player = player_for_motion(context, motion);
    const auto primary_work = object->primary_work;
    auto task = primary(context, primary_work);
    enter(context, task, primary_work, motion, player);
    switch (static_cast<Mode>(task.mode)) {
    case Mode::Initialize:
        player = initialize(context, object, task, primary_work, motion);
        break;
    case Mode::Stand:
        get_rotation(context, task, motion, player);
        get_acceleration(context, task, motion, player);
        get_speed(context, task, motion, player);
        (void)set_position(context, task, motion, player);
        reset_position(context, task, motion, player);
        stand_tail(context, motion);
        break;
    case Mode::Fall:
        fall_mode(context, task, motion, player);
        break;
    case Mode::Plon:
        // The mode dispatch jump table sends MD_KNUCK_PLON straight to the
        // shared common tail, so it has no ground-sequence body of its own.
        break;
    default:
        unrecovered_mode(context, task.mode);
    }
    // The source marks the active action before the death-zone rescue.
    const auto mode = static_cast<Mode>(task.mode);
    state(context).action_active = mode == Mode::Kill || mode == Mode::Initialize ? 0 : 1;
    if (mode != Mode::Glide && mode != Mode::Turn &&
        (game_mode(context) == static_cast<std::int32_t>(GameMode::Action) ||
         game_mode(context) == static_cast<std::int32_t>(GameMode::Adventure) ||
         game_mode(context) == static_cast<std::int32_t>(GameMode::Trial)))
        rescue_from_death_zone(context, task);
    common_tail(context, object, task, motion, player);
}

namespace {
// KnucklesDirectAhead's sensor limits and adjustment steps (source literals).
constexpr std::int32_t kDirectAheadYawStep = 0x1000;
constexpr std::int32_t kDirectAheadOtherStep = 0x800;
constexpr std::int32_t kDirectAheadYawMax = 0x2000;
constexpr std::int32_t kDirectAheadYawMin = -0x2000;
constexpr std::int32_t kDirectAheadPitchMax = 0x400;
constexpr std::int32_t kDirectAheadPitchMin = -0x1800;
constexpr std::int32_t kDirectAheadFirstYawMax = 0x200;
constexpr std::int32_t kDirectAheadFirstYawMin = -0x1b00;
constexpr std::int32_t kDirectAheadSecondYawMax = 0x1b00;
constexpr std::int32_t kDirectAheadSecondYawMin = -0x200;
constexpr std::int32_t kDirectAheadSharedPitchMax = 0x800;
constexpr std::int32_t kDirectAheadSharedPitchMin = -0xd00;
constexpr std::int32_t kDirectAheadSpareMax = 0x800;
constexpr std::int32_t kDirectAheadSpareMin = -0xd00;
constexpr std::int32_t kDirectAheadAngleMask = 0xffff;
constexpr std::int32_t kDirectAheadAngleSignBit = 0x8000;
constexpr std::uint32_t kDirectAheadAngleSignExtension = 0xffff0000U;

// Source sign-extension of a stored low 16-bit angle, then its limit clamp.
std::int32_t direct_ahead_limited_angle(std::int32_t value, std::int32_t minimum,
                                        std::int32_t maximum) {
    if (value > kDirectAheadAngleSignBit)
        value |= static_cast<std::int32_t>(kDirectAheadAngleSignExtension);
    if (value > maximum)
        return maximum;
    if (value < minimum)
        return minimum;
    return value;
}

void direct_ahead_adjust_first(DirectAheadWorkState &state, DirectAheadCalls &calls) {
    auto &angles = calls.object_angles(state.objects[0]);
    state.yaw = direct_ahead_limited_angle(
                    adjust_angle(state.yaw, state.target_yaw, kDirectAheadYawStep),
                    state.yaw_min, state.yaw_max) &
                kDirectAheadAngleMask;
    angles[1] = state.yaw;
    state.pitch = direct_ahead_limited_angle(
                      adjust_angle(state.pitch, state.target_pitch, kDirectAheadYawStep),
                      state.pitch_min, state.pitch_max) &
                  kDirectAheadAngleMask;
    angles[2] = state.pitch;
}

void direct_ahead_adjust_others(DirectAheadWorkState &state, DirectAheadCalls &calls) {
    auto &first = calls.object_angles(state.objects[1]);
    auto &second = calls.object_angles(state.objects[2]);
    state.first_yaw = direct_ahead_limited_angle(
                          adjust_angle(state.first_yaw, state.second_target_yaw, kDirectAheadOtherStep),
                          state.first_yaw_min, state.first_yaw_max) &
                      kDirectAheadAngleMask;
    first[1] = state.first_yaw;
    state.second_yaw = direct_ahead_limited_angle(
                           adjust_angle(state.second_yaw, state.second_target_yaw, kDirectAheadOtherStep),
                           state.second_yaw_min, state.second_yaw_max) &
                       kDirectAheadAngleMask;
    second[1] = state.second_yaw;
    const auto shared = direct_ahead_limited_angle(
                            adjust_angle(state.first_pitch, state.second_target_pitch, kDirectAheadOtherStep),
                            state.shared_pitch_min, state.shared_pitch_max) &
                        kDirectAheadAngleMask;
    state.first_pitch = shared;
    state.second_pitch = shared;
    first[2] = shared;
    second[2] = shared;
}

void direct_ahead_initialize(DirectAheadWorkState &state, DirectAheadCalls &calls) {
    for (std::size_t index = 0; index < state.objects.size(); ++index)
        state.saved_angles[index] = calls.object_angles(state.objects[index]);
    state.yaw_max = kDirectAheadYawMax;
    state.yaw_min = kDirectAheadYawMin;
    state.pitch_max = kDirectAheadPitchMax;
    state.pitch_min = kDirectAheadPitchMin;
    state.first_yaw_max = kDirectAheadFirstYawMax;
    state.first_yaw_min = kDirectAheadFirstYawMin;
    state.spare_max = kDirectAheadSpareMax;
    state.spare_min = kDirectAheadSpareMin;
    state.second_yaw_max = kDirectAheadSecondYawMax;
    state.second_yaw_min = kDirectAheadSecondYawMin;
    state.shared_pitch_max = kDirectAheadSharedPitchMax;
    state.shared_pitch_min = kDirectAheadSharedPitchMin;
}
} // namespace

static_assert(offsetof(DirectAheadWorkState, objects) == 88);
static_assert(offsetof(DirectAheadWorkState, saved_angles) == 100);
static_assert(sizeof(DirectAheadWorkState) == 136);

void collision_task(TaskScheduler &scheduler, const TaskHandle &task) {
    auto work = task ? std::static_pointer_cast<CollisionTaskWork>(task->auxiliary_native_work)
                     : nullptr;
    if (!work || !work->calls)
        throw std::runtime_error("knuckles_direct_ahead_work");
    auto &calls = *work->calls;
    auto view = player_initialization::bind_primary_view(task);
    const auto player = calls.player(view.player_index);
    // The source keeps a nonzero mode only while the player task exists.
    std::int8_t mode = static_cast<std::int8_t>(view.mode);
    if (!player.present) {
        mode = 4;
        view.mode = 4;
    } else if (mode != 0) {
        mode = calls.event_flag(view.player_index) != 0 ? 3 : 1;
        view.mode = static_cast<std::uint8_t>(mode);
    }
    switch (mode) {
    case 0:
        view.mode = 1;
        direct_ahead_initialize(work->state, calls);
        // The destructor restores the model rotations saved above.
        task->destructor = restore_direct_ahead_angles;
        break;
    case 1:
        work->state.target_yaw = -sadx::animation::detail::animation_angle_delta(player.facing_y, player.aim_y);
        work->state.target_pitch = 0;
        work->state.second_target_yaw = 0;
        work->state.second_target_pitch = 0;
        direct_ahead_adjust_first(work->state, calls);
        direct_ahead_adjust_others(work->state, calls);
        break;
    case 2:
    case 3:
        // The preview never sets the camera or event modes.
        calls.unrecovered(static_cast<std::uint8_t>(mode));
        break;
    default:
        // Source CheckThingButThenDeleteObject: defer deletion to the next tick.
        (void)scheduler.free_task(task);
        break;
    }
}

void restore_direct_ahead_angles(TaskScheduler &, const TaskHandle &task) {
    auto work = task ? std::static_pointer_cast<CollisionTaskWork>(task->auxiliary_native_work)
                     : nullptr;
    if (!work || !work->calls)
        return;
    for (std::size_t index = 0; index < work->state.objects.size(); ++index)
        work->calls->object_angles(work->state.objects[index]) =
            work->state.saved_angles[index];
}

void initialize_child_a(TaskScheduler &scheduler, const TaskHandle &task) {
    // The source CAlloc(1, 0x20) block, KNUCKLES_OBJECTS rows 54..56 and
    // KNUCKLES_MOTIONS[0] are the shared CharacterInitializationEffect work.
    auto work = character_initialization_effect::task_work(task);
    if (!work || !work->calls)
        throw std::runtime_error("knuckles_initialization_effect_work");
    auto &calls = *work->calls;
    const auto arena = scheduler.work_arena();
    if (!arena)
        throw std::runtime_error("knuckles_initialization_effect_arena");
    // A null source CAlloc returns without installing the executor callbacks.
    const auto allocation = sprite_registry::allocate_zeroed(
        *arena, 1, sizeof(character_initialization_effect::FaceWork));
    if (!allocation) {
        if (allocation.failure != TaskWorkFailure::Exhausted)
            throw std::runtime_error("knuckles_initialization_effect_allocation");
        return;
    }
    task->motion_work = allocation.work;
    work->allocation = allocation.work;
    work->face = {};
    work->face.sibling_object = calls.object_slot(54);
    work->face.original_object = calls.object_slot(55);
    work->face.morphed_object = calls.object_slot(56);
    work->face.motion = calls.motion_slot(0);
    task->exec = character_initialization_effect::run;
    task->destructor = character_initialization_effect::destroy;
}

void heat_attack_initialize(TaskScheduler &, const TaskHandle &task) {
    // The source first tick only installs the exec and the shared null
    // destructor; the display callback stays null and the timer pointer was
    // stored by the player setup.
    task->exec = heat_attack_task;
    task->destructor = TaskScheduler::source_no_op;
}

// Knuckles_ChildTaskB's source literals, in source order. 0.2 serves both the
// spring dead zone and the upper deformation cutoff; 5.0 caps twice the player
// speed magnitude, 0.98 damps outside the dead zone, and 0x1400 caps the phase
// increment. The point cutoffs are the source binary32 constants.
constexpr float kChildBDeadZone = 0.2f;
constexpr float kChildBUpperCutoff = 0.2f;
constexpr float kChildBLeftCutoff = -2.0f;
constexpr float kChildBDepthCutoff = 2.0f;
constexpr float kChildBSpeedScale = 512.0f;
constexpr float kChildBMaxMagnitude = 5.0f;
constexpr float kChildBDamping = 0.98f;
constexpr float kChildBAngleScale = 0.2f;
constexpr float kChildBAngleUnits = 4096.0f;
constexpr std::int32_t kChildBPhaseBias = 0x800;
constexpr std::int32_t kChildBPhaseLimit = 0x1400;

ChildBRegion child_b_region(float x, float y, float z, fidelity::Context &arithmetic) {
    // The source compares y with 0.2 first; unordered takes the lower path.
    const auto upper = fidelity::ExactFloat(arithmetic, y).compare(kChildBUpperCutoff);
    if (upper == X87Comparison::greater || upper == X87Comparison::equal)
        return ChildBRegion::full_angle;
    const auto left = fidelity::ExactFloat(arithmetic, x).compare(kChildBLeftCutoff);
    if (left == X87Comparison::less)
        return ChildBRegion::half_angle;
    const auto depth = fidelity::ExactFloat(arithmetic, fidelity::absolute_float(z))
                           .compare(kChildBDepthCutoff);
    if (depth == X87Comparison::greater)
        return ChildBRegion::quarter_angle;
    return ChildBRegion::none;
}

ChildBResult advance_child_b(ChildBWorkState &state, const ChildBSpeed &speed, ChildBTrig &trig,
                             fidelity::Context &arithmetic) {
    // The source loads and squares x, y, z in order, adds the x/y pair then z,
    // stores the sum to binary32 and takes njSqrt with its sign-preserving
    // negative branch.
    const fidelity::ExactFloat x(arithmetic, speed.x);
    const fidelity::ExactFloat y(arithmetic, speed.y);
    const fidelity::ExactFloat z(arithmetic, speed.z);
    const auto squared_xy = x * x + y * y;
    const auto squared = squared_xy + z * z;
    const auto magnitude =
        fidelity::ExactFloat::signed_square_root(arithmetic, squared.rounded());
    const auto two_magnitude = magnitude + magnitude;
    // The vertical-speed clamp compares |spd.y| with twice the speed magnitude
    // and, when below, replaces it with the magnitude capped at 5.
    const fidelity::ExactFloat absolute_speed(
        arithmetic, fidelity::absolute_float(state.vertical_speed));
    if (absolute_speed.compare(two_magnitude) == X87Comparison::less) {
        state.vertical_speed = two_magnitude.compare(kChildBMaxMagnitude) == X87Comparison::greater
                                   ? kChildBMaxMagnitude
                                   : two_magnitude.rounded();
    }
    // Dead zone: values at or beyond plus/minus 0.2 decay by 0.98; values inside
    // snap to zero. The source reloads the stored float for each comparison.
    const auto upper = fidelity::ExactFloat(arithmetic, state.vertical_speed)
                           .compare(kChildBDeadZone);
    bool decay = upper == X87Comparison::greater || upper == X87Comparison::equal;
    if (!decay) {
        const auto lower = fidelity::ExactFloat(arithmetic, state.vertical_speed)
                               .compare(-kChildBDeadZone);
        decay = lower == X87Comparison::less || lower == X87Comparison::equal;
        if (!decay)
            state.vertical_speed = 0.0f;
    }
    if (decay)
        state.vertical_speed =
            (fidelity::ExactFloat(arithmetic, state.vertical_speed) * kChildBDamping).rounded();
    // The phase advances by the clamped |spd.y| * 512 plus 0x800 and wraps as a
    // 32-bit integer add; the source clamps only the upper bound.
    const auto scaled =
        fidelity::ExactFloat(arithmetic, state.vertical_speed) * kChildBSpeedScale;
    const auto magnitude_scaled = scaled.is_negative() ? -scaled : scaled;
    auto increment = static_cast<std::int32_t>(magnitude_scaled.truncated_integer()) +
                     kChildBPhaseBias;
    if (increment > kChildBPhaseLimit)
        increment = kChildBPhaseLimit;
    state.phase = static_cast<std::int32_t>(static_cast<std::uint32_t>(state.phase) +
                                            static_cast<std::uint32_t>(increment));
    const auto cosine = trig.cosine(state.phase);
    auto angle = (fidelity::ExactFloat(arithmetic, state.vertical_speed) * kChildBAngleScale) *
                 fidelity::ExactFloat(arithmetic, cosine);
    angle = angle * kChildBAngleUnits;
    ChildBResult result;
    result.angle =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(angle.truncated_integer()));
    result.vertical_speed = state.vertical_speed;
    result.phase = state.phase;
    return result;
}

void child_b_task(TaskScheduler &scheduler, const TaskHandle &task) {
    auto work = task ? std::static_pointer_cast<ChildBTaskWork>(task->auxiliary_native_work)
                     : nullptr;
    if (!work || !work->calls)
        throw std::runtime_error("knuckles_child_b_work");
    auto &calls = *work->calls;
    auto view = player_initialization::bind_primary_view(task);
    const auto player = calls.player(view.player_index);
    // A null playertwp destroys the child before the source selection.
    if (!player.present) {
        (void)scheduler.destroy_task(task);
        return;
    }
    // An action whose root object is neither row 0 nor row 1 leaves the child,
    // its models and its mode untouched for this tick.
    if (player.source == ChildBSource::none)
        return;
    if (view.mode == 0) {
        view.mode = 1;
        task->destructor = child_b_destruct;
    } else if (view.mode == 1) {
        const auto result =
            advance_child_b(work->state, player.speed, calls.trig(), calls.arithmetic());
        view.rotation[2] = result.angle;
        calls.deform(player.source, result.angle);
    } else {
        // The source destroys the task and then re-applies the deformed models;
        // keep the resource service alive across the destruction.
        const auto services = work->calls;
        (void)scheduler.destroy_task(task);
        services->set_models_deformed();
        return;
    }
    calls.set_models_deformed();
}

void child_b_destruct(TaskScheduler &, const TaskHandle &task) {
    auto work = task ? std::static_pointer_cast<ChildBTaskWork>(task->auxiliary_native_work)
                     : nullptr;
    if (!work || !work->calls)
        return;
    work->calls->set_models_original();
}

void heat_attack_task(TaskScheduler &scheduler, const TaskHandle &task) {
    auto work = task ? std::static_pointer_cast<HeatAttackTaskWork>(task->auxiliary_native_work)
                     : nullptr;
    if (!work || !work->calls)
        throw std::runtime_error("knuckles_heat_attack_work");
    auto &calls = *work->calls;
    auto view = player_initialization::bind_primary_view(task);
    const auto index = view.player_index;
    const auto player = calls.player(index);
    // A missing playertwp entry destroys the child at the source boundary.
    if (!player.present) {
        (void)scheduler.destroy_task(task);
        return;
    }
    ++work->phase;
    const auto timer = static_cast<std::int16_t>(calls.idle_timer(index));
    if (timer <= 0)
        return;
    if (timer >= kHeatAttackTimerMax) {
        // Only the exact clamp tick draws the aura.
        if (timer != kHeatAttackTimerMax)
            return;
        const auto angle = static_cast<std::int32_t>(work->phase) << 10;
        const auto alpha = (calls.sin(angle) + 1.0f) * 0.5f;
        calls.aura_display(player.aura_position, alpha);
        return;
    }
    if ((timer & kHeatAttackParticleMask) != 0)
        return;
    calls.particles_display(static_cast<float>(timer) * kHeatAttackParticleStep);
}
} // namespace sadx::knuckles_selection
