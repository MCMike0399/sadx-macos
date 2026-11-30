#include "player/amy_selection_core.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/animation/animation_engine.hpp"
#include "player/player_heading.hpp"
#include "player/sonic_player.hpp"
#include <cstring>
#include <memory>

namespace sadx::amy_selection {
namespace {
constexpr std::uint8_t kAmy = 5;
constexpr std::uint16_t kFollowFloorReference = 32;
constexpr std::uint16_t kOnCollision = 2;
constexpr std::uint16_t kNoCollisionAnimation = 0x2a;
constexpr std::uint32_t kCollisionEnable = 16;
enum class Mode : std::uint8_t { // MD_AMY, New.h names not established
    Initialize = 0,              // MD_AMY_INIT
    Stand = 1,                   // MD_AMY_STND
    Walk = 2,                    // MD_AMY_WALK
    Fall = 8,                    // MD_AMY_FALL
    Plon = 13,                   // MD_AMY_PLON
    Slash = 47,                  // '/' source mode
    Cart = 50,                   // '2' source mode
    Edit = 53                    // '5' source mode forced by CheckEditMode
};

// The damage gate's status and item words. The 0x800 hurt-reaction test is the
// Amy source literal; Big's equivalent gate tests 0x400.
constexpr std::uint16_t kItemHighBit = 0x8000;
constexpr std::uint16_t kStatusHighBit = 0x8000;
constexpr std::uint16_t kHurtReactionStatus = 0x800;
// Source mode 13 tests the held-object bit before the next-action gate; it is
// the same taskwk word as the hurt-reaction test, named for its dispatch role.
constexpr std::uint16_t kHeldObjectStatus = 0x800;
constexpr std::uint16_t kStatusHighClear = 0x7fff;
constexpr std::uint16_t kHurtClear = 0xfffb;
constexpr std::uint16_t kDamageHighByteKeep = 0xc6ff;
constexpr std::uint16_t kItemLowBitsClear = 0xfffc;
constexpr std::uint8_t kCandyStartMode = 0x31; // MD_AMY_CNADE_START
constexpr std::uint16_t kCandyStartAnimation = 0x51;
constexpr std::uint16_t kWalkAnimation = 9;
// AmyDisplay's fade, z-compare and body literals.
constexpr std::uint16_t kFadeOneAction = 0xd;
constexpr std::uint16_t kFadeKeepAction = 0x54;
constexpr float kFadeStep = 0.1f;
constexpr std::uint32_t kDisplayZCompare = 3;
constexpr std::uint32_t kDisplayFlagZero = 8;
constexpr std::uint32_t kDisplayFlagOne = 4;
constexpr std::uint32_t kOneFloatBits = 0x3f800000U;
constexpr std::uint16_t kDisplayGate = 2;
constexpr std::uint32_t kEnableConstantMaterial = 16;
constexpr std::uint16_t kScaleAnimation = 14;
constexpr std::uint16_t kScaleStatus = 3;
constexpr std::int32_t kHalfTurn = 0x8000;
constexpr std::int32_t kScaleRotation = 0x2000;
constexpr float kModelCenterHeight = 0.5f;
constexpr float kScaleX = 0.7f, kScaleY = 1.1f, kScaleZ = 0.8f;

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
        return;
    }
    task.status = flags | kOnCollision;
    task.rotation[0] = floor_angle(context, primary_work, 0);
    task.rotation[2] = floor_angle(context, primary_work, 2);
    (void)player;
}

// NOTSA: the pre-dispatch collision change is shared by all source modes; only
// record 2's attributes word is written.
void prepare_collision(Context &context, Primary task, const TaskWorkHandle &primary_work,
                       const Player &player) {
    if (!has_collision(context, primary_work))
        return;
    (void)player;
    auto &attributes = collision_attributes(context, primary_work, 2);
    attributes = static_cast<Mode>(task.mode) == Mode::Cart ? attributes & ~kCollisionEnable
                                                            : attributes | kCollisionEnable;
}

