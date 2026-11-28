#include "player/big_selection_core.hpp"

namespace sadx::big_selection {
namespace {
constexpr std::uint8_t kBig = 7;
constexpr std::uint16_t kFollowFloorReference = 32;
constexpr std::uint16_t kOnCollision = 2;
enum class Mode : std::uint8_t { // MD_BIG, New.h names
    Initialize = 0, // MD_BIG_INIT
    Stand = 1, // MD_BIG_STND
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
    setup_for_player(context, motion, index);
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
                if (!check_damage(context, motion)) {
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
        if (stand_check_a(context, motion) || stand_check_b(context) ||
            stand_check_c(context, motion) || stand_check_d(context, motion) ||
            stand_check_e(context, motion) || stand_check_f(context, motion))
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
} // namespace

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
    default:
        unrecovered_mode(context, task.mode);
    }
    common_tail(context, object, task, primary_work, motion, player);
}
} // namespace sadx::big_selection
