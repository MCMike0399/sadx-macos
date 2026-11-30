#include "player/miles_selection_core.hpp"

#include "engine/ninja_matrix.hpp"
#include "engine/sprite_registry.hpp"
#include "player/animation/animation_engine.hpp"
#include "player/player_heading.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstring>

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
// MilesDisplay's fade-driven rows and post-fade literals, in source order.
constexpr std::int32_t kFadeBranchPinnedOffset = 0x2000;
constexpr float kFadeCurrentThreshold = 0.4f;
constexpr float kFadeScale = 1.6666666f;
constexpr std::uint16_t kFadeNextAnimation = 0x26;
constexpr std::uint16_t kFadeAnimationMode = 2;
constexpr std::uint16_t kPinnedGuardFirstAnimation = 0x2b;
constexpr std::uint16_t kPinnedGuardLastAnimation = 0x35;
constexpr std::uint16_t kTailPinnedGuardFlag = 0x1000;
constexpr std::int32_t kPinnedAngleThreshold = 0x1000;
constexpr std::int32_t kPinnedAngleStep = 0x333;
constexpr float kFadeStep = 0.01f;
constexpr float kFadeDisplayScale = 0.8f;
constexpr float kFadeDisplayOffset = 0.2f;
constexpr float kFadeDisplayUnits = 4096.0f;
constexpr float kFadeTailAngleScale = -32768.0f;
// The shape-key counter advances by a per-mode step and selects a morph window.
constexpr std::int32_t kMorphCounterMask = 0x30000;
constexpr std::array<std::int32_t, 4> kMorphCounterSteps = {0x700, 0x500, 0x800, 0x600};
constexpr std::int32_t kMorphFrameMask = 0xff00;
constexpr float kMorphWeight = 0.4f;
constexpr std::int32_t kMorphSecondOffset = 0x5000;
constexpr std::uint16_t kFadeBackwardFirstAnimation = 0x0b;
constexpr std::uint16_t kFadeBackwardMiddleAnimation = 0x0c;
constexpr std::uint16_t kFadeBackwardLastAnimation = 0x0d;
constexpr std::int32_t kAngleLowMask = 0xffff;
enum class Mode : std::uint8_t { // MD_MILES, SADXEnumsNew.h names
    Initialize = 0,  // MD_MILES_INIT
    Stand = 1,       // MD_MILES_STND
    Walk = 2,        // MD_MILES_WALK
    Fall = 10,       // MD_MILES_FALL
    Slide = 17,      // MD_MILES_SLID
    Prop = 61,       // MD_MILES_PROP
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

void post_body_fade(Context &, const Player &);
void apply_display_fade(Context &, const Player &);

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
    // The paused/fade/pinned guards between the body and the fade tail.
    post_body_fade(context, player);
    // Pop the body frame, restore the material and control state.
    pop_frame(context);
    restore_material(context);
    restore_control(context);
    // Palette zero and the paused shadow draw.
    finish_display(context, player);
}

// NOTSA: the paused game skips the whole block; a fade animation (or
// its timer bit) draws the fade model; the pinned-animation window clears the
// two fade-driven angles; otherwise the fade tail runs.
void post_body_fade(Context &context, const Player &player) {
    if (paused(context))
        return;
    const auto requested = requested_animation(context, player);
    const auto timer = task_timer_flags(context);
    if ((requested >= kTailFadeFirstAnimation && requested <= kTailFadeLastAnimation) ||
        (timer & kTailTimerFlag) != 0) {
        display_fade(context, player);
        return;
    }
    if ((requested >= kPinnedGuardFirstAnimation && requested <= kPinnedGuardLastAnimation) ||
        (timer & kTailPinnedGuardFlag) != 0) {
        fade_branch_object(context, 16).rotation[0] = 0;
        fade_branch_object(context, 17).rotation[0] = 0;
        return;
    }
    display_tail(context, player);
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
    // The fade-driven pair is MILES_OBJECTS rows 16/17; its offset comes from
    // the display current fade, and requesting the first fade row advances the
    // animation to the generated motion after the two draws.
    character_pack::ObjectResource *first;
    character_pack::ObjectResource *second;
    std::int32_t offset;
    bool advance_fade = false;
    if (fade_pair) {
        first = &fade_branch_object(context, 16);
        second = &fade_branch_object(context, 17);
        const auto current = extra(context, player).display_current;
        if (exact(context, current).compare(kFadeCurrentThreshold) == X87Comparison::less) {
            offset = kFadeBranchPinnedOffset;
        } else {
            if (requested == kTailFadeFirstAnimation)
                advance_fade = true;
            offset = static_cast<std::int32_t>(
                ((exact(context, 1.0f) - current) * kFadeScale * kTailFrameScale)
                    .truncated_integer());
        }
    } else {
        first = &interpolation_object(context, 14);
        second = &interpolation_object(context, 15);
        offset = tail_offset(context, player);
    }
    auto &first_object = *first;
    auto &second_object = *second;
    const auto saved_first_angle = first_object.rotation[0];
    const auto saved_second_angle = second_object.rotation[0];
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
        first_object.rotation[0] = running_angle;
        second_object.rotation[0] = running_angle + angle_difference;
        if (animation_mode(context, player) == 2)
            draw_generated_action(context, player, animation_frame(context, player));
        else
            draw_action(context, player, requested, animation_frame(context, player));
        interpolation -= kTailStep;
    } while (--remaining != 0);
    if (advance_fade) {
        requested_animation(context, player) = kFadeNextAnimation;
        set_animation_mode(context, player, kFadeAnimationMode);
    }
    set_constant_attributes(context, constant_attribute_mask(context),
                            constant_attributes(context) & ~kTailConstantAttribute);
    first_object.rotation[0] = saved_first_angle;
    second_object.rotation[0] = saved_second_angle;
    first_object.rotation[2] = kTailPinnedAngle;
    second_object.rotation[2] = kTailPinnedAngle;
}