// NOTSA: mode 0 is one named source step, not a replacement actor factory.
Player initialize(Context &context, const TaskHandle &object, Primary task,
                  const TaskWorkHandle &primary_work, const TaskWorkHandle &motion) {
    const auto index = task.player_index; // captured before the character store
    task.character = kAmy;
    initialize_player(context, index, object);
    auto player = player_for_motion(context, motion);
    bind_animation_table(context, player);
    requested_animation(context, player) = 0;
    initialize_collision(context, object, 3, 0);
    collision_first_extent(context, primary_work) = player_radius(context, player);
    task.mode = static_cast<std::uint8_t>(Mode::Stand);
    load_character_textures(context, kAmy);
    bind_weld_table(context, player);
    setup_for_player(context, index);
    (void)create_child_task(context, 0, 3, index);
    (void)create_child_task(context, 1, 3, index);
    (void)create_child_task(context, 2, 3, index);
    auto fields = extra(context, player);
    fields.display_target = 0;
    fields.display_current = 0;
    fields.byte_81 = 0;
    fields.byte_82 = 0;
    object->destructor = destructor_callback(context);
    object->display = display_callback(context);
    initialize_auxiliary_a(context);
    initialize_auxiliary_b(context);
    initialize_auxiliary_c(context);
    fields.byte_80 = 0;
    initialize_auxiliary_d(context);
    initialize_auxiliary_e(context);
    return player;
}

// NOTSA: named common tail step; runs after every mode in source order.
void common_tail(Context &context, const TaskHandle &object, Primary task,
                 const TaskWorkHandle &motion, const Player &player) {
    set_motion(context, player);
    update_tail_objects(context, player);
    join_vertices(context, task, motion, player);
    display(context, object);
    post_display(context, motion);
    if (has_held_task(context, player))
        update_held_task(context, motion);
    character_shadow(context, task, player);
    post_shadow(context);
    if (requested_animation(context, player) != kNoCollisionAnimation) {
        calculate_collision_range(context, task);
        enter_collision_list(context, task);
    }
    underwater(context, task, motion, player);
    finish_frame(context);
    extra(context, player).byte_82 = 0;
}
// NOTSA: AmyDisplay's fade target gate. The reached branch is the source's
// unsigned request comparison; byte 0x81 keeps the target and the cancel leaf
// falls through to zero.
void update_fade(Context &context, const Player &player, const ExtraView &fields) {
    if (fields.byte_81 == 1)
        return;
    if (event_cancel(context) != 1) {
        const auto request = requested_animation(context, player);
        if (request == kFadeOneAction) {
            fields.display_target = 1.0f;
            return;
        }
        if (request > kFadeKeepAction)
            return;
    }
    fields.display_target = 0.0f;
}

// NOTSA: the source compares the extended sum against the target memory word,
// then either stores the sum or clamps the reversed difference.
void step_display(Context &context, const ExtraView &fields) {
    auto forward = exact(context, fields.display_current) + kFadeStep;
    const auto forward_comparison = forward.compare(fields.display_target);
    if (forward_comparison != X87Comparison::greater &&
        forward_comparison != X87Comparison::unordered) {
        fields.display_current = forward.rounded();
        return;
    }
    auto backward = exact(context, fields.display_current) - kFadeStep;
    const auto backward_comparison = backward.compare(fields.display_target);
    if (backward_comparison == X87Comparison::less ||
        backward_comparison == X87Comparison::equal ||
        backward_comparison == X87Comparison::unordered) {
        fields.display_current = fields.display_target;
    } else {
        fields.display_current = backward.rounded();
    }
}

// NOTSA: AMY_OBJECTS row 36 selects its sibling (row 37 or 38); the scale pair
// is that sibling and its child, not row 36 itself.
void write_display_scale(Context &context, const ExtraView &fields) {
    const auto value = fields.display_current;
    auto &root = tail_sibling(context);
    auto &child = tail_sibling_child(context);
    root.scale = {value, value, value};
    child.scale = {value, value, value};
    const auto zero = exact(context, value).compare(0.0f) == X87Comparison::equal;
    if (zero) {
        root.evaluation_flags |= kDisplayFlagZero;
        child.evaluation_flags |= kDisplayFlagZero;
        return;
    }
    root.evaluation_flags &= ~kDisplayFlagZero;
    child.evaluation_flags &= ~kDisplayFlagZero;
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    if (bits == kOneFloatBits) {
        root.evaluation_flags |= kDisplayFlagOne;
        child.evaluation_flags |= kDisplayFlagOne;
    } else {
        root.evaluation_flags &= ~kDisplayFlagOne;
        child.evaluation_flags &= ~kDisplayFlagOne;
    }
}

