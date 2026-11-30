#include "player/big_selection_core.hpp"
#include "math/ninja_math.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/player_direction_reset.hpp"
#include "player/animation/animation_engine.hpp"
#include "player/player_heading.hpp"
#include "player/sonic_player.hpp"
#include <cstring>
#include <memory>

namespace sadx::big_selection {
namespace {
constexpr std::uint8_t kBig = 7;
constexpr std::uint16_t kFollowFloorReference = 32;
constexpr std::uint16_t kOnCollision = 2;
enum class Mode : std::uint8_t { // MD_BIG, New.h names
    Initialize = 0, // MD_BIG_INIT
    Stand = 1, // MD_BIG_STND
    Fall = 8, // MD_BIG_FALL
    Plon = 14, // MD_BIG_PLON
    PetLoop = 52, // MD_BIG_CNADE_LOOP
    Cart = 55, // MD_BIG_CART
    SwimWait = 47, // MD_BIG_W_WAIT
    Swim = 48, // MD_BIG_W_SWIM
    Kill = 58, // MD_BIG_KILL
    Edit = 59 // MD_BIG_EDIT
};
// BigDisplay's render leaves and the source's animation selection literals.
constexpr std::int32_t kDisplayZCompare = 3;
constexpr std::int32_t kDisplayPalette = 2;
constexpr std::uint32_t kIgnoreAmbient = 0x00080000;
constexpr std::uint32_t kEnableConstantMaterial = 16;
constexpr std::uint16_t kDisplayGate = 2;
constexpr std::uint16_t kGeneratedAnimationMode = 2;
constexpr std::int32_t kHalfTurn = 0x8000;
constexpr std::uint16_t kCollisionEnabled = 16;
constexpr std::uint16_t kFishFlagHighBit = 0x8000;
constexpr std::uint16_t kItemHighBit = 0x8000;
constexpr std::uint8_t kCartDamageKeep = 0xf4;
constexpr std::uint8_t kDamageClassClear = 0xf0;
constexpr std::uint16_t kStatusGroundReference = 0x400;
constexpr std::uint16_t kActHighByteMask = 0xff00;
constexpr std::uint16_t kStage19Word = 0x1300;
constexpr std::uint16_t kHurtStatusKeep = 0xceff;
constexpr std::uint16_t kItemLowBitsClear = 0xfffc;
constexpr std::uint16_t kSwimAnimation = 0x30;
constexpr std::uint16_t kRodEquipped = 0x1000;
constexpr std::uint16_t kHolderEquipped = 0x800;
// taskwk status bit 0x800 selects the held-object branches.
constexpr std::uint16_t kHeldObject = 0x800;

// NOTSA: named entry step; captured primary/motion/player are source locals.
void enter(Context &context, Primary task, const TaskWorkHandle &primary_work,
           const TaskWorkHandle &motion, const Player &player) {
    auto publications = current(context);
    publications.primary = primary_work;
    publications.player = player_allocation(context, player);
    const auto flags = task.status;
    bool aligned = false;
    if ((flags & kFollowFloorReference) != 0) {
        const auto comparison = exact(context, vertical_speed(context, motion)).compare(0.0f);
        aligned = comparison == X87Comparison::less || comparison == X87Comparison::equal;
    }
    const auto mode = static_cast<Mode>(task.mode);
    if (!aligned || mode == Mode::SwimWait || mode == Mode::Swim) {
        task.status = flags & ~kOnCollision;
        return;
    }
    task.status = flags | kOnCollision;
    task.rotation[0] = floor_angle(context, primary_work, 0);
    task.rotation[2] = floor_angle(context, primary_work, 2);
    (void)player;
}

// NOTSA: the free-work flag words are consumed before the mode dispatch.
void consume_flags(Context &context, const TaskHandle &object, const Player &player) {
    if (!player)
        return;
    auto &globals = state(context);
    if ((free_flags(context, player) & 1) != 0) {
        lure_handle(context, player) = create_flag_task(context, object);
        free_flags(context, player) &= ~1u;
    }
    if ((free_flags(context, player) & 2) != 0) {
        globals.fish_flag = static_cast<std::int16_t>(
            static_cast<std::uint16_t>(globals.fish_flag) | kFishFlagHighBit);
        free_flags(context, player) &= ~2u;
    }
}

// NOTSA: the pre-dispatch collision changes are shared by all source modes.
void prepare_collision(Context &context, Primary task, const TaskWorkHandle &primary_work,
                       const Player &player) {
    if (!has_collision(context, primary_work))
        return;
    const auto mode = static_cast<Mode>(task.mode);
    auto &damage = collision_damage(context, primary_work, 0);
    if ((item_word(context, player) & kItemHighBit) != 0) {
        damage = damage | 15;
    } else if (mode == Mode::Cart) {
        damage = (damage & kCartDamageKeep) | 4;
    } else {
        auto &attributes = collision_attributes(context, primary_work, 1);
        attributes = (task.status & kStatusGroundReference) == 0 ? attributes | kCollisionEnabled
                                                : attributes & ~kCollisionEnabled;
        damage = damage & kDamageClassClear;
    }
    auto &first = collision_attributes(context, primary_work, 2);
    first = mode == Mode::PetLoop ? first & ~kCollisionEnabled : first | kCollisionEnabled;
}

// NOTSA: mode 0 is one named source step, not a replacement actor factory.
Player initialize(Context &context, const TaskHandle &object, Primary task,
                  const TaskWorkHandle &primary_work, const TaskWorkHandle &motion) {
    const auto index = task.player_index; // captured before the character store
    task.character = kBig;
    initialize_player(context, index, object);
    auto player = player_for_motion(context, motion);
    bind_animation_table(context, player);
    requested_animation(context, player) = 0;
    free_flags(context, player) = 0;
    auto &globals = state(context);
    globals.display_scale = game_mode(context) != 10 ? 5.5f : 1.5f;
    initialize_collision(context, object, 3, 0);
    collision_first_extent(context, primary_work) = player_radius(context, player);
    task.mode = static_cast<std::uint8_t>(Mode::Stand);
    idle_timer(context, player) = 0;
    const auto stage_word = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(stage(context)) << 8) |
        (act(context) & kActHighByteMask));
    if (stage_word == kStage19Word)
        load_big_pvm_textures(context);
    else
        load_character_textures(context, kBig);
    setup_for_player(context, index);
    bind_weld_table(context, player);
    (void)create_child_task(context, 0, 3, index);
    (void)create_child_task(context, 1, 3, index);
    if (index == 0) {
        globals.lure_task = create_lure_task(context, object);
        lure_handle(context, player) = globals.lure_task;
        if (index == 0)
            (void)create_child_task(context, 2, 6, index);
    }
    globals.fish_count = 0;
    globals.stage12_flag = 0;
    globals.fish_flag = 0;
    object->destructor = destructor_callback(context);
    object->display = display_callback(context);
    return player;
}

