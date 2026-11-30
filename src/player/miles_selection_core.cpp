#include "player/miles_selection_core.hpp"

#include <array>
#include <cstddef>

namespace sadx::miles_selection {
namespace {
constexpr std::uint8_t kMiles = 2;
constexpr std::uint16_t kFollowFloorReference = 32;
constexpr std::uint16_t kOnCollision = 2;
constexpr std::uint16_t kEquipmentSkip = 256;
constexpr std::uint32_t kCollisionEnable = 16;
constexpr std::uint16_t kEquipmentSiblingBit = 8;
constexpr std::uint16_t kEquipmentModelBit = 16;
constexpr std::uint16_t kHurt = 4;
constexpr std::uint16_t kHurtReactionStatus = 0x800;
constexpr std::uint16_t kStatusHighBit = 0x8000;
constexpr std::uint16_t kStatusHighClear = 0x7fff;
constexpr std::uint16_t kDamageHighByteKeep = 0xc6ff;
constexpr std::uint16_t kItemHighBit = 0x8000;
constexpr std::uint16_t kItemLowBitsClear = 0xfffc;
constexpr std::int16_t kChaoGardenFirstStage = 39;
constexpr std::int16_t kChaoGardenLastStage = 42;
constexpr std::uint32_t kStageActionArgument = 0x00874201;
constexpr std::uint16_t kStagePickupAnimation = 0x84;
constexpr std::uint16_t kWalkAnimation = 9;
constexpr std::uint16_t kSlideAnimation = 0x17;
constexpr std::int32_t kCharacterSelectGameMode = 12;
constexpr float kViewRadius = 10.0f;
constexpr float kSlideContactDepth = 0.77f;
// MilesDisplay's palette, body and tail literals.
constexpr std::int32_t kDisplayPalette = 2;
constexpr std::uint16_t kDisplayHidden = 0x200;
constexpr std::uint32_t kEnableConstantMaterial = 16;
constexpr std::uint16_t kScaleAnimation = 14;
constexpr std::uint16_t kScaleStatus = 3;
constexpr std::int32_t kScaleRotation = 0x2000;
constexpr float kModelCenterHeight = 0.5f;
constexpr float kScaleX = 0.7f, kScaleY = 1.1f, kScaleZ = 0.8f;
constexpr std::uint32_t kHalfTurn = 0x8000;
constexpr std::uint16_t kTimerAnimationGate = 0x100;
constexpr std::uint16_t kTailTimerFlag = 0x0400;
// MilesDisplay's tails interpolation literals, in source order.
constexpr std::uint16_t kTailFadeFirstAnimation = 0x25;
constexpr std::uint16_t kTailFadeLastAnimation = 0x29;
constexpr float kTailFrameScale = 8192.0f;
constexpr float kTailStep = 0.33333334f;
constexpr std::int32_t kTailIdleOffset = 0x280;
constexpr std::int32_t kTailPinnedAngle = 0xf800;
constexpr std::uint32_t kTailConstantAttribute = 0x00100000;
constexpr int kTailDraws = 2;
enum class Mode : std::uint8_t { // MD_MILES, SADXEnumsNew.h names
    Initialize = 0,  // MD_MILES_INIT
    Stand = 1,       // MD_MILES_STND
    Walk = 2,        // MD_MILES_WALK
    Slide = 17,      // MD_MILES_SLID
    CnadeStart = 63, // MD_MILES_CNADE_START
    Kill = 60,       // MD_MILES_KILL
    CnadeLoop = 64   // MD_MILES_CNADE_LOOP
};
struct WeldPatch {
    std::size_t row;
    unsigned source_row, destination_row;
};
// The tail rewrites four weld rows when the join mode word is set.
constexpr std::array<WeldPatch, 4> kWeldPatches = {{
    {8, 65, 61}, {9, 64, 60}, {20, 65, 61}, {21, 64, 60},
}};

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
    if (static_cast<Mode>(task.mode) != Mode::Kill)
        update_action_state(context, task, motion, player);
}

// NOTSA: the pre-dispatch collision change is shared by all source modes; only
// record 2's attributes word is written.
void prepare_collision(Context &context, Primary task, const TaskWorkHandle &primary_work,
                       const Player &player) {
    if (!has_collision(context, primary_work))
        return;
    (void)player;
    auto &attributes = collision_attributes(context, primary_work, 2);
    attributes = static_cast<Mode>(task.mode) == Mode::CnadeLoop ? attributes & ~kCollisionEnable
                                                                 : attributes | kCollisionEnable;
}

// NOTSA: mode 0's sibling-only swap, before the child tasks.
void swap_start_siblings(Context &context, const Player &player) {
    const auto equipped = equipment(context, player);
    auto &object31 = tail_object(context, 31);
    auto &object28 = tail_object(context, 28);
    auto &object51 = tail_object(context, 51);
    auto &object48 = tail_object(context, 48);
    character_pack::ResourceId side = 0;
    if ((equipped & kEquipmentSiblingBit) == 0) {
        object31.sibling = sibling_object(context, 34);
        object28.sibling = sibling_object(context, 32);
        object51.sibling = sibling_object(context, 54);
        side = sibling_object(context, 52);
    } else {
        object31.sibling = sibling_object(context, 64);
        object28.sibling = sibling_object(context, 65);
        object51.sibling = sibling_object(context, 64);
        side = sibling_object(context, 65);
    }
    object48.sibling = side;
    auto &globals = state(context);
    globals.object_31_sibling = object31.sibling;
    globals.object_28_sibling = object28.sibling;
    globals.object_51_sibling = object51.sibling;
    globals.object_48_sibling = object48.sibling;
}

// NOTSA: the common tail's equipment swap, model words, conditional weld
// rewrite and final vertex join in source order.
void update_equipment(Context &context, Primary task, const TaskWorkHandle &motion,
                      const Player &player) {
    const auto equipped = equipment(context, player);
    auto &object31 = tail_object(context, 31);
    auto &object28 = tail_object(context, 28);
    auto &object51 = tail_object(context, 51);
    auto &object48 = tail_object(context, 48);
    character_pack::ResourceId side = 0;
    if ((equipped & kEquipmentSiblingBit) == 0) {
        object31.sibling = sibling_object(context, 34);
        object28.sibling = sibling_object(context, 32);
        object51.sibling = sibling_object(context, 54);
        side = sibling_object(context, 52);
    } else {
        object31.sibling = sibling_object(context, 64);
        object28.sibling = sibling_object(context, 65);
        object51.sibling = sibling_object(context, 64);
        side = sibling_object(context, 65);
    }
    object48.sibling = side;
    auto &object62 = tail_object(context, 62);
    auto &object63 = tail_object(context, 63);
    if ((equipped & kEquipmentModelBit) == 0) {
        object62.model = tail_model(context, 0);
        object63.model = tail_model(context, 1);
    } else {
        object62.model = tail_model(context, 14);
        object63.model = tail_model(context, 14);
    }
    auto &join_mode = player_initialization::bind_join_vertex_mode(player);
    if (join_mode != 0 && object31.sibling != state(context).object_31_sibling) {
        auto &weld = weld_table(context);
        for (const auto &patch : kWeldPatches) {
            weld.rows[patch.row].source_object =
                &scene_object(context, sibling_object(context, patch.source_row));
            weld.rows[patch.row].destination_object =
                &scene_object(context, sibling_object(context, patch.destination_row));
        }
        join_mode = 2;
        join_vertices(context, task, motion, player);
        join_mode = 0;
        join_vertices(context, task, motion, player);
    }
    auto &globals = state(context);
    globals.object_31_sibling = object31.sibling;
    globals.object_51_sibling = object51.sibling;
    globals.object_28_sibling = object28.sibling;
    globals.object_48_sibling = object48.sibling;
    join_vertices(context, task, motion, player);
}

// NOTSA: mode 0 is one named source step, not a replacement actor factory.
Player initialize(Context &context, const TaskHandle &object, Primary task,
                  const TaskWorkHandle &primary_work, const TaskWorkHandle &motion) {
    const auto index = task.player_index; // captured before the character store
    task.character = kMiles;
    initialize_player(context, index, object);
    auto player = player_for_motion(context, motion);
    bind_animation_table(context, player);
    requested_animation(context, player) = 0;
    initialize_collision(context, object, 5, 0);
    collision_first_extent(context, primary_work) = player_radius(context, player);
    task.mode = static_cast<std::uint8_t>(Mode::Stand);
    initialize_auxiliary_a(context, index);
    initialize_auxiliary_b(context, index);
    load_character_textures(context, kMiles);
    idle_timer(context, player) = 0;
    bind_weld_table(context, player);
    if ((task.status & kEquipmentSkip) == 0)
        swap_start_siblings(context, player);
    (void)create_child_task(context, 0, 3, index);
    (void)create_child_task(context, 1, 3, index);
    if (index == 0)
        set_default_normal_camera_mode(4, 20);
    object->destructor = destructor_callback(context);
    if (game_mode(context) != kCharacterSelectGameMode)
        object->display = display_callback(context);
    return player;
}

// NOTSA: the source guards each full angle word before narrowing the store.
void rotate_task(Context &context, Primary task, Axis axis) {
    const auto value = task.rotation.at(static_cast<unsigned>(axis));
    if (value != 0)
        rotate(context, axis, static_cast<std::uint16_t>(value));
}

// NOTSA: the body's unit-frame carry places the player center at half height,
// stores the collision center, then restores the body frame.
void place_body(Context &context, Primary task, const TaskWorkHandle &primary_work,
                const Player &player) {
    push_unit_frame(context);
    const auto center =
        (exact(context, player_height(context, player)) * kModelCenterHeight).rounded();
    const NinjaVector local{0, center, 0};
    rotate_task(context, task, Axis::Z);
    rotate_task(context, task, Axis::X);
    const auto yaw = 0U - static_cast<std::uint32_t>(task.rotation[1]);
    if (yaw != 0)
        rotate(context, Axis::Y, static_cast<std::uint16_t>(yaw));
    auto offset = calculate_vector(context, local);
    pop_frame(context);
    offset.x = (exact(context, offset.x) + task.position.x).rounded();
    offset.y = (exact(context, offset.y) + task.position.y).rounded();
    offset.z = (exact(context, offset.z) + task.position.z).rounded();
    translate(context, offset);
    store_collision_center(context, primary_work, offset);
    rotate_task(context, task, Axis::Z);
    rotate_task(context, task, Axis::X);
    const auto facing =
        static_cast<std::uint32_t>(kHalfTurn) - static_cast<std::uint32_t>(task.rotation[1]);
    if (facing != 0)
        rotate(context, Axis::Y, static_cast<std::uint16_t>(facing));
}

// NOTSA: named common tail step; runs after every mode in source order.
void common_tail(Context &context, const TaskHandle &object, Primary task,
                 const TaskWorkHandle &motion, const Player &player) {
    set_motion(context, player);
    if ((task.status & kEquipmentSkip) == 0)
        update_equipment(context, task, motion, player);
    update_collision_center(context);
    display(context, object);
    if (has_held_task(context, player))
        update_held_task(context, motion);
    character_shadow(context, task, player);
    if (!collision_range_skipped(context, task)) {
        update_collision_range(context, task);
        enter_collision_list(context, task);
        set_collision_range(context, motion, player);
    }
    underwater(context, task, motion, player);
}
} // namespace