// NOTSA: the source guards each full angle word before narrowing the store.
void rotate_task(Context &context, Primary task, Axis axis) {
    const auto value = task.rotation.at(static_cast<unsigned>(axis));
    if (value != 0)
        rotate(context, axis, static_cast<std::uint16_t>(value));
}

// NOTSA: the body's unit-frame carry places the player center at half height.
void place_body(Context &context, Primary task, const TaskWorkHandle &primary_work,
                const Player &player) {
    push_unit_frame(context);
    const auto center = (exact(context, player_height(context, player)) * kModelCenterHeight).rounded();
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

// NOTSA: the ordinary body frame; the special body modes still fail there.
void draw_body(Context &context, Primary task, const TaskWorkHandle &primary_work,
               const Player &player, std::uint16_t animation, bool special) {
    select_palette(context, 2);
    save_control(context);
    set_control(context, kEnableConstantMaterial);
    set_white_material(context);
    push_current_frame(context);
    place_body(context, task, primary_work, player);
    if (!special) {
        if (animation == kScaleAnimation && (task.status & kScaleStatus) != 0) {
            translate(context, {0, -1.0f, 0});
            rotate(context, Axis::Z, kScaleRotation);
            scale(context, {kScaleX, kScaleY, kScaleZ});
        }
        if (has_event_action(context, primary_work))
            draw_event_model(context);
        else if (animation_mode(context, player) == 2)
            draw_generated_action(context, player, animation_frame(context, player));
        else
            draw_action(context, player, animation, animation_frame(context, player));
    }
    pop_frame(context);
    restore_material(context);
    restore_control(context);
    select_palette(context, 0);
}

// AmyDirectAhead's sensor limits and adjustment steps (source literals).
constexpr std::int32_t kSensorYawStep = 0x1000;
constexpr std::int32_t kSensorOtherStep = 0x800;
constexpr std::int32_t kSensorYawMax = 0x2000, kSensorYawMin = -0x2000;
constexpr std::int32_t kSensorPitchMax = 0x400, kSensorPitchMin = -0x1800;
constexpr std::int32_t kFirstOtherYawMax = 0x200, kFirstOtherYawMin = -0x800;
constexpr std::int32_t kSecondOtherYawMax = 0x800, kSecondOtherYawMin = -0x200;
constexpr std::int32_t kSharedOtherPitchMax = 0x800, kSharedOtherPitchMin = -0xd00;
constexpr std::int32_t kSpareMax = 0x800, kSpareMin = -0xd00;
constexpr std::int32_t kAngleMask = 0xffff;
constexpr std::int32_t kAngleSignBit = 0x8000;
constexpr std::int32_t kAngleSignExtension = 0xffff0000U;
// Source sign-extension of a stored low 16-bit angle, then its limit clamp.
std::int32_t limited_angle(std::int32_t value, std::int32_t minimum, std::int32_t maximum) {
    if (value > kAngleSignBit)
        value |= kAngleSignExtension;
    if (value > maximum)
        return maximum;
    if (value < minimum)
        return minimum;
    return value;
}
void adjust_first_sensor(DirectAheadState &state, DirectAheadCalls &calls,
                         const std::array<character_pack::ResourceId, 3> &objects) {
    auto &angles = calls.object_angles(objects[0]);
    state.yaw = limited_angle(adjust_angle(state.yaw, state.target_yaw, kSensorYawStep),
                              state.yaw_min, state.yaw_max) &
                kAngleMask;
    angles[1] = state.yaw;
    state.pitch = limited_angle(adjust_angle(state.pitch, state.target_pitch, kSensorYawStep),
                                state.pitch_min, state.pitch_max) &
                  kAngleMask;
    angles[2] = state.pitch;
}
void adjust_other_sensors(DirectAheadState &state, DirectAheadCalls &calls,
                          const std::array<character_pack::ResourceId, 3> &objects) {
    auto &first = calls.object_angles(objects[1]);
    auto &second = calls.object_angles(objects[2]);
    state.first_yaw = limited_angle(adjust_angle(state.first_yaw, state.second_target_yaw,
                                                 kSensorOtherStep),
                                    state.first_yaw_min, state.first_yaw_max) &
                      kAngleMask;
    first[1] = state.first_yaw;
    state.second_yaw = limited_angle(adjust_angle(state.second_yaw, state.second_target_yaw,
                                                  kSensorOtherStep),
                                     state.second_yaw_min, state.second_yaw_max) &
                       kAngleMask;
    second[1] = state.second_yaw;
    const auto shared = limited_angle(adjust_angle(state.first_pitch, state.second_target_pitch,
                                                   kSensorOtherStep),
                                      state.shared_pitch_min, state.shared_pitch_max) &
                        kAngleMask;
    state.first_pitch = shared;
    state.second_pitch = shared;
    first[2] = shared;
    second[2] = shared;
}
void initialize_sensors(DirectAheadState &state, DirectAheadCalls &calls,
                        const std::array<character_pack::ResourceId, 3> &objects) {
    for (std::size_t index = 0; index < objects.size(); ++index)
        state.saved_angles[index] = calls.object_angles(objects[index]);
    state.yaw_max = kSensorYawMax;
    state.yaw_min = kSensorYawMin;
    state.pitch_max = kSensorPitchMax;
    state.pitch_min = kSensorPitchMin;
    state.first_yaw_max = kFirstOtherYawMax;
    state.first_yaw_min = kFirstOtherYawMin;
    state.spare_max = kSpareMax;
    state.spare_min = kSpareMin;
    state.second_yaw_max = kSecondOtherYawMax;
    state.second_yaw_min = kSecondOtherYawMin;
    state.shared_pitch_max = kSharedOtherPitchMax;
    state.shared_pitch_min = kSharedOtherPitchMin;
}
DirectAheadWork &direct_ahead_work(const TaskHandle &task) {
    const auto work =
        task ? std::static_pointer_cast<DirectAheadWork>(task->auxiliary_native_work)
             : nullptr;
    if (!work || !work->calls)
        throw sonic::Unavailable("native_amy_direct_ahead_work");
    return *work;
}
} // namespace