// NOTSA: named entry step of BigUpdateActionState; the checker callees stay
// seams until their bodies are recovered in stop order.
void update_action_state(Context &context, Primary task, const TaskWorkHandle &motion,
                         const Player &player) {
    auto &globals = state(context);
    const auto current_stage = stage(context);
    if (current_stage >= 39 && current_stage <= 42)
        chao_setup(context, motion, task.player_index);
    if (player) {
        if ((item_word(context, player) & kItemHighBit) == 0) {
            auto &wait = wait_timer(context);
            if (wait == 0) {
                if (!check_damage(context, task, motion, player)) {
                    task.status = task.status & ~kFishFlagHighBit;
                } else {
                    task.status = task.status | kFishFlagHighBit;
                    if ((task.status & kStatusGroundReference) != 0)
                        hurt_reaction(context, motion);
                    task.status = task.status & kHurtStatusKeep;
                    if ((globals.fish_flag & 1) != 0)
                        globals.fish_flag = static_cast<std::int16_t>(globals.fish_flag | 4);
                    auto &item = item_word(context, player);
                    if ((item & 3) == 0)
                        scatter_rings(context, task.player_index);
                    else
                        item = item & kItemLowBitsClear;
                }
            } else {
                task.status = task.status & ~4u;
                wait = static_cast<std::uint16_t>(wait - 1);
            }
        } else {
            task.status = task.status | kFishFlagHighBit;
            wait_timer(context) = 0;
        }
    }
    if (static_cast<Mode>(task.mode) == Mode::Stand) {
        if (check_next_action(context, task, motion, player) ||
            check_water_entry(context, task, player) ||
            check_fall(context, task, player) || check_jump(context, task, player) ||
            check_grab(context, task, player) || check_attack(context, task, player))
            return;
        if (stage_pickup(context, task, motion, player)) {
            task.mode = 51; // MD_BIG_CNADE_START
            requested_animation(context, player) = 101;
        } else if (stage_action(context, task, player)) {
            return;
        }
        if (analog_input(context, task))
            return;
        if (exact(context, contact_depth(context, player)).compare(0.77f) == X87Comparison::less &&
            exact(context, slide_threshold(context, player))
                    .compare(analog_magnitude(context)) == X87Comparison::less) {
            task.mode = 13; // MD_BIG_SLID
            requested_animation(context, player) = 25;
        }
    } else if (static_cast<Mode>(task.mode) == Mode::Fall) {
        // Source order: next action, water entry, then the ground gate. The
        // reached preview has no ground bits, so it returns before the
        // unrecovered fall action body.
        if (check_next_action(context, task, motion, player) ||
            check_water_entry(context, task, player))
            return;
        if ((task.status & 3) == 0)
            return;
        unrecovered_mode(context, task.mode);
    } else if (static_cast<Mode>(task.mode) == Mode::Plon) {
        // Source mode 14 tests the held-object bit first: set takes the
        // unrecovered holding transition, clear runs only the next-action
        // check before returning.
        if ((task.status & kHeldObject) != 0)
            throw sonic::Unavailable("native_big_plon_holding");
        (void)check_next_action(context, task, motion, player);
    }
}

