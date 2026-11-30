#pragma once

#include "cpu/fidelity_float.hpp"
#include "engine/character_pack.hpp"
#include "player/player_initialization.hpp"
#include "player/player_join_vertices.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace sadx::knuckles_selection {
struct Context;
using Player = player_initialization::PlayerHandle;
using Primary = player_initialization::PrimaryView;
enum class Axis { X, Y, Z };

// The upgrade tail points eight source globals at one of the two hand-index
// arrays. No native consumer reads them yet, so the selected array is one
// typed fact instead of invented pointer storage.
enum class HandIndexSet : std::uint8_t {
    Hand,      // Knuckles_HandIndices
    ShovelClaw // Knuckles_ShovelClawIndices
};

// The contiguous source block is a reference point followed by seven
// distance-scaled levels. Mode zero clears only the point; the frame helper
// rewrites all ten words. The readers of the levels are unrecovered.
struct PositionReference {
    float x = 0, y = 0, z = 0;
    std::array<float, 7> levels = {};
};

struct State {
    // The tail clears this source word every frame; its readers are unrecovered,
    // so no annotated owner is claimed yet.
    std::int32_t tail_word = 0;
    // The post-dispatch store marks the current mode active; its readers are
    // unrecovered, so no annotated owner is claimed yet.
    std::int32_t action_active = 0;
    // GLOBAL: SONIC 0x3c52bdc KnucklesPositionReference size=40
    PositionReference position_reference;
    // The source stores the selected array through eight pointer globals; the
    // readers are unrecovered, so no annotated owner is claimed yet.
    HandIndexSet hand_index_set = HandIndexSet::Hand;
};

// NOTSA: KnucklesDirectAhead's 136-byte work block. The three imported
// KNUCKLES_OBJECTS rows occupy the source pointer words and the saved
// rotations follow them. Offsets are the source operands.
struct DirectAheadWorkState {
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
    std::int32_t spare_max = 0;           // +0x40 source stores; no recovered reader
    std::int32_t spare_min = 0;           // +0x44
    std::int32_t second_yaw_max = 0;      // +0x48
    std::int32_t second_yaw_min = 0;      // +0x4c
    std::int32_t shared_pitch_max = 0;    // +0x50
    std::int32_t shared_pitch_min = 0;    // +0x54
    std::array<character_pack::ResourceId, 3> objects{}; // +0x58, +0x5c, +0x60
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
    // eventwk +0x04, read only when a live player already has a nonzero mode.
    virtual std::uint8_t event_flag(std::uint8_t index) = 0;
    virtual std::array<std::int32_t, 3> &object_angles(character_pack::ResourceId) = 0;
    // NOTSA: the camera and event branches read owners the preview does not have.
    [[noreturn]] virtual void unrecovered(std::uint8_t mode) = 0;
};

struct CollisionTaskWork {
    TaskWorkHandle allocation;
    DirectAheadWorkState state{};
    std::shared_ptr<DirectAheadCalls> calls;
};

// FUNCTION: SONIC 0x475260 KnucklesDirectAhead
void collision_task(TaskScheduler &, const TaskHandle &);
// NOTSA: KnucklesDirectAhead installs the shared source
// RestoreDirectAheadAngles destructor; the Sonic declaration owns that entry.
void restore_direct_ahead_angles(TaskScheduler &, const TaskHandle &);

// NOTSA: the maximum heat attack child only reads the player idle timer.
// Knuckles_IdleState owns the charging guards: the Fighting Gloves bit, the
// held attack button and Stand/Walk/Stop. The child itself has no action or
// equipment test, only the live-player check.
struct HeatAttackPlayer {
    bool present = false;
    NinjaVector aura_position{}; // playertwp[index]->cwp->info[0].center
};

struct HeatAttackCalls {
    virtual ~HeatAttackCalls() = default;
    virtual HeatAttackPlayer player(std::uint8_t index) = 0;
    virtual std::uint16_t &idle_timer(std::uint8_t index) = 0;
    virtual float sin(std::int32_t angle) = 0;
    // STUB: SONIC 0x4c1110 MaximumHeatAttack_ParticlesDisplay
    virtual void particles_display(float alpha) = 0;
    // STUB: SONIC 0x4c1330 MaximumHeatAttack_AuraDisplay
    virtual void aura_display(const NinjaVector &position, float alpha) = 0;
};

// NOTSA: the child's source state is taskwk+0x03 (the per-tick phase byte) and
// taskwk+0x10 (a pointer to the player's idle timer). The typed work owns the
// phase; the timer is borrowed live through HeatAttackCalls.
struct HeatAttackTaskWork {
    std::uint8_t phase = 0; // source taskwk +0x03
    std::shared_ptr<HeatAttackCalls> calls;
};