void direct_ahead_task(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &work = direct_ahead_work(task);
    auto &calls = *work.calls;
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
    case 0: {
        view.mode = 1;
        initialize_sensors(work.state, calls, work.objects);
        // The destructor restores the saved sensor rotations.
        task->destructor = restore_direct_ahead_angles;
        break;
    }
    case 1:
        work.state.target_yaw = -sadx::animation::detail::animation_angle_delta(player.facing_y, player.aim_y);
        work.state.target_pitch = 0;
        work.state.second_target_yaw = 0;
        work.state.second_target_pitch = 0;
        adjust_first_sensor(work.state, calls, work.objects);
        adjust_other_sensors(work.state, calls, work.objects);
        break;
    case 2:
        // The camera-relative branch reads the player collision-info centre
        // and the camera pose; the preview never has a player task.
        throw sonic::Unavailable("native_amy_direct_ahead_camera_branch");
    case 3:
        // The event-driven branch reads eventwk; the preview never has one.
        throw sonic::Unavailable("native_amy_direct_ahead_event_branch");
    default:
        // Source CheckThingButThenDeleteObject: defer deletion to the next tick.
        (void)scheduler.free_task(task);
        break;
    }
}

void restore_direct_ahead_angles(TaskScheduler &, const TaskHandle &task) {
    auto &work = direct_ahead_work(task);
    for (std::size_t index = 0; index < work.objects.size(); ++index)
        work.calls->object_angles(work.objects[index]) = work.state.saved_angles[index];
}