void display(Context &context, const TaskHandle &object) {
    const auto motion = object->motion_work;
    auto player = player_for_motion(context, motion);
    const auto primary_work = object->primary_work;
    auto task = primary(context, primary_work);
    if (!check_view(context, task, kViewRadius))
        return;
    select_palette(context, kDisplayPalette);
    if ((task_timer_flags(context) & kTailTimerFlag) != 0)
        reset_display_scale(context, player);
    const auto animation = animation_mode(context, player) == 2
                               ? current_animation(context, player)
                               : requested_animation(context, player);
    if ((task.status & kDisplayHidden) != 0) {
        finish_display(context, player);
        return;
    }
    select_body_textures(context);
    save_control(context);
    set_control(context, kEnableConstantMaterial);
    set_white_material(context);
    push_current_frame(context);
    place_body(context, task, primary_work, player);
    // The first animation-14 block applies this body transform before the
    // event/generated/table branch; the preview's Stand request never takes it.
    if (animation == kScaleAnimation && (task.status & kScaleStatus) != 0) {
        translate(context, {0.0f, -1.0f, 0.0f});
        rotate(context, Axis::Z, kScaleRotation);
        scale(context, {kScaleX, kScaleY, kScaleZ});
    }
    if (has_event_action(context, primary_work)) {
        draw_event_model(context);
    } else if (animation_mode(context, player) == 2) {
        draw_generated_action(context, player, animation_frame(context, player));
    } else {
        if ((task.status & kTimerAnimationGate) != 0)
            missing_display_timer_animation(context, task);
        draw_action(context, player, animation, animation_frame(context, player));
    }
    if (!display_tail_skipped(context))
        display_tails(context, player);
    missing_display_tail(context);
}

