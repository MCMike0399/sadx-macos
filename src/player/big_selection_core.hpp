#pragma once

#include "cpu/fidelity_float.hpp"
#include "engine/character_pack.hpp"
#include "engine/ninja_matrix.hpp"
#include "player/player_initialization.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace sadx::big_selection {
struct Context;
using Player = player_initialization::PlayerHandle;
using Primary = player_initialization::PrimaryView;

struct State {
    // GLOBAL: SONIC 0x3c524e8 Sakana_Num size=4
    std::int32_t fish_count = 0;
    // GLOBAL: SONIC 0x3c524ec Big_Fish_Flag size=2
    std::int16_t fish_flag = 0;
    // GLOBAL: SONIC 0x3c52500 Big_Lure_Ptr size=4
    TaskHandle lure_task;
    // GLOBAL: SONIC 0x3c52518 Big_Stg12_Flag size=4
    std::int32_t stage12_flag = 0;
    // The source float mode 0 writes (1.5 in event mode, else 5.5). Its
    // consumers are unrecovered, so no annotated owner is claimed yet.
    float display_scale = 0;
};

// NOTSA: borrowed Sonic/Big publications, never a second current-player owner.
struct CurrentView {
    TaskWorkHandle &primary, &player;
};
// NOTSA: per-consumption bindings into existing native owners. Missing native
// facts fail here. Captured work handles preserve aliases if callees republish.
State &state(Context &);
CurrentView current(Context &);
Primary primary(Context &, const TaskWorkHandle &);
Player player_for_motion(Context &, const TaskWorkHandle &);
TaskWorkHandle player_allocation(Context &, const Player &);
std::uint16_t &requested_animation(Context &, const Player &);
std::uint16_t &current_animation(Context &, const Player &);
std::uint16_t &previous_animation(Context &, const Player &);
std::uint16_t &player_flags(Context &, const Player &);
std::uint16_t &equipment(Context &, const Player &);
std::uint16_t &item_word(Context &, const Player &);
std::uint32_t &free_flags(Context &, const Player &);
TaskHandle &lure_handle(Context &, const Player &);
std::uint16_t &idle_timer(Context &, const Player &);
bool has_collision(Context &, const TaskWorkHandle &);
std::uint8_t &collision_damage(Context &, const TaskWorkHandle &, unsigned record);
std::uint32_t &collision_attributes(Context &, const TaskWorkHandle &, unsigned record);
float &collision_first_extent(Context &, const TaskWorkHandle &);
std::int32_t floor_angle(Context &, const TaskWorkHandle &, unsigned axis);
bool has_held_task(Context &, const Player &);
float vertical_speed(Context &, const TaskWorkHandle &);
float player_radius(Context &, const Player &);
TaskCallback display_callback(Context &);
TaskCallback destructor_callback(Context &);
fidelity::ExactFloat exact(Context &, float);
std::int32_t game_mode(Context &);
std::int16_t stage(Context &);
std::uint16_t act(Context &);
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
// NOTSA: marks an unrecovered source mode body; must fail loudly.
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t mode);