// The reached prefix of AmyUpdateActionState: the Chao branch, the damage gate,
// MD_AMY_STND's transition chain and MD_AMY_PLON's next-action re-check. The
// stand chain's first nonzero result stops the frame; every later mode body
// stays unrecovered and fails loudly.
void update_action_state(Context &context, Primary task, const TaskWorkHandle &motion,
                         const Player &player) {
    const auto current_stage = stage(context);
    if (current_stage >= 39 && current_stage <= 42)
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
            task.status = static_cast<std::uint16_t>(task.status & kHurtClear);
            wait = static_cast<std::uint16_t>(wait - 1);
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
        if (check_next_action(context, task, player, motion) ||
            check_fall(context, task, player, motion) ||
            check_drop_off(context, task, player) || check_drtk(context, task, player) ||
            check_jump(context, task, player) ||
            check_grab(context, task, player, motion) ||
            check_handle(context, task, player, motion) ||
            check_balance(context, task, player) || check_hat(context, task, player))
            return;
        if (stage_pickup(context, task, motion, player)) {
            task.mode = kCandyStartMode;
            requested_animation(context, player) = kCandyStartAnimation;
        } else if (stage_action(context, task, motion, player)) {
            return;
        }
        // GetAnalog is consumed before speed.x. Both gates share the walk store;
        // the pickup store above is overwritten when either gate is nonzero.
        if (analog_input(context, task) ||
            exact(context, horizontal_speed(context, motion)).compare(0.0f) !=
                X87Comparison::equal) {
            task.mode = static_cast<std::uint8_t>(Mode::Walk);
            requested_animation(context, player) = kWalkAnimation;
            return;
        }
        // Source case 1 ends here; the idle path has no timer or animation store.
        break;
    case Mode::Fall:
        // The source fall update re-tests the next-action gate first; the
        // landing/speed continuation behind it stays a named seam.
        if (check_next_action(context, task, player, motion))
            return;
        unrecovered_mode(context, task.mode);
    case Mode::Plon:
        // Source case 13 tests the held-object bit before the next-action gate.
        // The reached status is clear, so only the next-action check runs; the
        // case discards its result and returns without the shared exit.
        if ((task.status & kHeldObjectStatus) != 0)
            unrecovered_mode(context, task.mode);
        (void)check_next_action(context, task, player, motion);
        return;
    default:
        unrecovered_mode(context, task.mode);
    }
}

// The reached MD_AMY_FALL body shares BigTheCat's mode-eight composition: the
// six callees run in source order and each leaf keeps its own owner boundary.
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
    if (check_edit_mode(context) != 0)
        task.mode = static_cast<std::uint8_t>(Mode::Edit);
    else if (static_cast<Mode>(task.mode) != Mode::Slash)
        update_action_state(context, task, motion, player);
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
    case Mode::Plon:
        // The source mode dispatch sends MD_AMY_PLON straight to the shared
        // common tail, so it has no ground-sequence body of its own.
        break;
    default:
        unrecovered_mode(context, task.mode);
    }
    common_tail(context, object, task, motion, player);
}
// NOTSA: the recovered AmyDisplay body. The special-mode preamble and the
// event/generated action branches remain named seams; the reached selection
// path draws the Stand table action and runs the source shadow tail.
void display(Context &context, const TaskHandle &object) {
    const auto player = player_for_motion(context, object->motion_work);
    const auto primary_work = object->primary_work;
    auto task = primary(context, primary_work);
    set_z_compare(context, kDisplayZCompare);
    auto fields = extra(context, player);
    update_fade(context, player, fields);
    step_display(context, fields);
    write_display_scale(context, fields);
    const auto animation = animation_mode(context, player) == 2
                               ? current_animation(context, player)
                               : requested_animation(context, player);
    if ((wait_timer(context) & kDisplayGate) == 0) {
        select_body_textures(context);
        const bool special = special_body(context, task.mode);
        draw_body(context, task, primary_work, player, animation, special);
    }
    reset_z_compare(context);
    if (paused(context))
        draw_character_shadow(context, player, object);
}