// NOTSA: the fade tail. It advances the shape-key counter, morphs the two
// imported side-tail models from the shape model, recomputes their normals and
// points rows 12/13 at them, then applies the post-fade object angles.
// FUNCTION: SONIC 0x45d9d0 MilesFadeTailDisplay
void display_tail(Context &context, const Player &player) {
    auto &counter = state(context).tail_morph_counter;
    const auto mode = counter & kMorphCounterMask;
    counter += kMorphCounterSteps[static_cast<unsigned>(mode >> 16)];
    // The source stores 0.4 into its morph-weight word immediately before the
    // morph and no other function reads that word, so the value is a constant.
    const auto first = morph_model(context, 9);
    const auto second = morph_model(context, 10);
    const auto shape = morph_model(context, 13);
    morph_tail_vertices(context, first, shape, counter & kMorphFrameMask, kMorphWeight);
    refresh_morphed_model(context, first);
    calculate_vertex_normals(context, first);
    morph_tail_vertices(context, second, shape, (counter + kMorphSecondOffset) & kMorphFrameMask,
                        kMorphWeight);
    refresh_morphed_model(context, second);
    calculate_vertex_normals(context, second);
    fade_object(context, 12).model = first;
    fade_object(context, 13).model = second;
    apply_display_fade(context, player);
}

// NOTSA: the post-fade tail. It ramps the display target by one step per frame
// and blends the side-tail shape rows by the target, then rotates the two fade
// objects from the ramped value.
void apply_display_fade(Context &context, const Player &player) {
    const auto requested = requested_animation(context, player);
    auto &target = extra(context, player).display_target;
    const bool backward = requested == kFadeBackwardFirstAnimation ||
                          requested == kFadeBackwardMiddleAnimation ||
                          requested == kFadeBackwardLastAnimation;
    target = backward ? (exact(context, target) + kFadeStep).rounded()
                      : (exact(context, target) - kFadeStep).rounded();
    const auto zero_compare = exact(context, target).compare(0.0f);
    const auto one_compare = exact(context, target).compare(1.0f);
    auto &first = interpolation_object(context, 14);
    auto &second = interpolation_object(context, 15);
    if (zero_compare == X87Comparison::less || zero_compare == X87Comparison::equal) {
        target = 0.0f;
        const auto angle = first.rotation[0];
        if ((angle & kAngleLowMask) < kPinnedAngleThreshold) {
            first.rotation[0] = 0;
            second.rotation[0] = 0;
        } else {
            first.rotation[0] = angle + kPinnedAngleStep;
            second.rotation[0] = second.rotation[0] + kPinnedAngleStep;
        }
    } else if (one_compare == X87Comparison::less || one_compare == X87Comparison::unordered) {
        morph_points(context, morph_model(context, 9), morph_model(context, 7),
                     morph_model(context, 11), target);
        morph_points(context, morph_model(context, 10), morph_model(context, 8),
                     morph_model(context, 12), target);
        fade_object(context, 12).model = morph_model(context, 11);
        fade_object(context, 13).model = morph_model(context, 12);
    } else {
        target = 1.0f;
        fade_object(context, 12).model = morph_model(context, 7);
        fade_object(context, 13).model = morph_model(context, 8);
    }
    const auto step = static_cast<std::int32_t>(
        (((exact(context, target) * kFadeDisplayScale) + kFadeDisplayOffset) * kFadeDisplayUnits)
            .truncated_integer());
    first.rotation[0] += step;
    const auto back = static_cast<std::int32_t>(
        (exact(context, target) * kFadeTailAngleScale).truncated_integer());
    second.rotation[0] = first.rotation[0] - back;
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
    case Mode::Fall:
        // Source case 10 runs the next-action re-check, then the fall and jump
        // checkers; any hit returns to the common tail. The preview's
        // kNextAction sub-mode 49 transitions in MilesCheckNextAction.
        if (check_next_action(context, task, motion, player) ||
            check_fall(context, task, motion, player) ||
            check_jump(context, task, motion, player))
            return;
        // Below the checkers the source tests forward speed around the shared
        // break predicate and then repeats the fall animation. That path is
        // unreached with the next-action bit set and stays a named seam.
        fall_continuation(context, task, motion, player);
        break;
    case Mode::Prop:
        // Tails_Act1's mode-61 entry is the switch epilogue; Tails_Main also
        // dispatches MD_MILES_PROP to the shared common tail.
        break;
    default:
        unrecovered_mode(context, task.mode);
    }
}