// NOTSA: the idle tail pair's per-frame offset. The source compares the
// display target against binary32 zero and otherwise truncates the scaled
// target through _ftol.
std::int32_t tail_offset(Context &context, const Player &player) {
    const auto target = extra(context, player).display_target;
    if (exact(context, target).compare(0.0f) == X87Comparison::equal)
        return kTailIdleOffset;
    return static_cast<std::int32_t>(
        (exact(context, target) * kTailFrameScale).truncated_integer());
}

void display_tails(Context &context, const Player &player) {
    const auto requested = requested_animation(context, player);
    const bool fade_pair =
        (requested >= kTailFadeFirstAnimation && requested <= kTailFadeLastAnimation) ||
        (task_timer_flags(context) & kTailTimerFlag) != 0;
    // The fade-driven pair is MILES_OBJECTS rows 16/17; their payload is not
    // imported, so that branch stays the named tails seam.
    if (fade_pair)
        missing_display_tails(context);
    auto &first = interpolation_object(context, 14);
    auto &second = interpolation_object(context, 15);
    const auto offset = tail_offset(context, player);
    const auto saved_first_angle = first.rotation[0];
    const auto saved_second_angle = second.rotation[0];
    const auto angle_difference = saved_second_angle - saved_first_angle;
    const auto saved_mask = constant_attribute_mask(context);
    const auto saved_attributes = constant_attributes(context);
    set_constant_attributes(context, saved_mask, saved_attributes | kTailConstantAttribute);
    auto running_angle = saved_first_angle;
    float interpolation = -kTailStep;
    int remaining = kTailDraws;
    do {
        if (exact(context, interpolation).compare(1.0f) == X87Comparison::greater)
            interpolation = 1.0f;
        else if (exact(context, interpolation).compare(0.0f) == X87Comparison::less)
            interpolation = 0.0f;
        if (!paused(context))
            running_angle -= offset;
        first.rotation[0] = running_angle;
        second.rotation[0] = running_angle + angle_difference;
        if (animation_mode(context, player) == 2)
            draw_generated_action(context, player, animation_frame(context, player));
        else
            draw_action(context, player, requested, animation_frame(context, player));
        interpolation -= kTailStep;
    } while (--remaining != 0);
    set_constant_attributes(context, constant_attribute_mask(context),
                            constant_attributes(context) & ~kTailConstantAttribute);
    first.rotation[0] = saved_first_angle;
    second.rotation[0] = saved_second_angle;
    first.rotation[2] = kTailPinnedAngle;
    second.rotation[2] = kTailPinnedAngle;
}