// NOTSA: named equipment step of the common tail; the morph vertex writer
// stays a seam until its body is recovered.
void update_equipment(Context &context, const TaskWorkHandle &motion, const Player &player) {
    const auto equipped = equipment(context, player);
    auto &rod = equipment_object(context, 33);
    if ((equipped & kRodEquipped) == 0) {
        rod.sibling = equipment_identity(context, 32);
    } else {
        rod.sibling = equipment_identity(context, 31);
        auto &morph = morph_amount(context, player);
        if (!check_morph(context, motion)) {
            morph = morph <= 0.0f ? 0.0f : (exact(context, morph) - 0.05f).rounded();
        } else if (morph >= 1.0f) {
            morph = 1.0f;
        } else {
            morph = (exact(context, morph) + 0.05f).rounded();
        }
        morph_vertices(context, 0, morph);
        morph_vertices(context, 1, morph);
    }
    auto &holder = equipment_object(context, 34);
    if ((equipped & kHolderEquipped) == 0) {
        holder.model = equipment_model(context, 2);
        holder.child = equipment_identity(context, 35);
    } else {
        holder.model = equipment_model(context, 3);
        holder.child = equipment_identity(context, 36);
    }
}

// NOTSA: the source guards each full angle word before narrowing the store.
void rotate_task(Context &context, Primary task, Axis axis) {
    const auto value = task.rotation.at(static_cast<unsigned>(axis));
    if (value != 0)
        rotate(context, axis, static_cast<std::uint16_t>(value));
}

// NOTSA: the display body's texture, matrix and action sequence. The source
// translates by collision record 0's center, which the rod update produced.
void draw_body(Context &context, Primary task, const TaskWorkHandle &primary_work,
               const Player &player, std::uint16_t animation) {
    select_body_textures(context);
    save_control(context);
    set_control(context, kEnableConstantMaterial);
    set_white_material(context);
    push_current_frame(context);
    translate_to_collision_center(context, primary_work);
    rotate_task(context, task, Axis::Z);
    rotate_task(context, task, Axis::X);
    const auto facing = kHalfTurn - task.rotation[1];
    if (facing != 0)
        rotate(context, Axis::Y,
               static_cast<std::uint16_t>(kHalfTurn -
                                          static_cast<std::uint16_t>(task.rotation[1])));
    scale(context, task.scale);
    if (has_event_action(context, primary_work))
        draw_event_model(context);
    else if (task.mode == static_cast<std::uint8_t>(Mode::Edit))
        draw_edit_object(context, animation);
    else
        draw_action(context, player, animation, animation_frame(context, player));
    pop_frame(context);
    reset_material(context);
    load_control(context);
}