// The reached MD_MILES_FALL body shares BigTheCat's and Amy's fall composition:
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
    case Mode::Fall:
        fall_mode(context, task, motion, player);
        break;
    case Mode::Prop:
        // Tails_Main's jump table sends MD_MILES_PROP straight to the shared
        // common tail, so it has no ground-sequence body of its own.
        break;
    default:
        unrecovered_mode(context, task.mode);
    }
    common_tail(context, object, task, motion, player);
}

namespace {
// MilesAuxiliaryTaskA's sensor limit and adjustment literals in source order.
constexpr std::int32_t kAuxiliaryYawStep = 0x1000;
constexpr std::int32_t kAuxiliaryOtherStep = 0x800;
constexpr std::int32_t kAuxiliaryYawMax = 0x1800;
constexpr std::int32_t kAuxiliaryYawMin = -0x1800;
constexpr std::int32_t kAuxiliaryPitchMax = 0x400;
constexpr std::int32_t kAuxiliaryPitchMin = -0x1800;
constexpr std::int32_t kAuxiliaryFirstYawMax = 0x200;
constexpr std::int32_t kAuxiliaryFirstYawMin = -0x1000;
constexpr std::int32_t kAuxiliarySpareMax = 0x400;
constexpr std::int32_t kAuxiliarySpareMin = -0x800;
constexpr std::int32_t kAuxiliarySecondYawMax = 0x1000;
constexpr std::int32_t kAuxiliarySecondYawMin = -0x200;
constexpr std::int32_t kAuxiliarySharedPitchMax = 0x400;
constexpr std::int32_t kAuxiliarySharedPitchMin = -0x800;
constexpr std::int32_t kAuxiliaryAngleMask = 0xffff;
constexpr std::int32_t kAuxiliarySignBit = 0x8000;
constexpr std::uint32_t kAuxiliarySignExtension = 0xffff0000U;
// MilesAuxiliaryTaskB's tail target steps.
constexpr std::int32_t kTailRootStep = 0x400;
constexpr std::int32_t kTailOtherStep = 0x800;
constexpr std::int32_t kTailRisingPitch = 0x400;
constexpr std::int32_t kTailFallingPitch = -0x1000;
// MilesAuxiliaryTailUpdate's two segment offsets (source float words).
constexpr float kTailDirectionX = 0.9322850108146667f;
constexpr float kTailDirectionY = 0.061792999505996704f;
constexpr float kTailDirectionZ = 0.3564069867134094f;
constexpr float kTailLengthEpsilon = 1e-6f;
// The first-sensor adjust sign-extends only a value strictly above 0x8000.
std::int32_t auxiliary_extend_above(std::int32_t value) {
    if (value > kAuxiliarySignBit)
        value |= static_cast<std::int32_t>(kAuxiliarySignExtension);
    return value;
}
// The other-sensor adjust and the task B clamps sign-extend any value with bit 15 set.
std::int32_t auxiliary_extend_bit15(std::int32_t value) {
    if ((value & kAuxiliarySignBit) != 0)
        value |= static_cast<std::int32_t>(kAuxiliarySignExtension);
    return value;
}
std::int32_t auxiliary_clamp(std::int32_t value, std::int32_t minimum, std::int32_t maximum) {
    if (value > maximum)
        return maximum;
    if (value < minimum)
        return minimum;
    return value;
}
void auxiliary_adjust_first(AuxiliarySensorState &state, const AuxiliarySavedObjects &saved,
                            AuxiliaryCalls &calls) {
    auto &root = calls.rotation(saved.objects[0]);
    state.yaw = auxiliary_extend_above(
                    adjust_angle(state.yaw, state.target_yaw, kAuxiliaryYawStep));
    state.yaw = auxiliary_clamp(state.yaw, state.yaw_min, state.yaw_max) & kAuxiliaryAngleMask;
    root[1] = state.yaw;
    state.pitch = auxiliary_extend_above(
                      adjust_angle(state.pitch, state.target_pitch, kAuxiliaryYawStep));
    state.pitch =
        auxiliary_clamp(state.pitch, state.pitch_min, state.pitch_max) & kAuxiliaryAngleMask;
    root[2] = state.pitch;
}
void auxiliary_adjust_others(AuxiliarySensorState &state, const AuxiliarySavedObjects &saved,
                             AuxiliaryCalls &calls) {
    auto &first = calls.rotation(saved.objects[1]);
    auto &second = calls.rotation(saved.objects[2]);
    state.first_yaw = auxiliary_extend_bit15(adjust_angle(
        state.first_yaw, state.second_target_yaw, kAuxiliaryOtherStep));
    state.first_yaw = auxiliary_clamp(state.first_yaw, state.first_yaw_min,
                                      state.first_yaw_max);
    first[1] = state.first_yaw;
    state.second_yaw = auxiliary_extend_bit15(adjust_angle(
        state.second_yaw, state.second_target_yaw, kAuxiliaryOtherStep));
    state.second_yaw = auxiliary_clamp(state.second_yaw, state.second_yaw_min,
                                       state.second_yaw_max);
    second[1] = state.second_yaw;
    state.first_pitch = auxiliary_extend_bit15(adjust_angle(
        state.first_pitch, state.second_target_pitch, kAuxiliaryOtherStep));
    state.first_pitch = auxiliary_clamp(state.first_pitch, state.shared_pitch_min,
                                        state.shared_pitch_max);
    state.second_pitch = state.first_pitch;
    first[2] = state.first_pitch;
    second[2] = state.first_pitch;
}
void auxiliary_initialize_limits(AuxiliarySensorState &state) {
    state.yaw_max = kAuxiliaryYawMax;
    state.yaw_min = kAuxiliaryYawMin;
    state.pitch_max = kAuxiliaryPitchMax;
    state.pitch_min = kAuxiliaryPitchMin;
    state.first_yaw_max = kAuxiliaryFirstYawMax;
    state.first_yaw_min = kAuxiliaryFirstYawMin;
    state.spare_max = kAuxiliarySpareMax;
    state.spare_min = kAuxiliarySpareMin;
    state.second_yaw_max = kAuxiliarySecondYawMax;
    state.second_yaw_min = kAuxiliarySecondYawMin;
    state.shared_pitch_max = kAuxiliarySharedPitchMax;
    state.shared_pitch_min = kAuxiliarySharedPitchMin;
}
void auxiliary_normalize(AuxiliaryCalls &calls, NinjaVector &value) {
    const auto length = calls.vector_length(value);
    if (length.compare(kTailLengthEpsilon) == X87Comparison::less)
        value = {0.0f, 1.0f, 0.0f};
    calls.normalize(value);
}
NinjaVector auxiliary_vector(const std::array<float, 3> &value) {
    return {value[0], value[1], value[2]};
}
std::array<float, 3> auxiliary_array(const NinjaVector &value) {
    return {value.x, value.y, value.z};
}
// FUNCTION: SONIC 0x45afe0 MilesAuxiliaryTailUpdate
void update_tail_positions(AuxiliaryCalls &calls, const AuxiliarySavedObjects &saved,
                           std::int32_t first_pitch, std::int32_t first_yaw,
                           std::int32_t second_pitch, std::int32_t second_yaw) {
    const NinjaVector origin{0.0f, 0.0f, 0.0f};
    const auto first_saved = auxiliary_vector(saved.first_position);
    const auto second_saved = auxiliary_vector(saved.second_position);
    calls.push_unit_matrix();
    if (first_pitch != 0)
        calls.rotate_z(first_pitch);
    if (first_yaw != 0)
        calls.rotate_y(first_yaw);
    auto first = calls.calculate_vector(first_saved);
    auxiliary_normalize(calls, first);
    calls.position(saved.objects[1]) = auxiliary_array(calls.line_plane_intersection(
        origin, first, first_saved,
        {kTailDirectionX, kTailDirectionY, kTailDirectionZ}));
    calls.set_unit_matrix();
    if (second_pitch != 0)
        calls.rotate_z(second_pitch);
    if (second_yaw != 0)
        calls.rotate_y(second_yaw);
    auto second = calls.calculate_vector(second_saved);
    auxiliary_normalize(calls, second);
    calls.position(saved.objects[2]) = auxiliary_array(calls.line_plane_intersection(
        origin, second, second_saved,
        {kTailDirectionX, kTailDirectionY, -kTailDirectionZ}));
    calls.pop_matrix();
}
void auxiliary_save(AuxiliarySavedObjects &saved, AuxiliaryCalls &calls,
                    const std::array<character_pack::ResourceId, 3> &objects) {
    saved.objects = objects;
    saved.root_rotation = calls.rotation(objects[0]);
    saved.first_position = calls.position(objects[1]);
    saved.second_position = calls.position(objects[2]);
}
std::shared_ptr<AuxiliaryWorkBase> auxiliary_work(const TaskHandle &task) {
    return task ? std::static_pointer_cast<AuxiliaryWorkBase>(task->auxiliary_native_work)
                : nullptr;
}
} // namespace