// The reached entry and stand paths of BigUpdateActionState are recovered in
// the core; the checker transition bodies and the fall mode body stay named
// seams until their own evidence lands.
// FUNCTION: SONIC 0x48d1f0 BigCheckDamage
bool check_damage(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// STUB: SONIC 0x48c550 BigHurtReaction
void hurt_reaction(Context &, const TaskWorkHandle &);
// STUB: SONIC 0x4506f0 DamegeRingScatter
void scatter_rings(Context &, std::uint8_t index);
// FUNCTION: SONIC 0x48d400 BigCheckNextAction
bool check_next_action(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// FUNCTION: SONIC 0x48c190 BigCheckWaterEntry
bool check_water_entry(Context &, Primary, const Player &);
// FUNCTION: SONIC 0x48db90 BigCheckFall
bool check_fall(Context &, Primary, const Player &);
// FUNCTION: SONIC 0x48d2a0 BigCheckJump
bool check_jump(Context &, Primary, const Player &);
// FUNCTION: SONIC 0x48c1c0 BigCheckGrab
bool check_grab(Context &, Primary, const Player &);
// FUNCTION: SONIC 0x48d380 BigCheckAttack
bool check_attack(Context &, Primary, const Player &);
// NOTSA: BigTheCat's mode-eight body, shared by the fall modes (4, 8, 23). It
// runs PResetAngle, the conditional PResetAccelerationAir / PGetAccelerationAir
// pair, PGetSpeed, PSetPosition and PResetPosition in source order. The air
// acceleration and reset bodies stay named seams.
void fall_mode(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// NOTSA: native/reference bindings to the canonical stage pickup/action owners.
bool stage_pickup(Context &, Primary, const TaskWorkHandle &, const Player &);
bool stage_action(Context &, Primary, const Player &);
// STUB: SONIC 0x48b690 BigChaoSetup
void chao_setup(Context &, const TaskWorkHandle &, std::uint8_t index);
// NOTSA: native/reference binding to the canonical analog input gate.
bool analog_input(Context &, Primary);
float analog_magnitude(Context &);
float contact_depth(Context &, const Player &);
float &slide_threshold(Context &, const Player &);
std::uint16_t &wait_timer(Context &);
// STUB: SONIC 0x470330 BigCreateFlagTask
TaskHandle create_flag_task(Context &, const TaskHandle &);
// FUNCTION: SONIC 0x4909a0 BigSetupForPlayer
void setup_for_player(Context &, std::uint8_t index);
// NOTSA: native/reference binding to the canonical PGetRotation owner.
void get_rotation(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PGetAcceleration owner.
void get_acceleration(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PGetSpeed owner.
void get_speed(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PSetPosition owner.
std::int32_t set_position(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PResetPosition owner.
void reset_position(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PResetAngle owner.
void reset_angle(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x44bd70 PResetAccelerationAir
std::int32_t reset_acceleration_air(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PGetAccelerationAir owner.
void get_acceleration_air(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference binding to the canonical PSetMotion owner.
void set_motion(Context &, const Player &);
// NOTSA: native/reference binding to the canonical PJoinVertexes owner.
void join_vertices(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x48b790 BigUpdateRod
void update_rod(Context &, const TaskWorkHandle &);
// The reached BigDisplay body is recovered in the core; the renderer and
// resource leaves stay named seams.
// NOTSA: native/reference binding to the canonical dsCheckViewV owner.
bool check_view(Context &, Primary);
enum class Axis { X, Y, Z };
// NOTSA: display-prefix and body bindings to the canonical renderer owners.
void set_z_compare(Context &, std::uint32_t mode);
void reset_z_compare(Context &);
void select_palette(Context &, std::int32_t value);
void save_attributes(Context &);
void on_attributes(Context &, std::uint32_t mask, std::uint32_t attributes);
void load_attributes(Context &);
void save_control(Context &);
void set_control(Context &, std::uint32_t value);
void load_control(Context &);
void push_current_frame(Context &);
void translate_to_collision_center(Context &, const TaskWorkHandle &);
void rotate(Context &, Axis, std::uint16_t angle);
void scale(Context &, const NinjaVector &);
void pop_frame(Context &);
void select_body_textures(Context &);
void set_white_material(Context &);
void reset_material(Context &);
std::uint16_t animation_mode(Context &, const Player &);
float animation_frame(Context &, const Player &);
bool has_event_action(Context &, const TaskWorkHandle &);
// NOTSA: Big's display keeps its own event-model seam; the recovered body is
// event_model::draw_event_model, not yet wired to this actor.
[[noreturn]] void draw_event_model(Context &);
// NOTSA: Big's MD_BIG_EDIT branch, which the source also gates on a controller
// support word, draws the action object without animation. Unrecovered.
[[noreturn]] void draw_edit_object(Context &, std::uint16_t animation);
void draw_action(Context &, const Player &, std::uint16_t animation, float frame);
bool paused(Context &);
// NOTSA: the source exec and display callbacks share this recovered body.
void display(Context &, const TaskHandle &);
// STUB: SONIC 0x48b730 BigDestruct
void destroy(Context &, const TaskHandle &);
// STUB: SONIC 0x48e000 BigUpdateHeldTask
void update_held_task(Context &, const TaskWorkHandle &);
// NOTSA: native binding calls character_shadow::update.
void character_shadow(Context &, Primary, const Player &);
// STUB: SONIC 0x48ba80 BigStandTail
void stand_tail(Context &, const TaskWorkHandle &);
// NOTSA: borrowed mutable scene object rows for the equipment tail swaps.
character_pack::ObjectResource &equipment_object(Context &, unsigned table_index);
character_pack::ResourceId equipment_identity(Context &, unsigned table_index);
character_pack::ResourceId equipment_model(Context &, unsigned table_index);
float &morph_amount(Context &, const Player &);
// STUB: SONIC 0x48c0c0 BigCheckMorph
bool check_morph(Context &, const TaskWorkHandle &);
// NOTSA: Big's check-morph path; the shared blend is face_morph::big_morph_vertices.
void morph_vertices(Context &, unsigned target, float amount);
TaskHandle create_child_task(Context &, unsigned kind, std::int32_t level, std::uint8_t index);

// NOTSA: the child's zeroed 64-byte motion allocation (created with flags 3).
// BigChildTaskB mode one reads and writes only spd.y and ang_spd.z; the rest
// stays zero. The model swap itself owns no motion state.
struct ChildRodMotion {
    std::array<std::uint8_t, 8> reserved_00{};
    float vertical_speed = 0;                   // motionwk spd.y
    std::array<std::uint8_t, 36> reserved_0c{};
    std::int32_t swing_angle = 0;               // motionwk ang_spd.z
    std::array<std::uint8_t, 12> reserved_34{};
};
static_assert(sizeof(ChildRodMotion) == 64);
static_assert(offsetof(ChildRodMotion, vertical_speed) == 8);
static_assert(offsetof(ChildRodMotion, swing_angle) == 48);
// NOTSA: the source njCos callee. Its binary32 argument is masked by the
// caller and its x87 register result feeds the next multiply without a store.
struct ChildRodTrig {
    virtual ~ChildRodTrig() = default;
    virtual X87Value cosine(std::int32_t angle) = 0;
};
// NOTSA: Big's mode-zero children. Child A installs the shared face effect;
// child B swaps object 27's model while the player task exists and deforms the
// rod chain each tick; the HUD task only installs its draw callback on its
// first tick. The binding stores the player index byte into each created
// child's primary work.
struct ChildCalls {
    virtual ~ChildCalls() = default;
    virtual bool player_present(std::uint8_t index) = 0;
    virtual void set_object_model(character_pack::ResourceId object,
                                  character_pack::ResourceId model) = 0;
    // playermwp[index] spd.y, the clamp target of the rod chain.
    virtual float player_vertical_speed(std::uint8_t index) = 0;
    virtual ChildRodTrig &rod_trig() = 0;
    virtual fidelity::Context &arithmetic() = 0;
    // The inline model-1 chain deformation of BIG_MODELS row 1.
    virtual void deform_rod(std::int32_t angle) = 0;
};
struct ChildSwapWork {
    character_pack::ResourceId object = 0;
    character_pack::ResourceId swapped_model = 0;
    character_pack::ResourceId original_model = 0;
    ChildRodMotion motion{};
    std::shared_ptr<ChildCalls> calls;
};

// NOTSA: BigChildTaskB mode one's arithmetic core. The vertical-speed clamp,
// the 0.2 dead zone with 0.98 damping, the ±0x8000 swing flag rounded to
// 0x200 steps, njCos and the 0.2 * 4096 rod angle stay in source order.
struct ChildRodSwingResult {
    float vertical_speed = 0;
    std::int32_t swing_angle = 0;
    std::int32_t rod_angle = 0;
};
ChildRodSwingResult advance_rod_swing(ChildRodMotion &, float player_vertical_speed,
                                      ChildRodTrig &, fidelity::Context &);
// NOTSA: one imported rod model's mutable point words, three binary32 words
// each. The chain copies BIG_MODELS row 0 into row 1, rotating each vertex by
// the matrix its Z region selects around the Y = 4 pivot.
struct ChildRodGeometry {
    std::uint32_t *source_points = nullptr;
    std::size_t source_count = 0;
    std::uint32_t *destination_points = nullptr;
    std::size_t destination_count = 0;
};
enum class ChildRodFailure { none, geometry, transform };
ChildRodFailure deform_rod_vertices(const ChildRodGeometry &, std::int32_t angle,
                                    NinjaMatrixPrimitives &, fidelity::Context &);
// FUNCTION: SONIC 0x48c6a0 BigChildTaskA
void child_a_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x48c720 BigChildTaskB
void child_b_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x48c700 BigChildTaskBDestruct
void child_b_destruct(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x470090 BigHud_Main
void hud_main(TaskScheduler &, const TaskHandle &);
// NOTSA: the guard prefix BigHud_DrawWeightAndLife reads before any sprite
// submission. Zero missed frames, a non-negative HideHud, and no Twinkle
// Circuit or mission-clear gate are required to reach the drawing body.
struct HudGuardState {
    std::int32_t missed_frames = 0;   // MissedFrames (loop_count)
    std::int8_t hide_hud = 0;         // HideHud
    std::int32_t global_mode = 0;     // ulGlobalMode
    bool twinkle_circuit = false;     // IsTwinkleCircuit
    bool mission_clear = false;       // GetMiClearStatus
};
enum class HudDrawOutcome { inactive, draw };
HudDrawOutcome hud_draw_guards(const HudGuardState &);
struct HudCalls {
    virtual ~HudCalls() = default;
    virtual HudGuardState guards() = 0;
    // Unreached in the CharacterSelect preview; the standard ring/timer/lives
    // sprites and the weight gauge are a separate HUD recovery.
    virtual void draw_weight_and_life() = 0;
};
struct HudWork {
    std::shared_ptr<HudCalls> calls;
};
// FUNCTION: SONIC 0x46fb00 BigHud_DrawWeightAndLife
void hud_draw(TaskScheduler &, const TaskHandle &);
// STUB: SONIC 0x471ed0 FishingHud_Load
TaskHandle create_lure_task(Context &, const TaskHandle &);
// NOTSA: the stage-19 texture branch loads texlist_big directly instead of
// the regular character textures.
void load_big_pvm_textures(Context &);

// NOTSA: the source's zeroed 0x88-byte direct-ahead motion work. The first
// 0x58 bytes are the sensor state; objects 0's angle triple and objects 1/2's
// position triples are the separately imported owners.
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
    // +0x64, object 0's saved angle triple.
    std::array<std::array<std::int32_t, 3>, 1> saved_angles{};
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
    virtual std::array<float, 3> &object_position(character_pack::ResourceId) = 0;
    virtual NinjaMatrixPrimitives &matrix_primitives() = 0;
    virtual fidelity::Context &arithmetic() = 0;
};
struct DirectAheadWork {
    TaskWorkHandle allocation;
    std::array<character_pack::ResourceId, 3> objects{};
    DirectAheadState state{};
    // Objects 1 and 2 are position-controlled; their saved triples are the
    // source work words at +0x70 and +0x7c.
    std::array<std::array<float, 3>, 2> saved_positions{};
    std::shared_ptr<DirectAheadCalls> calls;
};
// FUNCTION: SONIC 0x48e2e0 BigDirectAhead
void direct_ahead_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x48c9f0 RestoreDirectAheadObjects
void restore_direct_ahead_angles(TaskScheduler &, const TaskHandle &);

// STUB: SONIC 0x490a00 BigTheCat modes 0, 1, 8 and 14 and the common tail recovered; other modes unresolved
void run(Context &, const TaskHandle &);
} // namespace sadx::big_selection