// NOTSA: named common tail step; runs after every mode in source order.
void common_tail(Context &context, const TaskHandle &object, Primary task,
                 const TaskWorkHandle &primary_work, const TaskWorkHandle &motion,
                 const Player &player) {
    set_motion(context, player);
    update_equipment(context, motion, player);
    join_vertices(context, task, motion, player);
    update_rod(context, motion);
    display(context, object);
    if (has_held_task(context, player))
        update_held_task(context, motion);
    character_shadow(context, task, player);
    if (current_animation(context, player) != kSwimAnimation) {
        calculate_collision_range(context, task);
        enter_collision_list(context, task);
    }
    underwater(context, task, motion, player);
    (void)primary_work;
}

// BigDirectAhead's sensor limits and adjustment steps (source literals).
constexpr std::int32_t kSensorYawStep = 0x1000;
constexpr std::int32_t kSensorOtherStep = 0x800;
constexpr std::int32_t kSensorYawMax = 0x1800;
constexpr std::int32_t kSensorYawMin = -0x1800;
constexpr std::int32_t kSensorPitchMax = 0x400;
constexpr std::int32_t kSensorPitchMin = -0x1800;
constexpr std::int32_t kFirstOtherYawMax = 0x400;
constexpr std::int32_t kFirstOtherYawMin = -0x400;
constexpr std::int32_t kSecondOtherYawMax = 0x400;
constexpr std::int32_t kSecondOtherYawMin = -0x400;
constexpr std::int32_t kSharedOtherPitchMax = 0x400;
constexpr std::int32_t kSharedOtherPitchMin = -0x400;
constexpr std::int32_t kSpareMax = 0x400;
constexpr std::int32_t kSpareMin = -0x400;
constexpr std::int32_t kAngleMask = 0xffff;
constexpr std::int32_t kAngleSignBit = 0x8000;
constexpr std::int32_t kAngleSignExtension = 0xffff0000U;
constexpr float kLinePlaneParallelCosine = 0.025f; // source threshold
constexpr double kPlaneDistanceScale = 1.0;        // source projection distance scale
// BigDirectAhead's two fixed plane normals.
constexpr float kFirstNormalX = 0.8931319713592529f;
constexpr float kFirstNormalY = -0.33921098709106445f;
constexpr float kFirstNormalZ = 0.2953839898109436f;
constexpr float kSecondNormalX = 0.8930420279502869f;
constexpr float kSecondNormalZ = -0.2956559956073761f;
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
void initialize_sensors(DirectAheadWork &work, DirectAheadCalls &calls) {
    auto &state = work.state;
    state.saved_angles[0] = calls.object_angles(work.objects[0]);
    work.saved_positions[0] = calls.object_position(work.objects[1]);
    work.saved_positions[1] = calls.object_position(work.objects[2]);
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
// NOTSA: the inlined direction/normal parallel test. The absolute cosine is
// compared with the source threshold; an unordered comparison is parallel.
// FUNCTION: SONIC 0x795770 LinePlaneParallel
bool line_plane_parallel(const NinjaVector &direction, const NinjaVector &normal,
                         fidelity::Context &arithmetic) {
    using fidelity::ExactFloat;
    const auto zz = ExactFloat(arithmetic, normal.z) * direction.z;
    const auto yy = ExactFloat(arithmetic, normal.y) * direction.y;
    const auto zy = zz + yy;
    const auto xx = ExactFloat(arithmetic, direction.x) * normal.x;
    const auto dot = zy + xx;
    const auto normal_square = ExactFloat(arithmetic, normal.x) * normal.x +
                               ExactFloat(arithmetic, normal.y) * normal.y +
                               ExactFloat(arithmetic, normal.z) * normal.z;
    const auto direction_square = ExactFloat(arithmetic, direction.x) * direction.x +
                                  ExactFloat(arithmetic, direction.y) * direction.y +
                                  ExactFloat(arithmetic, direction.z) * direction.z;
    const auto direction_length = ExactFloat::retained(
        arithmetic, signed_sqrt_extended(direction_square.rounded(), arithmetic));
    const auto normal_length = ExactFloat::retained(
        arithmetic, signed_sqrt_extended(normal_square.rounded(), arithmetic));
    const auto ratio =
        ExactFloat(arithmetic, dot.rounded()) / (direction_length * normal_length.rounded()).rounded();
    const auto absolute = ratio.is_negative() ? -ratio : ratio;
    const auto comparison = absolute.compare(kLinePlaneParallelCosine);
    return comparison == X87Comparison::less || comparison == X87Comparison::unordered;
}
// NOTSA: the position half of BigDirectAhead's mode 1..3 tails. Each of the
// two position objects is transformed by the updated first/second yaw and
// pitch, normalized, then projected onto its fixed plane.
// FUNCTION: SONIC 0x48ca50 BigDirectAheadPositions
void apply_direct_ahead_positions(DirectAheadWork &work, DirectAheadCalls &calls) {
    auto &arithmetic = calls.arithmetic();
    auto &primitives = calls.matrix_primitives();
    const auto solve = [&](std::int32_t z_angle, std::int32_t y_angle,
                           const std::array<float, 3> &saved, const NinjaVector &normal,
                           character_pack::ResourceId object) {
        NinjaMatrix matrix = primitives.unit_matrix();
        if (z_angle != 0)
            primitives.rotate_z(matrix, z_angle, arithmetic);
        if (y_angle != 0)
            primitives.rotate_y(matrix, y_angle, arithmetic);
        const NinjaVector input{saved[0], saved[1], saved[2]};
        NinjaVector direction{};
        if (!primitives.calculate_vector(matrix, input, direction, arithmetic))
            throw sonic::Unavailable("native_big_direct_ahead_vector");
        (void)normalize_vector_extended(direction, {0.0f, 1.0f}, arithmetic);
        if (line_plane_parallel(direction, normal, arithmetic))
            return;
        NinjaVector projected{};
        (void)project_point_onto_plane(NinjaVector{0.0f, 0.0f, 0.0f}, input, normal, &projected,
                                       kPlaneDistanceScale, arithmetic);
        auto &position = calls.object_position(object);
        position[0] = projected.x;
        position[1] = projected.y;
        position[2] = projected.z;
    };
    solve(work.state.first_pitch, work.state.first_yaw, work.saved_positions[0],
          NinjaVector{kFirstNormalX, kFirstNormalY, kFirstNormalZ}, work.objects[1]);
    solve(work.state.second_pitch, work.state.second_yaw, work.saved_positions[1],
          NinjaVector{kSecondNormalX, kFirstNormalY, kSecondNormalZ}, work.objects[2]);
}
DirectAheadWork &direct_ahead_work(const TaskHandle &task) {
    const auto work =
        task ? std::static_pointer_cast<DirectAheadWork>(task->auxiliary_native_work)
             : nullptr;
    if (!work || !work->calls)
        throw sonic::Unavailable("native_big_direct_ahead_work");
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
        initialize_sensors(work, calls);
        // The destructor restores the saved angle and position triples.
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
        apply_direct_ahead_positions(work, calls);
        break;
    case 2:
        // The camera-relative branch reads the player collision-info centre
        // and the camera pose; the preview never has a player task.
        throw sonic::Unavailable("native_big_direct_ahead_camera_branch");
    case 3:
        // The event-driven branch reads eventwk; the preview never has one.
        throw sonic::Unavailable("native_big_direct_ahead_event_branch");
    default:
        // Source CheckThingButThenDeleteObject: defer deletion to the next tick.
        (void)scheduler.free_task(task);
        break;
    }
}