// FUNCTION: SONIC 0x474070 InitKnucklesMaximumHeatAttack
void heat_attack_initialize(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x473fe0 KnucklesMaximumHeatAttack_Main
void heat_attack_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x475660 Knuckles_ChildTaskA
void initialize_child_a(TaskScheduler &, const TaskHandle &);

// NOTSA: Knuckles_ChildTaskB's zeroed 64-byte task motion work (image 3).
// Its exec reads and writes only the spring displacement at +0x08 and the
// phase accumulator at +0x30, the same roles Tails_Jiggle_Main uses.
struct ChildBWorkState {
    std::array<std::uint8_t, 8> reserved_00{};  // +0x00..+0x07
    float vertical_speed = 0;                   // +0x08 motionwk spd.y
    std::array<std::uint8_t, 36> reserved_0c{}; // +0x0c..+0x2f
    std::int32_t phase = 0;                     // +0x30 accumulated njCos angle
    std::array<std::uint8_t, 12> reserved_34{}; // +0x34..+0x3f
};
static_assert(sizeof(ChildBWorkState) == 64);
static_assert(offsetof(ChildBWorkState, vertical_speed) == 8);
static_assert(offsetof(ChildBWorkState, phase) == 48);
// NOTSA: playermwp +0x04, the player speed the spring magnitude reads.
struct ChildBSpeed {
    float x = 0, y = 0, z = 0;
};
// NOTSA: the source njCos callee; the caller records the phase it consumed.
struct ChildBTrig {
    virtual ~ChildBTrig() = default;
    virtual float cosine(std::int32_t angle) = 0;
};
struct ChildBResult {
    std::int32_t angle = 0;
    float vertical_speed = 0;
    std::int32_t phase = 0;
};
// NOTSA: the source compares the current action's root object with
// KNUCKLES_OBJECTS rows 0 and 1 to choose the vertex source model; any other
// object returns before the mode switch and the model swap.
enum class ChildBSource { none, first, second };
struct ChildBPlayer {
    bool present = false;
    ChildBSpeed speed{};
    ChildBSource source = ChildBSource::none;
};
// NOTSA: the per-point matrix selector. The source tests y against 0.2, then
// the original x against -2.0, then |z| against 2.0, in that order. A point
// outside all three ranges keeps its prior destination words.
enum class ChildBRegion { none, full_angle, half_angle, quarter_angle };
ChildBRegion child_b_region(float x, float y, float z, fidelity::Context &);
// NOTSA: Knuckles_ChildTaskB's arithmetic core: vertical-speed clamp, spring
// dead zone, phase advance and the tail rotation angle.
ChildBResult advance_child_b(ChildBWorkState &, const ChildBSpeed &, ChildBTrig &,
                             fidelity::Context &);
// NOTSA: callees and resource steps of Knuckles_ChildTaskB. The model swap and
// the inline vertex deformation borrow the live imported scene.
struct ChildBCalls {
    virtual ~ChildBCalls() = default;
    virtual ChildBPlayer player(std::uint8_t index) = 0;
    // NOTSA: the source's inline tail vertex deformation loop.
    virtual void deform(ChildBSource source, std::int32_t angle) = 0;
    virtual void set_models_deformed() = 0;
    virtual void set_models_original() = 0;
    virtual ChildBTrig &trig() = 0;
    virtual fidelity::Context &arithmetic() = 0;
};
struct ChildBTaskWork {
    ChildBWorkState state{};
    std::shared_ptr<ChildBCalls> calls;
};
// FUNCTION: SONIC 0x473ce0 Knuckles_ChildTaskB
void child_b_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x473cb0 KnucklesChildTaskBDestruct
void child_b_destruct(TaskScheduler &, const TaskHandle &);

// NOTSA: per-consumption bindings into existing native owners. Missing native
// facts fail here. Captured work handles preserve aliases if callees republish.
State &state(Context &);
Primary primary(Context &, const TaskWorkHandle &);
Player player_for_motion(Context &, const TaskWorkHandle &);
TaskWorkHandle player_allocation(Context &, const Player &);
std::uint16_t &requested_animation(Context &, const Player &);
std::uint16_t &current_animation(Context &, const Player &);
std::uint16_t &idle_timer(Context &, const Player &);
std::uint16_t &equipment(Context &, const Player &);
// NOTSA: borrowed mutable scene object rows for the equipment table.
character_pack::ObjectResource &equipment_object(Context &, unsigned table_index);
character_pack::ResourceId equipment_model(Context &, unsigned table_index);
std::uint16_t &task_timer(Context &, Primary);
// NOTSA: the source item word at playerwk+6, distinct from the +0x10 status flag.
std::uint16_t &item_word(Context &, const Player &);
// NOTSA: the source task wait timer at taskwk+6.
std::uint16_t &wait_timer(Context &);
// NOTSA: the source player status word at playerwk+0x10 consumed by the dig gate.
std::uint16_t &player_flags(Context &, const Player &);
std::uint32_t held_buttons(Context &, std::uint8_t player_index);
std::uint32_t attack_buttons(Context &);
float &speed_x(Context &, const Player &);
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
std::int32_t game_mode(Context &);
std::int16_t stage(Context &);
std::int16_t act(Context &);
std::int32_t check_edit_mode(Context &);
// NOTSA: the shared EV_CheckCansel leaf declared by the Gamma core.
std::int32_t event_cancel(Context &);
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
// NOTSA: the MD_KNUCK_FALL body's PResetAngle, PResetAccelerationAir and
// PGetAccelerationAir leaves. PResetAngle and PGetAccelerationAir reuse their
// canonical owners; the conditional air-reset names its positive-island seam.
void reset_angle(Context &, Primary, const TaskWorkHandle &, const Player &);
std::int32_t reset_acceleration_air(Context &, Primary, const TaskWorkHandle &, const Player &);
void get_acceleration_air(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: the reached display prefix checks the view through the shared owner.
bool check_view(Context &, Primary, float radius);
// NOTSA: marks an unrecovered source mode body; must fail loudly.
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t mode);

// The reached entry prefix, mode zero, mode one, the idle state and common tail
// are recovered in the core; the remaining callees stay named seams until their
// bodies land.
// FUNCTION: SONIC 0x472010 Knuckles_IdleState
void update_idle_state(Context &, Primary, const Player &);
// STUB: SONIC 0x437bf0 CameraSetEventCamera
void set_event_camera(Context &, std::int16_t mode, std::int8_t adjust_type);
// The source dsPlay_oneshot is owned by game/sound_effects.hpp; this binding
// seam still fails loudly.
void play_one_shot(Context &, std::int32_t tone, std::int32_t id, std::int32_t priority,
                   std::int32_t volume_offset);
// STUB: SONIC 0x423e20 dsPlay_iloop
void play_loop(Context &, std::int32_t tone, std::int32_t id, std::int32_t priority,
               std::int32_t volume_offset);
// STUB: SONIC 0x424240 dsStop_id
void stop_id(Context &);
// STUB: SONIC 0x4c2260 CameraStartIdleEffect camera task setup remains open
void start_idle_camera_effect(Context &);
// STUB: SONIC 0x4c14e0 CameraResetIdleEffect camera counter reset remains open
void reset_idle_camera_effect(Context &);
// STUB: SONIC 0x4c2210 CameraStartHeldEffect held-path camera task remains open
void start_held_camera_effect(Context &);
// The reached prefix of Knuckles_Act1: the Chao branch, the damage gate,
// MD_KNUCK_STND's transition chain, the fall next-action prefix and the
// MD_KNUCK_PLON next-action re-check. The chain's first nonzero result stops the
// frame; every later mode body and every transition callee stays a named seam.
// FUNCTION: SONIC 0x478020 Knuckles_Act1
void update_action_state(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x471f70 KnucklesChaoSetup
void chao_setup(Context &, const TaskWorkHandle &motion, const Player &, std::uint8_t index);
// FUNCTION: SONIC 0x4735b0 KnucklesCheckDamage
bool check_damage(Context &, Primary, const Player &);
// Source seam owned by the Sonic core's identical drop_held declaration.
void hurt_reaction(Context &, const TaskWorkHandle &motion);
// Source seam owned by the Big core's identical DamegeRingScatter declaration.
void scatter_rings(Context &, std::uint8_t index);
// The stand chain stops at the first nonzero transition. Only the checkers
// whose preview branch a source guard proves stay zero; transition bodies are
// missing() seams.
// FUNCTION: SONIC 0x476970 KnucklesCheckNextAction
bool check_next_action(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// FUNCTION: SONIC 0x473b90 KnucklesCheckFall
bool check_fall(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// FUNCTION: SONIC 0x474d30 KnucklesCheckDig
bool check_dig(Context &, const TaskWorkHandle &motion, const Player &);
// FUNCTION: SONIC 0x476830 KnucklesCheckJump
bool check_jump(Context &, Primary, const Player &);
// FUNCTION: SONIC 0x4737e0 KnucklesCheckGrab
bool check_grab(Context &, Primary, const TaskWorkHandle &motion);
// FUNCTION: SONIC 0x473c50 KnucklesCheckAttack
bool check_attack(Context &, Primary);
// NOTSA: native/reference bindings to the canonical stage pickup/action owners.
bool stage_pickup(Context &, Primary, const TaskWorkHandle &motion, const Player &);
bool stage_action(Context &, Primary, const TaskWorkHandle &motion, const Player &,
                  std::uint32_t argument);
// NOTSA: native/reference binding to the canonical GetAnalog input gate.
bool analog_input(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// FUNCTION: SONIC 0x477d30 Knuckles_AuxiliaryTask
void initialize_auxiliary(Context &, std::uint8_t index);
// The equipment tail rewrites KNUCKLES_OBJECTS rows 58..73 from the
// KNUCKLES_MODELS list selected by the Fighting Gloves and Shovel Claw bits,
// then records the hand-index set. Other equipment values do nothing.
// FUNCTION: SONIC 0x4726a0 Knuckles_Upgrades
void update_upgrades(Context &, const Player &);
// STUB: SONIC 0x472d60 Knuckles_Something_A
void stand_tail(Context &, const TaskWorkHandle &);
// STUB: SONIC 0x477700 Knuckles_HeldObject
void update_held_task(Context &, const TaskWorkHandle &);
// STUB: SONIC 0x474ba0 Knuckles_CollisionShape
void update_collision_shape(Context &, Primary, const Player &);
// FUNCTION: SONIC 0x474f80 Knuckles_PositionReference
void update_reference_position(Context &, Primary);
// FUNCTION: SONIC 0x4751b0 IsInDeathZone_
bool is_in_death_zone(Context &, Primary);
// STUB: SONIC 0x4419c0 GetPlayerPosition
void other_player_position(Context &, std::uint8_t player, std::int8_t frame, NinjaVector &);
// The view check, z compare, display counter, ordinary body, action submit,
// trailing draw and paused shadow are recovered. The KILL/CART orientations and
// the event/generated action branches keep named seams.
// FUNCTION: SONIC 0x4721b0 KnucklesDisplay
void display(Context &, const TaskHandle &);
// NOTSA: per-consumption bindings into the existing renderer/animation owners.
void select_body_textures(Context &);
void select_palette(Context &, std::int32_t);
void save_control(Context &);
void set_control(Context &, std::uint32_t);
void set_white_material(Context &);
void push_current_frame(Context &);
void push_unit_frame(Context &);
void pop_frame(Context &);
void rotate(Context &, Axis, std::int32_t);
NinjaVector calculate_vector(Context &, const NinjaVector &);
void translate(Context &, const NinjaVector &);
void scale(Context &, const NinjaVector &);
void reset_material(Context &);
void restore_control(Context &);
void set_z_compare(Context &, std::uint32_t);
void reset_z_compare(Context &);
void store_collision_center(Context &, const TaskWorkHandle &, const NinjaVector &);
float player_height(Context &, const Player &);
std::int16_t animation_mode(Context &, const Player &);
float animation_frame(Context &, const Player &);
float animation_frame_count(Context &, const Player &, std::uint16_t animation);
std::uint16_t &display_counter(Context &, const Player &);
bool has_event_action(Context &, const TaskWorkHandle &);
bool paused(Context &);
// The source submits the imported action through ds_ActionClipNoScale. Rows
// without a loaded payload keep their explicit unavailable boundary.
void draw_table_action(Context &, const Player &, std::uint16_t animation, float frame);
// NOTSA: Knuckles' display keeps its own event-model seam; the recovered body
// is event_model::draw_event_model, not yet wired to this actor.
[[noreturn]] void draw_event_model(Context &);
// NOTSA: KnucklesDisplay's generated mtnmode-2 action remains unrecovered.
[[noreturn]] void draw_generated_action(Context &, const Player &, float frame);
// NOTSA: the dig modes' contact normal offset remains unrecovered; the
// preview stand path never reaches it.
[[noreturn]] void dig_offset(Context &, Primary, const Player &, NinjaVector &);
// NOTSA: the KILL action orientation remains unrecovered.
[[noreturn]] void kill_orientation(Context &, Primary, const Player &);
// NOTSA: the CART action orientation remains unrecovered.
[[noreturn]] void cart_orientation(Context &, Primary, const Player &);
// NOTSA: DrawCharacterShadow's paused submit shared with CharacterShadow.
void draw_character_shadow(Context &, Primary, const Player &);
// No Ghidra procedure exists for this stop; the binding fails explicitly.
// STUB: SONIC 0x472180 KnucklesDestruct
void destroy(Context &, const TaskHandle &);
// NOTSA: child tasks Knuckles creates in mode 0 keep their source callbacks as
// seams until those callbacks are recovered. The binding stores the player
// index byte into each created child's primary work, as the source does.
TaskHandle create_child_task(Context &, unsigned kind, std::int32_t level, std::uint8_t index);
// STUB: SONIC 0x476440 EmeraldRadarHud_Load_Load
TaskHandle create_radar_task(Context &);

// STUB: SONIC 0x47a770 KnucklesTheEchidna modes 0, 1 and 16 recovered; other modes unresolved
void run(Context &, const TaskHandle &);
} // namespace sadx::knuckles_selection