// The reached prefix of Tails_Act1: the Chao branch, the damage gate and
// MD_MILES_STND's transition chain. The chain's first nonzero result stops the
// frame; every later mode body stays unrecovered and fails loudly.
void update_action_state(Context &context, Primary task, const TaskWorkHandle &motion,
                         const Player &player) {
    const auto current_stage = stage(context);
    if (current_stage >= kChaoGardenFirstStage && current_stage <= kChaoGardenLastStage)
        chao_setup(context, motion, player, task.player_index);
    const bool damage_item = player && (item_word(context, player) & kItemHighBit) != 0;
    if (!damage_item) {
        auto &wait = wait_timer(context);
        if (wait == 0) {
            if (!check_damage(context, task, motion, player)) {
                task.status = static_cast<std::uint16_t>(task.status & kStatusHighClear);
            } else {
                task.status = static_cast<std::uint16_t>(task.status | kStatusHighBit);
                if ((task.status & kHurtReactionStatus) != 0)
                    hurt_reaction(context, task, player);
                task.status = static_cast<std::uint16_t>(task.status & kDamageHighByteKeep);
                auto &item = item_word(context, player);
                if ((item & 3) == 0)
                    scatter_rings(context, task.player_index);
                else
                    item = static_cast<std::uint16_t>(item & kItemLowBitsClear);
            }
        } else {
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
        // Source order: the five transition checkers, then the Chao-stage
        // pickup/action pair, then GetAnalog and the contact/speed slide gate.
        if (check_next_action(context, task, motion, player) ||
            check_fall(context, task, motion, player) ||
            check_jump(context, task, motion, player) ||
            check_grab(context, task, motion, player) ||
            check_attack(context, task, motion, player))
            return;
        if (stage_pickup(context, task, motion, player)) {
            task.mode = static_cast<std::uint8_t>(Mode::CnadeStart);
            requested_animation(context, player) = kStagePickupAnimation;
        } else if (stage_action(context, task, motion, player, kStageActionArgument)) {
            return;
        }
        // GetAnalog is consumed before the contact/speed slide gate. The input
        // owner stays a seam; the slide gate itself is source arithmetic.
        if (analog_input(context, task)) {
            task.mode = static_cast<std::uint8_t>(Mode::Walk);
            requested_animation(context, player) = kWalkAnimation;
            return;
        }
        if (exact(context, contact_depth(context, player)).compare(kSlideContactDepth) ==
                X87Comparison::less &&
            speed_magnitude(context, motion).compare(slide_speed(context, player)) ==
                X87Comparison::greater) {
            task.mode = static_cast<std::uint8_t>(Mode::Slide);
            requested_animation(context, player) = kSlideAnimation;
        }
        break;
    default:
        unrecovered_mode(context, task.mode);
    }
}

void run(Context &context, const TaskHandle &object) {
    const auto motion = object->motion_work;
    auto player = player_for_motion(context, motion);
    const auto primary_work = object->primary_work;
    auto task = primary(context, primary_work);
    enter(context, task, primary_work, motion, player);
    prepare_collision(context, task, primary_work, player);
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
    default:
        unrecovered_mode(context, task.mode);
    }
    common_tail(context, object, task, motion, player);
}
} // namespace sadx::miles_selection