void restore_auxiliary_objects(TaskScheduler &, const TaskHandle &task) {
    auto base = auxiliary_work(task);
    if (!base || !base->calls)
        return;
    base->calls->rotation(base->saved.objects[0]) = base->saved.root_rotation;
    base->calls->position(base->saved.objects[1]) = base->saved.first_position;
    base->calls->position(base->saved.objects[2]) = base->saved.second_position;
}
void auxiliary_a_task(TaskScheduler &scheduler, const TaskHandle &task) {
    auto work = task ? std::static_pointer_cast<AuxiliarySensorWork>(task->auxiliary_native_work)
                     : nullptr;
    if (!work || !work->calls)
        throw std::runtime_error("miles_auxiliary_a_work");
    auto &calls = *work->calls;
    auto view = player_initialization::bind_primary_view(task);
    const auto player = calls.player(view.player_index);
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
        auxiliary_save(work->saved, calls, work->saved.objects);
        auxiliary_initialize_limits(work->state);
        task->destructor = restore_auxiliary_objects;
        break;
    case 1:
        // The source pushes the body yaw first and the motion aim second, calls
        // the shared SubAngle helper and negates the sign-extended result.
        work->state.target_yaw =
            -sadx::animation::detail::animation_angle_delta(player.facing_y, player.aim_y);
        work->state.target_pitch = 0;
        work->state.second_target_yaw = 0;
        work->state.second_target_pitch = 0;
        auxiliary_adjust_first(work->state, work->saved, calls);
        auxiliary_adjust_others(work->state, work->saved, calls);
        update_tail_positions(calls, work->saved, work->state.first_pitch,
                              work->state.first_yaw, work->state.second_pitch,
                              work->state.second_yaw);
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
void auxiliary_b_task(TaskScheduler &scheduler, const TaskHandle &task) {
    auto work = task ? std::static_pointer_cast<AuxiliaryTailWork>(task->auxiliary_native_work)
                     : nullptr;
    if (!work || !work->calls)
        throw std::runtime_error("miles_auxiliary_b_work");
    auto &calls = *work->calls;
    auto view = player_initialization::bind_primary_view(task);
    const auto player = calls.player(view.player_index);
    if (!player.present) {
        (void)scheduler.free_task(task);
        return;
    }
    switch (view.mode) {
    case 0:
        view.mode = 1;
        auxiliary_save(work->saved, calls, work->saved.objects);
        task->destructor = restore_auxiliary_objects;
        break;
    case 1: {
        std::int32_t target;
        if (player.vertical_speed > 0.0f)
            target = kTailFallingPitch;
        else if (player.vertical_speed == 0.0f)
            target = 0;
        else
            target = kTailRisingPitch;
        work->state.root_pitch = adjust_angle(
            work->state.root_pitch, static_cast<std::uint16_t>(target), kTailRootStep);
        calls.rotation(work->saved.objects[0])[2] = work->state.root_pitch;
        work->state.target_yaw = 0;
        work->state.target_pitch = 0;
        work->state.first_yaw = auxiliary_clamp(
            auxiliary_extend_bit15(adjust_angle(
                work->state.first_yaw, 0, kTailOtherStep)),
            kAuxiliaryFirstYawMin, kAuxiliaryFirstYawMax);
        work->state.second_yaw = auxiliary_clamp(
            auxiliary_extend_bit15(adjust_angle(
                work->state.second_yaw, work->state.target_yaw, kTailOtherStep)),
            kAuxiliarySecondYawMin, kAuxiliarySecondYawMax);
        std::int32_t shared = auxiliary_extend_bit15(adjust_angle(
            work->state.root_pitch, work->state.target_pitch, kTailOtherStep));
        shared >>= 1;
        work->state.root_pitch =
            auxiliary_clamp(shared, kAuxiliarySharedPitchMin, kAuxiliarySharedPitchMax);
        work->state.shared_pitch = work->state.root_pitch;
        update_tail_positions(calls, work->saved, work->state.root_pitch,
                              work->state.first_yaw, work->state.shared_pitch,
                              work->state.second_yaw);
        break;
    }
    case 2:
        calls.unrecovered(2);
        break;
    default:
        (void)scheduler.free_task(task);
        break;
    }
}

namespace {
// Tails_Jiggle_Main's source literals, in source order. The two 0.2 values are
// distinct roles: the dead-zone threshold and the speed-to-angle scale.
constexpr float kJiggleDeadZone = 0.2f;
constexpr float kJiggleSpeedScale = 512.0f;
constexpr float kJiggleMaxMagnitude = 4.0f;
constexpr float kJiggleDamping = 0.99f;
constexpr float kJiggleAngleScaleFactor = 0.2f;
constexpr float kJiggleAngleUnits = 4096.0f;
constexpr std::int32_t kJigglePhaseBias = 0x800;
constexpr std::int32_t kJigglePhaseLimit = 0xc00;
// Tails_Jiggle_Main's inline deformation region limits and rotation offsets, in
// source order. The far region keeps the full Z rotation; the mid and near
// regions use the half rotation, each with its own pivot offset.
constexpr float kTailFarLimitY = -2.9f;
constexpr float kTailMidLimitY = -1.65f;
constexpr float kTailMidLimitZ = 1.15f;
constexpr float kTailNearLimitY = -2.1f;
constexpr float kTailNearLimitX = 1.3f;
constexpr float kTailFarOffsetX = 0.5f;
constexpr float kTailFarOffsetY = 1.5f;
constexpr float kTailMidOffsetX = 1.5f;
constexpr float kTailNearOffsetX = 0.25f;

float tail_word_float(const std::uint32_t *words, std::size_t index) {
    float value;
    std::memcpy(&value, &words[index], sizeof(value));
    return value;
}
void tail_store_float(std::uint32_t *words, std::size_t index, float value) {
    std::memcpy(&words[index], &value, sizeof(value));
}
// One region transform. The source adds the pivot offset to the source point,
// transforms it through the region matrix, then subtracts the offset in the
// destination frame.
bool tail_transform(NinjaMatrixPrimitives &matrices, const NinjaMatrix &matrix,
                    std::uint32_t *destination, std::size_t at, const NinjaVector &input,
                    float offset_x, bool shift_y, float offset_y,
                    fidelity::Context &arithmetic) {
    NinjaVector output{};
    if (!matrices.calculate_vector(matrix, input, output, arithmetic))
        return false;
    tail_store_float(destination, at,
                     (fidelity::ExactFloat(arithmetic, output.x) - offset_x).rounded());
    tail_store_float(destination, at + 1,
                     shift_y ? (fidelity::ExactFloat(arithmetic, output.y) - offset_y).rounded()
                             : output.y);
    tail_store_float(destination, at + 2, output.z);
    return true;
}
// MilesInitializationEffectMain selects the alternate pair when taskwk flag bit
// 5 is set and EV_CheckCansel reports the cutscene task is live.
constexpr std::uint16_t kEffectPairSwitchFlag = 0x20;
// The effect row layout the installer and main share.
constexpr unsigned kEffectMorphedRow = 70;
constexpr unsigned kEffectFirstSiblingRow = 66, kEffectFirstOriginalRow = 67;
constexpr unsigned kEffectSecondSiblingRow = 68, kEffectSecondOriginalRow = 69;

std::shared_ptr<JiggleTaskWork> jiggle_work(const TaskHandle &task) {
    if (!task || !task->auxiliary_native_work)
        return {};
    return std::static_pointer_cast<JiggleTaskWork>(task->auxiliary_native_work);
}

std::shared_ptr<InitializationEffectCalls>
initialization_effect_calls(const character_initialization_effect::TaskWork &work) {
    return std::static_pointer_cast<InitializationEffectCalls>(work.calls);
}
} // namespace

JiggleCoreResult advance_jiggle(JiggleWorkState &state, const JiggleSpeed &speed, JiggleTrig &trig,
                                fidelity::Context &arithmetic) {
    // The source loads and squares each component in x, y, z order, adds the
    // x/y pair and then z, stores the sum to binary32 and takes njSqrt, whose
    // negative-argument branch preserves the sign.
    const fidelity::ExactFloat x(arithmetic, speed.x);
    const fidelity::ExactFloat y(arithmetic, speed.y);
    const fidelity::ExactFloat z(arithmetic, speed.z);
    const auto squared_xy = x * x + y * y;
    const auto squared = squared_xy + z * z;
    const auto magnitude =
        fidelity::ExactFloat::signed_square_root(arithmetic, squared.rounded());
    const auto two_magnitude = magnitude + magnitude;
    // The vertical-speed clamp compares |spd.y| with twice the speed magnitude
    // and, when below, replaces it with the magnitude capped at 4.
    const fidelity::ExactFloat absolute_speed(
        arithmetic, fidelity::absolute_float(state.vertical_speed));
    if (absolute_speed.compare(two_magnitude) == X87Comparison::less) {
        state.vertical_speed = two_magnitude.compare(kJiggleMaxMagnitude) == X87Comparison::greater
                                   ? kJiggleMaxMagnitude
                                   : two_magnitude.rounded();
    }
    // Dead zone: values at or beyond plus/minus 0.2 decay by 0.99, values inside
    // snap to zero. The source reloads the stored float for each comparison.
    const auto upper = fidelity::ExactFloat(arithmetic, state.vertical_speed)
                           .compare(kJiggleDeadZone);
    bool decay = upper == X87Comparison::greater || upper == X87Comparison::equal;
    if (!decay) {
        const auto lower = fidelity::ExactFloat(arithmetic, state.vertical_speed)
                               .compare(-kJiggleDeadZone);
        decay = lower == X87Comparison::less || lower == X87Comparison::equal;
        if (!decay)
            state.vertical_speed = 0.0f;
    }
    if (decay)
        state.vertical_speed =
            (fidelity::ExactFloat(arithmetic, state.vertical_speed) * kJiggleDamping).rounded();
    // The phase advances by the clamped |spd.y| * 512 plus 0x800; the source
    // masks nothing and wraps as a 32-bit integer add.
    const auto scaled =
        fidelity::ExactFloat(arithmetic, state.vertical_speed) * kJiggleSpeedScale;
    const auto magnitude_scaled = scaled.is_negative() ? -scaled : scaled;
    auto increment = static_cast<std::int32_t>(magnitude_scaled.truncated_integer()) +
                     kJigglePhaseBias;
    if (increment > kJigglePhaseLimit)
        increment = kJigglePhaseLimit;
    state.phase = static_cast<std::int32_t>(static_cast<std::uint32_t>(state.phase) +
                                            static_cast<std::uint32_t>(increment));
    const auto cosine = trig.cosine(state.phase);
    auto angle = (fidelity::ExactFloat(arithmetic, state.vertical_speed) * kJiggleAngleScaleFactor) *
                 fidelity::ExactFloat(arithmetic, cosine);
    angle = angle * kJiggleAngleUnits;
    JiggleCoreResult result;
    result.cosine_angle = state.phase;
    result.angle =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(angle.truncated_integer()));
    result.vertical_speed = state.vertical_speed;
    result.phase = state.phase;
    return result;
}

