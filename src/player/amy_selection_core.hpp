#pragma once

#include "cpu/fidelity_float.hpp"
#include "engine/character_pack.hpp"
#include "math/ninja_math.hpp"
#include "player/amy_child_trails.hpp"
#include "player/player_initialization.hpp"

#include <cstdint>
#include <memory>

namespace sadx::amy_selection {
struct Context;
using Player = player_initialization::PlayerHandle;
using Primary = player_initialization::PrimaryView;
enum class Axis { X, Y, Z };

// NOTSA: per-player free fields mode zero clears and the display prefix reads.
struct ExtraView {
    float &display_target, &display_current;
    std::uint8_t &byte_80, &byte_81, &byte_82;
};

// NOTSA: per-consumption bindings into existing native owners. Missing native
// facts fail here. Captured work handles preserve aliases if callees republish.
ExtraView extra(Context &, const Player &);
Primary primary(Context &, const TaskWorkHandle &);
Player player_for_motion(Context &, const TaskWorkHandle &);
TaskWorkHandle player_allocation(Context &, const Player &);
std::uint16_t &requested_animation(Context &, const Player &);
std::uint16_t &current_animation(Context &, const Player &);
std::uint16_t &equipment(Context &, const Player &);
// NOTSA: the source item word at playerwk+6, distinct from the +0x10 status flag.
std::uint16_t &item_word(Context &, const Player &);
// NOTSA: the source task wait timer at taskwk+6.
std::uint16_t &wait_timer(Context &);
bool has_held_task(Context &, const Player &);
bool has_collision(Context &, const TaskWorkHandle &);
std::uint32_t &collision_attributes(Context &, const TaskWorkHandle &, unsigned record);
float &collision_first_extent(Context &, const TaskWorkHandle &);
std::int32_t floor_angle(Context &, const TaskWorkHandle &, unsigned axis);
float vertical_speed(Context &, const TaskWorkHandle &);
float player_radius(Context &, const Player &);
TaskCallback display_callback(Context &);
TaskCallback destructor_callback(Context &);
fidelity::ExactFloat exact(Context &, float);
// NOTSA: CheckEditMode binding borrows the native owners or calls the reference.
std::int32_t check_edit_mode(Context &);
// NOTSA: native stage owner consumed by the Chao branch and the stage seams.
std::int16_t stage(Context &);
// NOTSA: delegates to the existing canonical PInitialize; no second initializer.
void initialize_player(Context &, std::int32_t index, const TaskHandle &);
// NOTSA: bind imported complete table and native weld resources at source stores.
void bind_animation_table(Context &, const Player &);
void bind_weld_table(Context &, const Player &);
// NOTSA: native binding to canonical collision_component::initialize.
void initialize_collision(Context &, const TaskHandle &, unsigned records, std::uint8_t id);
// NOTSA: native binding to canonical regular_textures::load_character.
void load_character_textures(Context &, std::uint8_t character);
// NOTSA: native binding to canonical collision_component::calculate_range.
void calculate_collision_range(Context &, Primary);
// NOTSA: native binding to canonical collision_component::enter_list.
void enter_collision_list(Context &, Primary);
// NOTSA: native binding calls the shared native::run_underwater product owner.
void underwater(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PSetMotion owner.
void set_motion(Context &, const Player &);
// NOTSA: native/reference binding to the canonical PJoinVertexes owner.
void join_vertices(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native binding calls character_shadow::update.
void character_shadow(Context &, Primary, const Player &);
// NOTSA: common-tail sibling selection from AMY_OBJECTS rows 36..38.
void update_tail_objects(Context &, const Player &);
// NOTSA: native/reference binding to the canonical PGetRotation owner.
void get_rotation(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PGetAcceleration owner.
void get_acceleration(Context &, Primary, const TaskWorkHandle &, const Player &);
// Source seam owned by the Big core's identical PGetSpeed declaration.
void get_speed(Context &, Primary, const TaskWorkHandle &, const Player &);
// Source seam owned by the Big core's identical PSetPosition declaration.
std::int32_t set_position(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PResetPosition owner.
void reset_position(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: the MD_AMY_FALL body's PResetAngle, PResetAccelerationAir and
// PGetAccelerationAir leaves. PResetAngle and PGetAccelerationAir reuse their
// canonical owners; the conditional air-reset names its positive-island seam.
void reset_angle(Context &, Primary, const TaskWorkHandle &, const Player &);
std::int32_t reset_acceleration_air(Context &, Primary, const TaskWorkHandle &, const Player &);
void get_acceleration_air(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: marks an unrecovered source mode body; must fail loudly.
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t mode);

// The reached entry prefix, mode zero, mode one and common tail are recovered
// in the core; these callees stay named seams until their bodies land.
// FUNCTION: SONIC 0x488880 AmyUpdateActionState
void update_action_state(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x4842c0 AmyChaoSetup
void chao_setup(Context &, const TaskWorkHandle &motion, const Player &, std::uint8_t index);
// STUB: SONIC 0x484f40 AmyCheckDamage
bool check_damage(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// STUB: SONIC 0x4856a0 AmyHurtReaction
void hurt_reaction(Context &, Primary, const Player &);
// Source seam owned by the Big core's identical DamegeRingScatter declaration.
void scatter_rings(Context &, std::uint8_t index);
// The stand chain stops at the first nonzero transition. Its preview-zero
// branches are recovered where an existing native owner proves them; the
// transition bodies stay seams.
// FUNCTION: SONIC 0x487810 AmyCheckNextAction
bool check_next_action(Context &, Primary, const Player &, const TaskWorkHandle &motion);
// STUB: SONIC 0x485730 AmyCheckFall
bool check_fall(Context &, Primary, const Player &, const TaskWorkHandle &motion);
// STUB: SONIC 0x4858e0 AmyCheckDropOff
bool check_drop_off(Context &, Primary, const Player &);
// STUB: SONIC 0x485870 AmyCheckDrtk
bool check_drtk(Context &, Primary, const Player &);
// STUB: SONIC 0x487640 AmyCheckJump
bool check_jump(Context &, Primary, const Player &);
// STUB: SONIC 0x485380 AmyCheckGrab
bool check_grab(Context &, Primary, const Player &, const TaskWorkHandle &motion);
// STUB: SONIC 0x485040 AmyCheckHandle
bool check_handle(Context &, Primary, const Player &, const TaskWorkHandle &motion);
// STUB: SONIC 0x4850c0 AmyCheckBalance
bool check_balance(Context &, Primary, const Player &);
// STUB: SONIC 0x485800 AmyCheckHat
bool check_hat(Context &, Primary, const Player &);
// NOTSA: native/reference bindings to the canonical stage pickup/action owners.
bool stage_pickup(Context &, Primary, const TaskWorkHandle &motion, const Player &);
bool stage_action(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// NOTSA: native/reference binding to the canonical GetAnalog input gate.
bool analog_input(Context &, Primary);
// NOTSA: horizontal source motion speed consumed by the stand-to-walk gate.
float horizontal_speed(Context &, const TaskWorkHandle &motion);
// FUNCTION: SONIC 0x488820 AmySetupForPlayer
void setup_for_player(Context &, std::uint8_t index);
// STUB: SONIC 0x4c6820 FUN_004c6820
void initialize_auxiliary_a(Context &);
// STUB: SONIC 0x4b3d90 FUN_004b3d90
void initialize_auxiliary_b(Context &);
// STUB: SONIC 0x486a40 FUN_00486a40
void initialize_auxiliary_c(Context &);
// STUB: SONIC 0x4c5610 FUN_004c5610
void initialize_auxiliary_d(Context &);
// STUB: SONIC 0x486ca0 FUN_00486ca0
void initialize_auxiliary_e(Context &);
// STUB: SONIC 0x484520 AmyStandTail
void stand_tail(Context &, const TaskWorkHandle &);
// STUB: SONIC 0x4843e0 FUN_004843e0
void post_display(Context &, const TaskWorkHandle &);
// STUB: SONIC 0x488390 AmyUpdateHeldTask
void update_held_task(Context &, const TaskWorkHandle &);
// STUB: SONIC 0x488640 FUN_00488640
void post_shadow(Context &);
// STUB: SONIC 0x4c56c0 FUN_004c56c0
void finish_frame(Context &);
// NOTSA: display-prefix and body bindings to the canonical renderer owners.
void set_z_compare(Context &, std::uint32_t);
void reset_z_compare(Context &);
std::int32_t event_cancel(Context &);
std::uint16_t animation_mode(Context &, const Player &);
float animation_frame(Context &, const Player &);
float player_height(Context &, const Player &);
bool has_event_action(Context &, const TaskWorkHandle &);
character_pack::ObjectResource &tail_sibling(Context &);
character_pack::ObjectResource &tail_sibling_child(Context &);
void select_palette(Context &, std::int32_t);
void select_body_textures(Context &);
void save_control(Context &);
void set_control(Context &, std::uint32_t);
void restore_control(Context &);
void set_white_material(Context &);
void restore_material(Context &);
void push_current_frame(Context &);
void push_unit_frame(Context &);
void pop_frame(Context &);
void rotate(Context &, Axis axis, std::int32_t angle);
NinjaVector calculate_vector(Context &, const NinjaVector &);
void translate(Context &, const NinjaVector &);
void scale(Context &, const NinjaVector &);
void store_collision_center(Context &, const TaskWorkHandle &, const NinjaVector &);
void draw_action(Context &, const Player &, std::uint16_t animation, float frame);
// NOTSA: generated-action display path awaiting a native owner.
void draw_generated_action(Context &, const Player &, float frame);
// STUB: SONIC 0x4187d0 DrawEventModel awaiting recovery
[[noreturn]] void draw_event_model(Context &);
// STUB: SONIC 0x486cd0 AmyDrawSpecialBody special modes awaiting recovery
bool special_body(Context &, std::uint8_t mode);
bool paused(Context &);
void draw_character_shadow(Context &, const Player &, const TaskHandle &);

// FUNCTION: SONIC 0x487260 AmyDisplay
void display(Context &, const TaskHandle &);
// STUB: SONIC 0x484360 AmyDestruct
void destroy(Context &, const TaskHandle &);
TaskHandle create_child_task(Context &, unsigned kind, std::int32_t level, std::uint8_t index);

// NOTSA: the three Amy mode-zero children. Child A installs the shared face
// effect; children B and C swap one imported object's model while the
// requested action is bound to the player's root object. The binding stores
// the player index byte into each created child's primary work.
struct ChildPlayer {
    bool present = false;
    std::uint16_t requested_action = 0; // playerwk +0x124
};
struct ChildCalls {
    virtual ~ChildCalls() = default;
    virtual ChildPlayer player(std::uint8_t index) = 0;
    // The object bound to the source PL_ACTION row (actptr->object).
    virtual character_pack::ResourceId action_object(std::uint16_t action) = 0;
    virtual character_pack::ResourceId root_object() = 0;
    virtual void set_object_model(character_pack::ResourceId object,
                                  character_pack::ResourceId model) = 0;
    // NOTSA: ChildTaskB reads playermwp +0x04 and the shared njCos owner.
    virtual NinjaVector motion_speed(std::uint8_t index) = 0;
    virtual float cosine(std::int32_t angle) = 0;
    virtual fidelity::Context &arithmetic() = 0;
    // NOTSA: the two mesh-trail bodies; the binding borrows the live geometry,
    // the player animation matrices and the Ninja primitives.
    virtual void deform_trail_b(std::uint8_t index, character_pack::ResourceId source,
                                character_pack::ResourceId destination,
                                std::int32_t angle) = 0;
    virtual void update_trail_c(std::uint8_t index, character_pack::ResourceId source,
                                character_pack::ResourceId destination) = 0;
};
struct ChildSwapWork {
    character_pack::ResourceId object = 0;
    character_pack::ResourceId swapped_model = 0;
    character_pack::ResourceId original_model = 0;
    std::shared_ptr<ChildCalls> calls;
    amy_trails::ChildBState trail_b{};
};
// FUNCTION: SONIC 0x4867c0 AmyChildTaskA
void child_a_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x485c50 AmyChildTaskB
void child_b_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x485c30 AmyChildTaskBDestruct
void child_b_destruct(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x485f40 AmyChildTaskC
void child_c_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x485f20 AmyChildTaskCDestruct
void child_c_destruct(TaskScheduler &, const TaskHandle &);

// NOTSA: the source's zeroed 0x88-byte direct-ahead motion work. The first
// 0x58 bytes are the sensor state; the object identities and saved angle
// triples are the separately imported owners.
struct DirectAheadState {
    std::int32_t target_yaw = 0;          // +0x00
    std::int32_t target_pitch = 0;        // +0x04
    std::int32_t yaw = 0;                 // +0x08
    std::int32_t pitch = 0;               // +0x0c
    std::int32_t second_target_yaw = 0;   // +0x10
    std::int32_t second_target_pitch = 0; // +0x14
    std::int32_t first_yaw = 0;           // +0x18
    std::int32_t first_pitch = 0;         // +0x1c
    std::int32_t second_yaw = 0;          // +0x20
    std::int32_t second_pitch = 0;        // +0x24
    std::int32_t yaw_max = 0;             // +0x28
    std::int32_t yaw_min = 0;             // +0x2c
    std::int32_t pitch_max = 0;           // +0x30
    std::int32_t pitch_min = 0;           // +0x34
    std::int32_t first_yaw_max = 0;       // +0x38
    std::int32_t first_yaw_min = 0;       // +0x3c
    std::int32_t spare_max = 0;           // +0x40
    std::int32_t spare_min = 0;           // +0x44
    std::int32_t second_yaw_max = 0;      // +0x48
    std::int32_t second_yaw_min = 0;      // +0x4c
    std::int32_t shared_pitch_max = 0;    // +0x50
    std::int32_t shared_pitch_min = 0;    // +0x54
    std::array<std::array<std::int32_t, 3>, 3> saved_angles{}; // +0x64, +0x70, +0x7c
};
// NOTSA: live player facts the sensor callback reads; absent means the source
// playertwp entry is null.
struct DirectAheadPlayer {
    bool present = false;
    std::int32_t facing_y = 0; // taskwk +0x18
    std::int32_t aim_y = 0;    // motionwk +0x20
};
struct DirectAheadCalls {
    virtual ~DirectAheadCalls() = default;
    virtual DirectAheadPlayer player(std::uint8_t index) = 0;
    virtual std::uint8_t event_flag(std::uint8_t index) = 0;
    virtual std::array<std::int32_t, 3> &object_angles(character_pack::ResourceId) = 0;
};
struct DirectAheadWork {
    TaskWorkHandle allocation;
    std::array<character_pack::ResourceId, 3> objects{};
    DirectAheadState state{};
    std::shared_ptr<DirectAheadCalls> calls;
};
// FUNCTION: SONIC 0x486410 AmyDirectAhead
void direct_ahead_task(TaskScheduler &, const TaskHandle &);
// NOTSA: same source function as sonic_model::restore_direct_ahead_angles.
void restore_direct_ahead_angles(TaskScheduler &, const TaskHandle &);

// STUB: SONIC 0x48abf0 AmyRose mode 0, mode 1 and common tail recovered; other modes unresolved
void run(Context &, const TaskHandle &);
} // namespace sadx::amy_selection