void restore_direct_ahead_angles(TaskScheduler &, const TaskHandle &task) {
    auto &work = direct_ahead_work(task);
    auto &calls = *work.calls;
    calls.object_angles(work.objects[0]) = work.state.saved_angles[0];
    calls.object_position(work.objects[2]) = work.saved_positions[1];
    calls.object_position(work.objects[1]) = work.saved_positions[0];
}

// NOTSA: the recovered BigDisplay body. The view check gates the whole draw;
// the edit-mode and event branches stay named seams.
void display(Context &context, const TaskHandle &object) {
    const auto player = player_for_motion(context, object->motion_work);
    const auto primary_work = object->primary_work;
    auto task = primary(context, primary_work);
    if (!check_view(context, task))
        return;
    set_z_compare(context, kDisplayZCompare);
    select_palette(context, kDisplayPalette);
    save_attributes(context);
    on_attributes(context, 0, kIgnoreAmbient);
    const auto animation = animation_mode(context, player) == kGeneratedAnimationMode
                               ? current_animation(context, player)
                               : requested_animation(context, player);
    if ((wait_timer(context) & kDisplayGate) == 0)
        draw_body(context, task, primary_work, player, animation);
    load_attributes(context);
    select_palette(context, 0);
    reset_z_compare(context);
    // The source draws the paused shadow inside BigDisplay as well as in the
    // common tail; both calls are observable and stay in order.
    if (paused(context))
        character_shadow(context, task, player);
}