// NOTSA: the inline tail deformation Tails_Jiggle_Main runs after the angle
// store; the shared FUNCTION annotation lives on jiggle_main's declaration.
JiggleTailResult deform_tail_vertices(const JiggleTailGeometry &geometry, std::int32_t angle,
                                      NinjaMatrixPrimitives &matrices,
                                      fidelity::Context &arithmetic) {
    const std::size_t count = geometry.source_count;
    // The source trusts the imported layouts; the native boundary refuses a
    // missing array or a destination that cannot hold every source vertex.
    if (!geometry.source_points || !geometry.destination_points ||
        geometry.destination_count < count)
        return {JiggleTailFailure::geometry};
    // Two independent source matrices: the unit matrix rotated about Z by the
    // full tail angle and by half of it. They are rebuilt every tick, so they
    // carry no cross-frame state.
    NinjaMatrix full = matrices.unit_matrix();
    NinjaMatrix half = matrices.unit_matrix();
    matrices.rotate_z(full, angle, arithmetic);
    matrices.rotate_z(half, angle >> 1, arithmetic);
    for (std::size_t index = 0; index < count; ++index) {
        const std::size_t at = index * 3;
        const float x = tail_word_float(geometry.source_points, at);
        const float y = tail_word_float(geometry.source_points, at + 1);
        const float z = tail_word_float(geometry.source_points, at + 2);
        // The three regions are tested in source order. NaNs compare false in
        // every test, matching the source's unordered branches, which skip.
        if (y < kTailFarLimitY) {
            const NinjaVector input{
                (fidelity::ExactFloat(arithmetic, x) + kTailFarOffsetX).rounded(),
                (fidelity::ExactFloat(arithmetic, y) + kTailFarOffsetY).rounded(), z};
            if (!tail_transform(matrices, full, geometry.destination_points, at, input,
                                kTailFarOffsetX, true, kTailFarOffsetY, arithmetic))
                return {JiggleTailFailure::transform};
        } else if (y > kTailMidLimitY && std::fabs(z) > kTailMidLimitZ) {
            const NinjaVector input{
                (fidelity::ExactFloat(arithmetic, x) + kTailMidOffsetX).rounded(), y, z};
            if (!tail_transform(matrices, half, geometry.destination_points, at, input,
                                kTailMidOffsetX, false, 0.0f, arithmetic))
                return {JiggleTailFailure::transform};
        } else if (y < kTailNearLimitY && x > kTailNearLimitX) {
            const NinjaVector input{
                (fidelity::ExactFloat(arithmetic, x) + kTailNearOffsetX).rounded(), y, z};
            if (!tail_transform(matrices, half, geometry.destination_points, at, input,
                                kTailNearOffsetX, false, 0.0f, arithmetic))
                return {JiggleTailFailure::transform};
        }
    }
    return {};
}