// The three mode-zero children the amended source creates after the collision
// and weld setup. Child A is the shared face effect; B and C share the model
// swap body and differ only in the imported object and model rows.
namespace {
constexpr unsigned kEffectSiblingRow = 30;
constexpr unsigned kEffectOriginalRow = 31;
constexpr unsigned kEffectMorphedRow = 32;
constexpr unsigned kEffectMotionRow = 0;

ChildSwapWork &child_work(const TaskHandle &task) {
    const auto work = task ? std::static_pointer_cast<ChildSwapWork>(
                                 task->auxiliary_native_work)
                           : nullptr;
    if (!work || !work->calls)
        throw sonic::Unavailable("native_amy_child_work");
    return *work;
}
// NOTSA: source prologue shared by AmyChildTaskB and AmyChildTaskC; the caller
// installs the matching destructor and selects the reached mode-one body.
enum class ChildTrailKind { b, c };
void run_child_swap(TaskScheduler &scheduler, const TaskHandle &task, ChildTrailKind kind,
                    TaskCallback destructor) {
    auto &work = child_work(task);
    auto &calls = *work.calls;
    auto view = player_initialization::bind_primary_view(task);
    const auto player = calls.player(view.player_index);
    // The source frees the task when playertwp[player] is null.
    if (!player.present) {
        (void)scheduler.free_task(task);
        return;
    }
    // The source activates only while the requested PL_ACTION row is bound to
    // AMY_OBJECTS[0], the root object.
    if (calls.action_object(player.requested_action) != calls.root_object())
        return;
    switch (view.mode) {
    case 0:
        view.mode = 1;
        // The source writes AMY_MODELS row 2 (B) or row 4 (C) into the target
        // object's model pointer; the destructor restores the paired row.
        calls.set_object_model(work.object, work.swapped_model);
        task->destructor = destructor;
        break;
    case 1: {
        // Both children regenerate their imported trail mesh every tick. B
        // rotates the points by a phase-driven angle; C steers them toward the
        // four reference node positions. Both then republish the swapped model.
        const auto index = view.player_index;
        if (kind == ChildTrailKind::b) {
            struct CallsTrig final : amy_trails::ChildBTrig {
                ChildCalls &calls;
                explicit CallsTrig(ChildCalls &calls) : calls(calls) {}
                float cosine(std::int32_t angle) override { return calls.cosine(angle); }
            } trig{calls};
            const auto speed = calls.motion_speed(index);
            const auto result = amy_trails::advance_child_b(
                work.trail_b, {speed.x, speed.y, speed.z}, trig, calls.arithmetic());
            view.rotation[2] = result.angle;
            calls.deform_trail_b(index, work.original_model, work.swapped_model, result.angle);
        } else {
            calls.update_trail_c(index, work.original_model, work.swapped_model);
        }
        calls.set_object_model(work.object, work.swapped_model);
        break;
    }
    default:
        // Source CheckThingButThenDeleteObject defers deletion one tick.
        (void)scheduler.free_task(task);
        break;
    }
}
void restore_child_model(const TaskHandle &task) {
    auto &work = child_work(task);
    work.calls->set_object_model(work.object, work.original_model);
}
} // namespace

void child_a_task(TaskScheduler &scheduler, const TaskHandle &task) {
    character_initialization_effect::initialize(scheduler, task, kEffectSiblingRow,
                                                kEffectOriginalRow, kEffectMorphedRow,
                                                kEffectMotionRow);
}

void child_b_task(TaskScheduler &scheduler, const TaskHandle &task) {
    run_child_swap(scheduler, task, ChildTrailKind::b, child_b_destruct);
}

void child_b_destruct(TaskScheduler &, const TaskHandle &task) { restore_child_model(task); }

void child_c_task(TaskScheduler &scheduler, const TaskHandle &task) {
    run_child_swap(scheduler, task, ChildTrailKind::c, child_c_destruct);
}

void child_c_destruct(TaskScheduler &, const TaskHandle &task) { restore_child_model(task); }
} // namespace sadx::amy_selection