void run(Context &context, const TaskHandle &object) {
    const auto motion = object->motion_work;
    auto player = player_for_motion(context, motion);
    const auto primary_work = object->primary_work;
    auto task = primary(context, primary_work);
    enter(context, task, primary_work, motion, player);
    if (static_cast<Mode>(task.mode) != Mode::Kill)
        update_action_state(context, task, motion, player);
    consume_flags(context, object, player);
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
        // The source mode dispatch sends MD_BIG_PLON straight to the shared
        // common tail, so it has no ground-sequence body of its own.
        break;
    default:
        unrecovered_mode(context, task.mode);
    }
    common_tail(context, object, task, primary_work, motion, player);
}

// Big's three mode-zero children. Child A is the shared face effect; child B
// swaps object 27's model through the BIG_MODELS rows while the player task
// exists and deforms the rod chain; the HUD task installs its draw callback on
// the first tick.
namespace {
constexpr unsigned kEffectSiblingRow = 26;
constexpr unsigned kEffectOriginalRow = 27;
constexpr unsigned kEffectMorphedRow = 28;
constexpr unsigned kEffectMotionRow = 0;

// BigChildTaskB's chain literals, in source order. The 0.2 appears twice: the
// vertical-speed dead zone and the speed-to-angle scale.
constexpr float kRodDeadZone = 0.2f;
constexpr float kRodDamping = 0.98f;
constexpr float kRodAngleScale = 0.2f;
constexpr float kRodAngleUnits = 4096.0f;
// The two clamp flags the source stores in ang_spd.z before rounding it by
// 0x200 steps for njCos.
constexpr std::int32_t kRodSwingUp = 0x8000;
constexpr std::int32_t kRodAngleBias = 0x1000;
constexpr std::int32_t kRodAngleMask = 0xfe00;
// The inline rod deformation regions, tested on each source vertex's Z.
constexpr float kRodFullLimitNegative = -8.0f;
constexpr float kRodFullLimitPositive = 8.0f;
constexpr float kRodHalfLimitNegative = -4.0f;
constexpr float kRodHalfLimitPositive = 4.0f;
constexpr float kRodPivot = 4.0f;

ChildSwapWork &child_work(const TaskHandle &task) {
    const auto work = task ? std::static_pointer_cast<ChildSwapWork>(
                                 task->auxiliary_native_work)
                           : nullptr;
    if (!work || !work->calls)
        throw sonic::Unavailable("native_big_child_work");
    return *work;
}
void restore_child_model(const TaskHandle &task) {
    auto &work = child_work(task);
    work.calls->set_object_model(work.object, work.original_model);
}
HudWork &hud_work(const TaskHandle &task) {
    const auto work = task ? std::static_pointer_cast<HudWork>(task->auxiliary_native_work)
                           : nullptr;
    if (!work || !work->calls)
        throw sonic::Unavailable("native_big_hud_work");
    return *work;
}
float rod_word_float(const std::uint32_t *words, std::size_t index) {
    float value;
    std::memcpy(&value, &words[index], sizeof(value));
    return value;
}
void rod_store_float(std::uint32_t *words, std::size_t index, float value) {
    std::memcpy(&words[index], &value, sizeof(value));
}
} // namespace

