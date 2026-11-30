#include "player/sonic_model.hpp"
#include "player/player_initialization.hpp"
#include "player/sonic_player.hpp"
#include <stdexcept>

namespace sadx::sonic_model {
namespace {
// SonicDisplay's renderer and transform literals.
constexpr std::uint32_t kConstantAttributeOr = 0x80000;
constexpr std::uint32_t kControl3dConstant = 0x10;
constexpr std::int32_t kHalfTurn = 0x8000;
constexpr std::uint16_t kScaleRotation = 0x2000;
constexpr std::uint8_t kHandPoseMask = 0x11;
// SonicDirectAhead's sensor limits and adjustment steps (source literals).
constexpr std::int32_t kSensorYawStep = 0x1000;
constexpr std::int32_t kSensorOtherStep = 0x800;
constexpr std::int32_t kSensorYawMax = 0x2000, kSensorYawMin = -0x2000;
constexpr std::int32_t kSensorPitchMax = 0x400, kSensorPitchMin = -0x1800;
constexpr std::int32_t kFirstOtherYawMax = 0x200, kFirstOtherYawMin = -0x1b00;
constexpr std::int32_t kSecondOtherYawMax = 0x1b00, kSecondOtherYawMin = -0x200;
constexpr std::int32_t kSharedOtherPitchMax = 0x800, kSharedOtherPitchMin = -0xd00;
constexpr std::int32_t kSpareMax = 0x800, kSpareMin = -0xd00;
constexpr std::int32_t kAngleMask = 0xffff;
constexpr std::int32_t kAngleSignBit = 0x8000;
constexpr std::uint32_t kAngleSignExtension = 0xffff0000U;
// Source SubAngle: signed 16-bit difference.
std::int32_t sub_angle(std::int32_t a, std::int32_t b) {
    return static_cast<std::int16_t>(static_cast<std::uint16_t>(a - b));
}
// Source AdjustAngle: step the low 16-bit angle toward the target by at most
// step, returning the target when already within range.
std::int32_t adjust_angle(std::int32_t current, std::int32_t target, std::int32_t step) {
    const auto from = static_cast<std::uint16_t>(current);
    const auto to = static_cast<std::uint16_t>(target);
    const auto difference = static_cast<std::int16_t>(static_cast<std::uint16_t>(to - from));
    if (difference > step)
        return static_cast<std::uint16_t>(from + step);
    if (difference < -step)
        return static_cast<std::uint16_t>(from - step);
    return to;
}
// Source sign-extension of a stored low 16-bit angle, then its limit clamp.
std::int32_t limited_angle(std::int32_t value, std::int32_t minimum, std::int32_t maximum) {
    if (value > kAngleSignBit)
        value |= static_cast<std::int32_t>(kAngleSignExtension);
    if (value > maximum)
        return maximum;
    if (value < minimum)
        return minimum;
    return value;
}
void adjust_first_sensor(DirectAheadWorkState &state, DirectAheadCalls &calls,
                         const std::array<ObjectId, 3> &objects) {
    auto &angles = calls.object_angles(objects[0]);
    state.yaw = limited_angle(adjust_angle(state.yaw, state.target_yaw, kSensorYawStep),
                              state.yaw_min, state.yaw_max) & kAngleMask;
    angles[1] = state.yaw;
    state.pitch = limited_angle(adjust_angle(state.pitch, state.target_pitch, kSensorYawStep),
                                state.pitch_min, state.pitch_max) & kAngleMask;
    angles[2] = state.pitch;
}
void adjust_other_sensors(DirectAheadWorkState &state, DirectAheadCalls &calls,
                          const std::array<ObjectId, 3> &objects) {
    auto &first = calls.object_angles(objects[1]);
    auto &second = calls.object_angles(objects[2]);
    state.first_yaw = limited_angle(adjust_angle(state.first_yaw, state.second_target_yaw,
                                                 kSensorOtherStep),
                                    state.first_yaw_min, state.first_yaw_max) & kAngleMask;
    first[1] = state.first_yaw;
    state.second_yaw = limited_angle(adjust_angle(state.second_yaw, state.second_target_yaw,
                                                  kSensorOtherStep),
                                     state.second_yaw_min, state.second_yaw_max) & kAngleMask;
    second[1] = state.second_yaw;
    const auto shared = limited_angle(adjust_angle(state.first_pitch, state.second_target_pitch,
                                                   kSensorOtherStep),
                                      state.shared_pitch_min, state.shared_pitch_max) & kAngleMask;
    state.first_pitch = shared;
    state.second_pitch = shared;
    first[2] = shared;
    second[2] = shared;
}
void initialize_sensors(DirectAheadWorkState &state, DirectAheadCalls &calls,
                        const std::array<ObjectId, 3> &objects) {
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
} // namespace
void initialize_prefix(State &state, character_pack::ObjectState &objects, ObjectId attach,
                       ObjectId root, Player player, bool alternate, Calls &calls) {
    if (!alternate) {
        auto &object = objects.object(root);
        if (object.sibling != attach) {
            object.sibling = attach;
            player.joins = &state.joins;
            // Reread the live object after publication, just as the source does.
            state.joins.rows.at(11).destination_object =
                &objects.object(objects.object(root).sibling);
            player.join_mode = 0;
            calls.join_vertices();
            player.joins = &state.joins;
        }
    }
    // Metal skips only the splice above. Both paths read the same live slot six.
    state.model_sibling = objects.object(root).sibling;
    calls.initialize_collision();
    // CCL_Init's return is ignored. Its failed allocation must still fault here.
    calls.store_collision_extent();
    player.mode = 1;
    player.idle_timer = 0;
}
void initialize_resources(State &state, InitializationCalls &calls) {
    calls.load_textures(0);
    if (calls.metal())
        calls.load_textures(8);
    calls.clear_free_word(0);
    calls.clear_free_word(1);
    calls.load_collision_task(calls.player_index()); // The source ignores failure.
    calls.set_motion();
    const auto metal = calls.metal();
    auto &table = metal ? state.metal_joins : state.joins;
    const auto stage = static_cast<std::uint32_t>(static_cast<std::int32_t>(calls.stage()));
    const auto act = calls.act();
    constexpr std::uint32_t kStageMask = 0xff00;
    constexpr std::uint32_t kFinalEgg = 0x1300;
    const bool final_egg = (((stage << 8) | act) & kStageMask) == kFinalEgg;
    for (std::size_t row = 0; table.rows.at(row).object; ++row) {
        auto &join = table.rows.at(row);
        if (join.object == calls.join_target())
            join.input_mode = final_egg ? 2 : 0;
    }
    calls.publish_join_table(table);
    calls.join_vertices();
    if (!calls.metal()) {
        calls.create_effect(2);
        calls.create_effect(3);
    }
    calls.install_callbacks();
    calls.set_motion(); // Common tail: the source calls PSetMotion a second time.
}
void update_common_model_links(character_pack::ObjectState &objects, CommonTailCalls &calls) {
    constexpr std::uint16_t kSkipModelJoin = 0x100;
    constexpr std::uint16_t kLightShoes = 2, kCrystalRing = 1; // Upgrades
    if (calls.status() & kSkipModelJoin)
        return;
    if (!calls.metal()) {
        const auto equipment = calls.equipment();
        if (equipment & kLightShoes) {
            const auto root = calls.model_slot(19);
            const auto sibling = calls.model_slot(58);
            objects.object(root).sibling = sibling;
        } else {
            const auto sibling = calls.model_slot(20);
            const auto root = calls.model_slot(19);
            objects.object(root).sibling = sibling;
        }
        const auto sibling = calls.model_slot((equipment & kLightShoes) ? 60 : 15);
        const auto root = calls.model_slot(14);
        objects.object(root).sibling = sibling;
        const auto upgraded = (calls.equipment() & kCrystalRing) != 0;
        const auto hand = calls.model_slot(62);
        const auto held = calls.model_slot(upgraded ? 63 : 3);
        objects.object(hand).sibling = held;
    }
    calls.join_vertices();
}
TaskHandle create_initialization_task(TaskScheduler &scheduler, unsigned flags, int level,
                                      TaskCallback callback) {
    const auto created = scheduler.create_element(flags, level, callback);
    if (created)
        return created.task;
    const bool work_exhausted = created.failure == TaskFailure::WorkFailure &&
                                created.work_failure == TaskWorkFailure::Exhausted &&
                                (created.step == TaskStep::PrimaryInitialization ||
                                 created.step == TaskStep::MotionInitialization) &&
                                created.task && created.task->retired();
    if (created.failure == TaskFailure::SourcePoolExhausted || work_exhausted)
        return {};
    TaskScheduler::raise_callback_failure(created);
}
bool load_collision_task(const std::array<ObjectId, 3> &objects, std::uint8_t player,
                         TaskScheduler &scheduler, TaskWorkArena &arena,
                         std::shared_ptr<DirectAheadCalls> calls) {
    const auto task = create_initialization_task(scheduler, 2, 2, collision_task);
    if (!task)
        return false;
    const auto allocated = arena.allocate(136);
    if (!allocated) {
        if (allocated.failure != TaskWorkFailure::Exhausted)
            throw std::runtime_error("sonic_collision_motion_allocation");
        const auto freed = scheduler.free_task(task);
        if (!freed)
            TaskScheduler::raise_callback_failure(freed);
        return false;
    }
    // Publication precedes the primary index and individual object reads.
    task->motion_work = allocated.work;
    player_initialization::establish_zeroed_primary(scheduler, task);
    player_initialization::bind_primary_view(task).player_index = player;
    auto work = std::make_shared<CollisionTaskWork>();
    work->allocation = allocated.work;
    work->calls = std::move(calls);
    task->auxiliary_native_work = work;
    for (std::size_t index = 0; index < work->objects.size(); ++index)
        work->objects[index] = objects[index];
    return true;
}
namespace {
CollisionTaskWork &collision_work(const TaskHandle &task) {
    const auto work = task ? std::static_pointer_cast<CollisionTaskWork>(
                                 task->auxiliary_native_work)
                           : nullptr;
    if (!work || !work->calls)
        throw sonic::Unavailable("sonic_direct_ahead_work");
    return *work;
}
} // namespace
void collision_task(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &work = collision_work(task);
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
        // The destructor restores the model rotations saved above.
        task->destructor = restore_direct_ahead_angles;
        break;
    }
    case 1:
        work.state.target_yaw = -sub_angle(player.facing_y, player.aim_y);
        work.state.target_pitch = 0;
        work.state.second_target_yaw = 0;
        work.state.second_target_pitch = 0;
        adjust_first_sensor(work.state, calls, work.objects);
        adjust_other_sensors(work.state, calls, work.objects);
        break;
    case 2:
        // The camera-relative branch reads the player collision-info centre and
        // the camera pose; the preview never has a player task.
        throw sonic::Unavailable("sonic_direct_ahead_camera_branch");
    case 3:
        // The event-driven branch reads eventwk; the preview never has one.
        throw sonic::Unavailable("sonic_direct_ahead_event_branch");
    default:
        // Source CheckThingButThenDeleteObject: defer deletion to the next tick.
        (void)scheduler.free_task(task);
        break;
    }
    // The direct-ahead task's final stores copy the first sensor's yaw and
    // pitch words unchanged into SONIC_OBJECTS slot 55, the aura transform
    // root. The source stores full 32-bit words, so it never truncates them.
    if (view.player_index == 0) {
        auto &sensor = calls.object_angles(work.objects[0]);
        auto &aura = calls.object_angles(calls.action_model());
        aura[1] = sensor[1];
        aura[2] = sensor[2];
    }
}
void restore_direct_ahead_angles(TaskScheduler &, const TaskHandle &task) {
    auto &work = collision_work(task);
    for (std::size_t index = 0; index < work.objects.size(); ++index)
        work.calls->object_angles(work.objects[index]) = work.state.saved_angles[index];
}
// NOTSA: separate source function, reached from SonicDisplay before the body.
// FUNCTION: SONIC 0x493500 Sonic_MorphStretchyFeet
void morph_stretchy_feet(DisplayCalls &calls, std::uint16_t requested_animation) {
    constexpr std::uint16_t kStretchyFeetAnimation = 0xd;
    if (requested_animation == kStretchyFeetAnimation) {
        // The full-stretch/full-restore animation body is unrecovered; the
        // preview's requested animation is zero and never takes this branch.
        calls.morph_stretchy_feet();
        return;
    }
    // Non-stretch path: both written floats are the free work's zeroed words.
    calls.clear_free_word(0);
    calls.clear_free_word(1);
    calls.restore_original_foot_models();
}
void display(DisplayCalls &calls, DisplayTask task, DisplayPlayer player,
             const NinjaVector &position) {
    if (!calls.visible(position))
        return;
    calls.set_depth_comparison(1);
    calls.save_constant_attributes();
    calls.on_constant_attributes(0, kConstantAttributeOr);
    calls.save_control3d();
    calls.set_control3d(kControl3dConstant);
    calls.set_white_material();
    calls.set_palette(calls.super_sonic() != 0 ? 4 : 2);
    // The source splices slot six's sibling into the weld row and caches it only
    // when the live sibling differs from the previous frame's value.
    if (calls.metal() == 0 && calls.root_sibling() != calls.cached_sibling()) {
        player.join_mode = 2;
        calls.publish_weld_table();
        calls.join_vertices();
        calls.store_weld_destination(calls.root_sibling());
        player.join_mode = 0;
        calls.publish_weld_table();
        calls.join_vertices();
        calls.store_cached_sibling(calls.root_sibling());
    }
    std::uint16_t animation = player.requested_animation;
    if (player.animation_mode == 2)
        animation = player.current_animation;
    if ((task.control_timer & 2) == 0)
        calls.select_texture(animation);
    if (calls.metal() == 0)
        morph_stretchy_feet(calls, player.requested_animation);
    calls.push_matrix();
    const auto center = calls.collision_center();
    calls.translate(center);
    if (task.rotation[2] != 0)
        calls.rotate_z(static_cast<std::uint16_t>(task.rotation[2]));
    if (task.rotation[0] != 0)
        calls.rotate_x(static_cast<std::uint16_t>(task.rotation[0]));
    const auto yaw = kHalfTurn - task.rotation[1];
    if (yaw != 0)
        calls.rotate_y(static_cast<std::uint16_t>(yaw));
    constexpr std::uint16_t kScaleAnimation = 14;
    if (animation == kScaleAnimation && (task.status & 3) != 0) {
        calls.translate({0, -1.0f, 0});
        calls.rotate_z(kScaleRotation);
        calls.scale({0.7f, 1.1f, 0.8f});
    }
    if (calls.has_event_action()) {
        calls.draw_event_model();
    } else {
        if (player.animation_mode == 2)
            calls.draw_special_body();
        else {
            constexpr std::uint16_t kHandPoseSwap = 0x20;
            constexpr std::uint16_t kSuperAnimation = 0x91;
            constexpr std::uint16_t kHandPoseFlag = 0x100;
            auto id = animation;
            if ((task.status & kHandPoseFlag) != 0 && id != kSuperAnimation &&
                (calls.hand_pose_flags() & kHandPoseMask) != 0)
                id = kHandPoseSwap;
            calls.draw_body(id);
        }
        constexpr std::uint16_t kLightDashFlag = 0x200;
        if ((task.status & kLightDashFlag) != 0) {
            calls.set_palette(0);
            calls.draw_light_dash_model();
        }
    }
    calls.pop_matrix();
    calls.set_palette(0);
    calls.reset_material();
    calls.load_control3d();
    calls.load_constant_attributes();
    calls.restore_depth_comparison();
    if (calls.paused())
        calls.draw_shadow();
}
} // namespace sadx::sonic_model