void jiggle_main(TaskScheduler &scheduler, const TaskHandle &task) {
    const auto work = jiggle_work(task);
    if (!work || !work->calls)
        throw std::runtime_error("miles_jiggle_work");
    auto &calls = *work->calls;
    const auto view = player_initialization::bind_primary_view(task);
    const auto player = calls.player(view.player_index);
    // A null playertwp defers deletion through FreeTask; a requested action that
    // names neither source object returns before any mode work or epilogue.
    if (!player.present) {
        (void)scheduler.free_task(task);
        return;
    }
    if (player.source == JiggleSource::none)
        return;
    if (view.mode == 0) {
        player_initialization::bind_primary_view(task).mode = 1;
        task->destructor = jiggle_delete;
    } else if (view.mode == 1) {
        const auto result =
            advance_jiggle(work->state, player.speed, calls.trig(), calls.arithmetic());
        player_initialization::bind_primary_view(task).rotation[2] = result.angle;
        calls.deform(player.source, result.angle);
    } else {
        // The source DestroyTask runs the model restore before the epilogue
        // re-applies the deformed models; keep the service alive across it.
        const auto services = work->calls;
        (void)scheduler.destroy_task(task);
        services->set_tail_models_deformed();
        return;
    }
    calls.set_tail_models_deformed();
}