ChildRodSwingResult advance_rod_swing(ChildRodMotion &motion, float player_vertical_speed,
                                      ChildRodTrig &trig, fidelity::Context &arithmetic) {
    // The source loads |spd.y|, compares it with the player's spd.y and stores
    // the player speed with the up flag when smaller. Otherwise it compares the
    // negated absolute value: a strictly greater result stores the down flag.
    const fidelity::ExactFloat absolute(
        arithmetic, fidelity::absolute_float(motion.vertical_speed));
    if (absolute.compare(player_vertical_speed) == X87Comparison::less) {
        motion.vertical_speed = player_vertical_speed;
        motion.swing_angle = kRodSwingUp;
    } else {
        if ((-absolute).compare(player_vertical_speed) == X87Comparison::greater) {
            motion.vertical_speed = player_vertical_speed;
            motion.swing_angle = 0;
        }
    }
    // Dead zone: at or beyond plus/minus 0.2 the speed decays by 0.98, values
    // inside snap to zero. The source reloads the stored float for each test.
    const auto upper =
        fidelity::ExactFloat(arithmetic, motion.vertical_speed).compare(kRodDeadZone);
    bool decay = upper == X87Comparison::greater || upper == X87Comparison::equal;
    if (!decay) {
        const auto lower =
            fidelity::ExactFloat(arithmetic, motion.vertical_speed).compare(-kRodDeadZone);
        decay = lower == X87Comparison::less || lower == X87Comparison::equal;
        if (!decay)
            motion.vertical_speed = 0.0f;
    }
    if (decay)
        motion.vertical_speed =
            (fidelity::ExactFloat(arithmetic, motion.vertical_speed) * kRodDamping).rounded();
    // The swing flag advances by 0x1000 and is masked to 0x200 steps before
    // njCos. The rod angle is spd.y * 0.2 * cos * 4096, truncated.
    motion.swing_angle = static_cast<std::int32_t>(
        (static_cast<std::uint32_t>(motion.swing_angle) + kRodAngleBias) &
        static_cast<std::uint32_t>(kRodAngleMask));
    const auto cosine = trig.cosine(motion.swing_angle);
    auto angle = (fidelity::ExactFloat(arithmetic, motion.vertical_speed) * kRodAngleScale) *
                 fidelity::ExactFloat::retained(arithmetic, cosine);
    angle = angle * kRodAngleUnits;
    ChildRodSwingResult result;
    result.vertical_speed = motion.vertical_speed;
    result.swing_angle = motion.swing_angle;
    result.rod_angle =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(angle.truncated_integer()));
    return result;
}

ChildRodFailure deform_rod_vertices(const ChildRodGeometry &geometry, std::int32_t angle,
                                    NinjaMatrixPrimitives &matrices,
                                    fidelity::Context &arithmetic) {
    const std::size_t count = geometry.source_count;
    // The source trusts the imported layouts; the native boundary refuses a
    // missing array or a destination that cannot hold every source vertex.
    if (!geometry.source_points || !geometry.destination_points ||
        geometry.destination_count < count)
        return ChildRodFailure::geometry;
    // Four independent source matrices, built every tick before the loop: the
    // unit matrix rotated about X by the full, half, negated and negated-half
    // rod angle. The negated angles use the source's 16-bit negation widths.
    NinjaMatrix full = matrices.unit_matrix();
    if (angle != 0)
        matrices.rotate_x(full, static_cast<std::uint16_t>(angle), arithmetic);
    NinjaMatrix half = matrices.unit_matrix();
    const auto half_angle = angle >> 1;
    if (half_angle != 0)
        matrices.rotate_x(half, static_cast<std::uint16_t>(half_angle), arithmetic);
    NinjaMatrix negative_full = matrices.unit_matrix();
    if (angle != 0)
        matrices.rotate_x(negative_full,
                          static_cast<std::uint16_t>(ninja_wrapped_negation(angle)), arithmetic);
    NinjaMatrix negative_half = matrices.unit_matrix();
    const auto negative_angle = static_cast<std::int32_t>(0U - static_cast<std::uint32_t>(angle));
    const auto negative_half_angle = negative_angle >> 1;
    if (negative_half_angle != 0)
        matrices.rotate_x(negative_half, static_cast<std::uint16_t>(negative_half_angle),
                          arithmetic);
    for (std::size_t index = 0; index < count; ++index) {
        const std::size_t at = index * 3;
        const float x = rod_word_float(geometry.source_points, at);
        const float y = rod_word_float(geometry.source_points, at + 1);
        const float z = rod_word_float(geometry.source_points, at + 2);
        // The four Z regions are tested in source order. NaNs compare false in
        // every test, matching the source's unordered branches, which skip.
        const NinjaMatrix *matrix = nullptr;
        if (z < kRodFullLimitNegative)
            matrix = &full;
        else if (z > kRodFullLimitPositive)
            matrix = &negative_full;
        else if (z < kRodHalfLimitNegative)
            matrix = &half;
        else if (z > kRodHalfLimitPositive)
            matrix = &negative_half;
        else
            continue;
        const NinjaVector input{
            x, (fidelity::ExactFloat(arithmetic, y) + kRodPivot).rounded(), z};
        NinjaVector output{};
        if (!matrices.calculate_vector(*matrix, input, output, arithmetic))
            return ChildRodFailure::transform;
        rod_store_float(geometry.destination_points, at, output.x);
        rod_store_float(geometry.destination_points, at + 1,
                        (fidelity::ExactFloat(arithmetic, output.y) - kRodPivot).rounded());
        rod_store_float(geometry.destination_points, at + 2, output.z);
    }
    return ChildRodFailure::none;
}

void child_a_task(TaskScheduler &scheduler, const TaskHandle &task) {
    character_initialization_effect::initialize(scheduler, task, kEffectSiblingRow,
                                                kEffectOriginalRow, kEffectMorphedRow,
                                                kEffectMotionRow);
}

void child_b_task(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &work = child_work(task);
    const auto calls = work.calls;
    const auto object = work.object;
    const auto swapped_model = work.swapped_model;
    auto view = player_initialization::bind_primary_view(task);
    switch (view.mode) {
    case 0:
        view.mode = 1;
        task->destructor = child_b_destruct;
        break;
    case 1: {
        // The source frees the task when playertwp[player] is null, setting
        // mode two and returning before the chain or the common model store.
        if (!calls->player_present(view.player_index)) {
            view.mode = 2;
            return;
        }
        const auto result =
            advance_rod_swing(work.motion, calls->player_vertical_speed(view.player_index),
                              calls->rod_trig(), calls->arithmetic());
        view.rotation[2] = result.rod_angle;
        calls->deform_rod(result.rod_angle);
        break;
    }
    default:
        // Source CheckThingButThenDeleteObject defers deletion one tick.
        (void)scheduler.free_task(task);
        break;
    }
    // The source common tail writes BIG_MODELS row 1 into object 27's model.
    calls->set_object_model(object, swapped_model);
}

void child_b_destruct(TaskScheduler &, const TaskHandle &task) { restore_child_model(task); }

void hud_main(TaskScheduler &scheduler, const TaskHandle &task) {
    auto view = player_initialization::bind_primary_view(task);
    switch (view.mode) {
    case 0:
        view.mode = 1;
        task->display = hud_draw;
        break;
    case 1:
        hud_draw(scheduler, task);
        break;
    default:
        break;
    }
}

HudDrawOutcome hud_draw_guards(const HudGuardState &state) {
    // BigHud_DrawWeightAndLife's early returns, in source order: no HUD on the
    // Twinkle Circuit board, on a missed frame, while HideHud is negative, or
    // in the fishing mode while an event/mission-clear status is active.
    if (state.twinkle_circuit)
        return HudDrawOutcome::inactive;
    if (state.missed_frames != 0)
        return HudDrawOutcome::inactive;
    if (state.hide_hud < 0)
        return HudDrawOutcome::inactive;
    if (state.global_mode == 10 && state.mission_clear)
        return HudDrawOutcome::inactive;
    return HudDrawOutcome::draw;
}

void hud_draw(TaskScheduler &, const TaskHandle &task) {
    auto &work = hud_work(task);
    if (hud_draw_guards(work.calls->guards()) == HudDrawOutcome::inactive)
        return;
    work.calls->draw_weight_and_life();
}
} // namespace sadx::big_selection