void jiggle_delete(TaskScheduler &, const TaskHandle &task) {
    const auto work = jiggle_work(task);
    if (!work || !work->calls)
        return;
    work->calls->set_tail_models_original();
}

void initialization_effect_start(TaskScheduler &scheduler, const TaskHandle &task) {
    const auto work = character_initialization_effect::task_work(task);
    if (!work || !work->calls)
        throw std::runtime_error("miles_initialization_effect_work");
    const auto calls = initialization_effect_calls(*work);
    if (!calls)
        throw std::runtime_error("miles_initialization_effect_calls");
    const auto arena = scheduler.work_arena();
    if (!arena)
        throw std::runtime_error("miles_initialization_effect_arena");
    // The source CAlloc(1, 0x20) block becomes the task motion work; a null
    // result returns without installing the executor callbacks.
    const auto allocation = sprite_registry::allocate_zeroed(
        *arena, 1, sizeof(character_initialization_effect::FaceWork));
    if (!allocation) {
        if (allocation.failure != TaskWorkFailure::Exhausted)
            throw std::runtime_error("miles_initialization_effect_allocation");
        return;
    }
    task->motion_work = allocation.work;
    work->allocation = allocation.work;
    work->face = {};
    work->face.morphed_object = calls->object_slot(kEffectMorphedRow);
    work->face.motion = calls->motion_slot(0);
    task->exec = initialization_effect_main;
    task->destructor = character_initialization_effect::destroy;
}

void initialization_effect_main(TaskScheduler &scheduler, const TaskHandle &task) {
    const auto work = character_initialization_effect::task_work(task);
    if (!work || !work->calls)
        throw std::runtime_error("miles_initialization_effect_work");
    const auto calls = initialization_effect_calls(*work);
    if (!calls)
        throw std::runtime_error("miles_initialization_effect_calls");
    const auto view = player_initialization::bind_primary_view(task);
    if (!calls->player_present(view.player_index)) {
        (void)scheduler.free_task(task);
        return;
    }
    // The source links the pair named by the task flag and EV_CheckCansel, then
    // publishes that pair as the work's sibling/original objects. The shared
    // executor restores the sibling link through those fields.
    if ((view.status & kEffectPairSwitchFlag) != 0 && calls->event_cancel()) {
        calls->set_object_sibling(calls->object_slot(kEffectFirstSiblingRow),
                                  calls->object_slot(kEffectFirstOriginalRow));
        work->face.sibling_object = calls->object_slot(kEffectSecondSiblingRow);
        work->face.original_object = calls->object_slot(kEffectSecondOriginalRow);
    } else {
        calls->set_object_sibling(calls->object_slot(kEffectSecondSiblingRow),
                                  calls->object_slot(kEffectSecondOriginalRow));
        work->face.sibling_object = calls->object_slot(kEffectFirstSiblingRow);
        work->face.original_object = calls->object_slot(kEffectFirstOriginalRow);
    }
    character_initialization_effect::run(scheduler, task);
}
} // namespace sadx::miles_selection
