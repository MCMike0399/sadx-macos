#pragma once

#include "cpu/fidelity_float.hpp"
#include "engine/character_pack.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/player_initialization.hpp"
#include "player/player_join_vertices.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace sadx {
class NinjaMatrixPrimitives;
}

namespace sadx::miles_selection {
struct Context;
using Player = player_initialization::PlayerHandle;
using Primary = player_initialization::PrimaryView;
enum class Axis { X, Y, Z };

// NOTSA: MilesDisplay's fade pair shares the playerwk free-work slots with
// AmyDisplay. The producer of the pair is the display itself.
struct ExtraView {
    float &display_target, &display_current;
};
// NOTSA: the tails interpolation reads the display fade pair it shares with Amy.
ExtraView extra(Context &, const Player &);

struct State {
    // GLOBAL: SONIC 0x3c49c58 MILES_OBJECTS_31_Sibling size=4
    character_pack::ResourceId object_31_sibling = 0;
    // GLOBAL: SONIC 0x3c49ce8 MILES_OBJECTS_28_Sibling size=4
    character_pack::ResourceId object_28_sibling = 0;
    // GLOBAL: SONIC 0x3c49cf0 MILES_OBJECTS_51_Sibling size=4
    character_pack::ResourceId object_51_sibling = 0;
    // GLOBAL: SONIC 0x3c49cec MILES_OBJECTS_48_Sibling size=4
    character_pack::ResourceId object_48_sibling = 0;
    // GLOBAL: SONIC 0x3c49ce4 TailsMorphCounterThing size=4
    std::int32_t tail_morph_counter = 0;
};

// NOTSA: per-consumption bindings into existing native owners. Missing native
// facts fail here. Captured work handles preserve aliases if callees republish.
State &state(Context &);
Primary primary(Context &, const TaskWorkHandle &);
Player player_for_motion(Context &, const TaskWorkHandle &);
TaskWorkHandle player_allocation(Context &, const Player &);
std::uint16_t &requested_animation(Context &, const Player &);
std::uint16_t &current_animation(Context &, const Player &);
// NOTSA: the source playerwk animation mode and current frame.
std::uint16_t animation_mode(Context &, const Player &);
float animation_frame(Context &, const Player &);
// NOTSA: the fade-driven pair advances the animation mode to the generated action.
void set_animation_mode(Context &, const Player &, std::uint16_t mode);
std::uint16_t &equipment(Context &, const Player &);
std::uint16_t &idle_timer(Context &, const Player &);
bool has_held_task(Context &, const Player &);
bool has_collision(Context &, const TaskWorkHandle &);
std::uint32_t &collision_attributes(Context &, const TaskWorkHandle &, unsigned record);
float &collision_first_extent(Context &, const TaskWorkHandle &);
std::int32_t floor_angle(Context &, const TaskWorkHandle &, unsigned axis);
float vertical_speed(Context &, const TaskWorkHandle &);
float player_radius(Context &, const Player &);
// NOTSA: the display body center uses the player height parameter.
float player_height(Context &, const Player &);
TaskCallback display_callback(Context &);
TaskCallback destructor_callback(Context &);
fidelity::ExactFloat exact(Context &, float);
std::int32_t game_mode(Context &);
// NOTSA: the high byte of the task counter owns the tail's collision gate.
bool collision_range_skipped(Context &, Primary);
// NOTSA: delegates to the existing canonical PInitialize; no second initializer.
void initialize_player(Context &, std::int32_t index, const TaskHandle &);
// NOTSA: bind imported complete table and native weld resources at source stores.
void bind_animation_table(Context &, const Player &);
void bind_weld_table(Context &, const Player &);
// NOTSA: native binding to canonical collision_component::initialize.
void initialize_collision(Context &, const TaskHandle &, unsigned records, std::uint8_t id);
// NOTSA: native binding to canonical regular_textures::load_character.
void load_character_textures(Context &, std::uint8_t character);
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
// NOTSA: borrowed mutable scene object rows for the Miles tail swaps.
character_pack::ObjectResource &tail_object(Context &, unsigned table_index);
character_pack::ResourceId sibling_object(Context &, unsigned table_index);
character_pack::ResourceId tail_model(Context &, unsigned table_index);
// NOTSA: the tails interpolation rotates MILES_OBJECTS rows 14/15 and, on the
// fade-driven branch, rows 16/17.
character_pack::ObjectResource &interpolation_object(Context &, unsigned table_index);
// NOTSA: the fade tail rewrites the model word of MILES_OBJECTS rows 12/13.
character_pack::ObjectResource &fade_object(Context &, unsigned table_index);
// NOTSA: the fade-driven branch rotates MILES_OBJECTS rows 16/17.
character_pack::ObjectResource &fade_branch_object(Context &, unsigned table_index);
// NOTSA: the fade tail morphs imported MILES_MODELS rows 7..13.
character_pack::ResourceId morph_model(Context &, unsigned table_index);
// NOTSA: the source sets and clears one constant-attribute bit around the draws.
std::uint32_t constant_attribute_mask(Context &);
std::uint32_t constant_attributes(Context &);
void set_constant_attributes(Context &, std::uint32_t and_mask, std::uint32_t or_mask);
character_pack::ObjectResource &scene_object(Context &, character_pack::ResourceId);
PlayerJoinTable &weld_table(Context &);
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
// NOTSA: native/reference binding to the canonical PResetAngle owner.
void reset_angle(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: PResetAccelerationAir's reached zero guard; the positive-island body
// stays a named seam.
std::int32_t reset_acceleration_air(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: PGetAccelerationAir through the shared air-acceleration owner.
void get_acceleration_air(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: the reached display prefix checks the view through the shared owner.
bool check_view(Context &, Primary, float radius);
// NOTSA: marks an unrecovered source mode body; must fail loudly.
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t mode);

// NOTSA: per-consumption renderer bindings for MilesDisplay. They borrow the
// existing Display, imported texture catalog and scene owners.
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
void rotate(Context &, Axis, std::uint16_t);
NinjaVector calculate_vector(Context &, const NinjaVector &);
void translate(Context &, const NinjaVector &);
void scale(Context &, const NinjaVector &);
void store_collision_center(Context &, const TaskWorkHandle &, const NinjaVector &);
// NOTSA: the source display timer and free-work reset gates.
std::uint16_t task_timer_flags(Context &);
void reset_display_scale(Context &, const Player &);
bool display_tail_skipped(Context &);
void finish_display(Context &, const Player &);
[[noreturn]] void missing_display_shadow(Context &);
bool has_event_action(Context &, const TaskWorkHandle &);
// NOTSA: MilesDisplay's event and generated-action branches still fail at
// their source seams; the table action below is the recovered submit.
[[noreturn]] void draw_event_model(Context &);
[[noreturn]] void draw_generated_action(Context &, const Player &, float frame);
void draw_action(Context &, const Player &, std::uint16_t animation, float frame);
// NOTSA: the source tails interpolation over the imported MILES_OBJECTS rows
// 14/15 and the fade-driven rows 16/17, drawn through the shared two-step loop.
void display_tails(Context &, const Player &);
// NOTSA: the fade-driven draw. The recovered body is the shared model_morph owner.
void display_fade(Context &, const Player &);
// NOTSA: the fade tail: advance the shape-key counter, morph the two
// MILES_MODELS side tails, then apply the post-fade object angles.
void display_tail(Context &, const Player &);
// NOTSA: the frame morph, meshset refresh and vertex-normal callees are the
// shared engine/model_morph owner; these forward to it. The post-fade tail uses
// the shared MorphPoints (also called by Sonic_MorphStretchyFeet).
void morph_tail_vertices(Context &, character_pack::ResourceId destination,
                         character_pack::ResourceId source, std::int32_t frame, float weight);
void refresh_morphed_model(Context &, character_pack::ResourceId model);
void calculate_vertex_normals(Context &, character_pack::ResourceId model);
void morph_points(Context &, character_pack::ResourceId first, character_pack::ResourceId second,
                  character_pack::ResourceId destination, float factor);
// NOTSA: the timer-driven animation override body is not on the preview path.
[[noreturn]] void missing_display_timer_animation(Context &, Primary);
bool paused(Context &);

// The reached entry prefix, mode zero, mode one and common tail are recovered
// in the core; these callees stay named seams until their bodies land.
// FUNCTION: SONIC 0x45e5d0 Tails_Act1
void update_action_state(Context &, Primary, const TaskWorkHandle &, const Player &);
// The source passes MilesChaoSetup's returned garden value to the per-player
// store; the store remains part of this seam until its body lands.
// STUB: SONIC 0x459b50 FUN_00459b50
void chao_setup(Context &, const TaskWorkHandle &, const Player &, std::uint8_t index);
// STUB: SONIC 0x45bf10 FUN_0045bf10
bool check_damage(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x45aa80 FUN_0045aa80
void hurt_reaction(Context &, Primary, const Player &);
// Source seam owned by the Big core's identical DamegeRingScatter declaration.
void scatter_rings(Context &, std::uint8_t index);
// The stand chain stops at the first nonzero transition. Only the checkers whose
// preview branch a source guard proves stay zero; transition bodies are
// missing() seams.
// STUB: SONIC 0x45c100 FUN_0045c100
bool check_next_action(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x45ce30 FUN_0045ce30
bool check_fall(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x45bfe0 FUN_0045bfe0
bool check_jump(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: Tails_Act1 case 10's remainder below the three checkers: the forward
// speed gate around PCheckBreak, the walk re-entry, and the shared fall tail
// helper. Unreached once the next-action sub-mode returns true.
[[noreturn]] void fall_continuation(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x45a9c0 FUN_0045a9c0
bool check_grab(Context &, Primary, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x45d6d0 FUN_0045d6d0
bool check_attack(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native/reference bindings to the canonical stage pickup/action owners.
bool stage_pickup(Context &, Primary, const TaskWorkHandle &, const Player &);
bool stage_action(Context &, Primary, const TaskWorkHandle &, const Player &,
                  std::uint32_t argument);
// NOTSA: native/reference binding to the canonical GetAnalog input gate.
bool analog_input(Context &, Primary);
// NOTSA: the slide gate reads the source contact normal and the player speed
// through the recovered njScalor owner.
float contact_depth(Context &, const Player &);
fidelity::ExactFloat speed_magnitude(Context &, const TaskWorkHandle &);
float slide_speed(Context &, const Player &);
// NOTSA: source playerwk item and wait word consumed by the damage gate.
std::uint16_t &item_word(Context &, const Player &);
std::uint16_t &wait_timer(Context &);
// NOTSA: native stage owner consumed by the Chao branch and stage seams.
std::int16_t stage(Context &);
// FUNCTION: SONIC 0x461450 MilesInitializeAuxiliaryA
void initialize_auxiliary_a(Context &, std::uint8_t index);
// FUNCTION: SONIC 0x4614b0 MilesInitializeAuxiliaryB
void initialize_auxiliary_b(Context &, std::uint8_t index);
// FUNCTION: SONIC 0x459bf0 FUN_00459bf0
void stand_tail(Context &, const TaskWorkHandle &);
// NOTSA: the source center update is recovered in the Sonic player owner; the
// Miles binding stays a named boundary until that path is wired.
void update_collision_center(Context &);
// STUB: SONIC 0x45d460 FUN_0045d460
void update_held_task(Context &, const TaskWorkHandle &);
// STUB: SONIC 0x45b6a0 FUN_0045b6a0
void update_collision_range(Context &, Primary);
// STUB: SONIC 0x41c530 SET_COLLI_RANGE
void set_collision_range(Context &, const TaskWorkHandle &, const Player &);
// STUB: SONIC 0x4345d0 SetDefaultNormalCameraMode
void set_default_normal_camera_mode(std::int32_t mode, std::int32_t adjust);
// FUNCTION: SONIC 0x460c40 MilesDisplay
void display(Context &, const TaskHandle &);
// STUB: SONIC 0x45bea0 MilesDestruct
void destroy(Context &, const TaskHandle &);
// NOTSA: child tasks Miles creates in mode 0 keep their source callbacks as
// seams until those callbacks are recovered. The binding stores the player
// index byte into each created child's primary work, as the source does.
TaskHandle create_child_task(Context &, unsigned kind, std::int32_t level, std::uint8_t index);

// STUB: SONIC 0x461700 MilesTalesPrower mode 0, mode 1, mode 10 and common tail recovered; other modes unresolved
void run(Context &, const TaskHandle &);

// NOTSA: both auxiliary children allocate the same 0x88 source work block. The
// three imported MILES_OBJECTS rows are the source pointer words at +0x58,
// +0x5c and +0x60; mode zero saves object zero's rotation and objects one and
// two's positions, and the shared destructor restores them.
struct AuxiliarySavedObjects {
    std::array<character_pack::ResourceId, 3> objects{}; // +0x58 source order
    std::array<std::int32_t, 3> root_rotation{};         // +0x64 object zero
    std::array<float, 3> first_position{};                // +0x70 object one
    std::array<float, 3> second_position{};               // +0x7c object two
};
struct AuxiliaryCalls;
// NOTSA: Miles work-type instance of the shared restore (annotation owner: big_selection_core.hpp).
void restore_auxiliary_objects(TaskScheduler &, const TaskHandle &);

// NOTSA: MilesAuxiliaryTaskA's sensor work, source offsets +0x00..+0x54.
struct AuxiliarySensorState {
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
};
struct AuxiliaryWorkBase {
    TaskWorkHandle allocation;
    AuxiliarySavedObjects saved{};
    std::shared_ptr<AuxiliaryCalls> calls;
};
struct AuxiliarySensorWork : AuxiliaryWorkBase {
    AuxiliarySensorState state{};
};

// NOTSA: MilesAuxiliaryTaskB's tail work, source offsets +0x10..+0x24.
struct AuxiliaryTailState {
    std::int32_t target_yaw = 0;    // +0x10
    std::int32_t target_pitch = 0;  // +0x14
    std::int32_t first_yaw = 0;     // +0x18
    std::int32_t root_pitch = 0;    // +0x1c, also object zero rotation two
    std::int32_t second_yaw = 0;    // +0x20
    std::int32_t shared_pitch = 0;  // +0x24
};
struct AuxiliaryTailWork : AuxiliaryWorkBase {
    AuxiliaryTailState state{};
};

// NOTSA: live player facts both callbacks read; absent means playertwp is null.
struct AuxiliaryPlayer {
    bool present = false;
    std::int32_t facing_y = 0;   // taskwk +0x18
    std::int32_t aim_y = 0;      // motionwk +0x20
    float vertical_speed = 0;    // motionwk +0x08
};

// NOTSA: per-consumption native bindings the auxiliary children need. Matrix,
// normalization and line-plane operations stay service calls into existing
// engine owners; the source order and constants stay in this module.
struct AuxiliaryCalls {
    virtual ~AuxiliaryCalls() = default;
    virtual AuxiliaryPlayer player(std::uint8_t index) = 0;
    // eventwk +0x04, read only when a live player already has a nonzero mode.
    virtual std::uint8_t event_flag(std::uint8_t index) = 0;
    virtual std::array<std::int32_t, 3> &rotation(character_pack::ResourceId) = 0;
    virtual std::array<float, 3> &position(character_pack::ResourceId) = 0;
    virtual void push_unit_matrix() = 0;
    virtual void set_unit_matrix() = 0;
    virtual void pop_matrix() = 0;
    virtual void rotate_z(std::int32_t angle) = 0;
    virtual void rotate_y(std::int32_t angle) = 0;
    virtual NinjaVector calculate_vector(const NinjaVector &) = 0;
    virtual fidelity::ExactFloat vector_length(const NinjaVector &) = 0;
    virtual void normalize(NinjaVector &) = 0;
    // NOTSA: the line/plane intersection the tail update calls (the source
    // helper that also performs the parallel test); not the standalone
    // LinePlaneParallel predicate.
    virtual NinjaVector line_plane_intersection(const NinjaVector &line_point,
                                                const NinjaVector &line_direction,
                                                const NinjaVector &plane_point,
                                                const NinjaVector &plane_normal) = 0;
    // The camera and event branches read owners the preview does not have.
    [[noreturn]] virtual void unrecovered(std::uint8_t mode) = 0;
};

// FUNCTION: SONIC 0x45dad0 MilesAuxiliaryTaskA
void auxiliary_a_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x45de20 MilesAuxiliaryTaskB
void auxiliary_b_task(TaskScheduler &, const TaskHandle &);

// NOTSA: the source's zeroed 64-byte task motion work allocated for the jiggle
// child (CreateElementalTask image 3). Tails_Jiggle_Main reads and writes the
// spring displacement at +0x08 and the phase accumulator at +0x30 only.
struct JiggleWorkState {
    std::array<std::uint8_t, 8> reserved_00{};  // +0x00..+0x07
    float vertical_speed = 0;                   // +0x08 motionwk spd.y
    std::array<std::uint8_t, 36> reserved_0c{}; // +0x0c..+0x2f
    std::int32_t phase = 0;                     // +0x30 accumulated njCos angle
    std::array<std::uint8_t, 12> reserved_34{}; // +0x34..+0x3f
};
static_assert(sizeof(JiggleWorkState) == 64);
static_assert(offsetof(JiggleWorkState, vertical_speed) == 8);
static_assert(offsetof(JiggleWorkState, phase) == 48);
// NOTSA: playermwp +0x04, the player's speed the spring magnitude reads.
struct JiggleSpeed {
    float x = 0, y = 0, z = 0;
};
// NOTSA: the source njCos callee; the oracle scripts it and records its angle.
struct JiggleTrig {
    virtual ~JiggleTrig() = default;
    virtual float cosine(std::int32_t angle) = 0;
};
struct JiggleCoreResult {
    std::int32_t angle = 0;
    float vertical_speed = 0;
    std::int32_t phase = 0;
    std::int32_t cosine_angle = 0;
};
// NOTSA: Tails_Jiggle_Main's arithmetic core: vertical-speed clamp, spring
// dead zone, phase advance and the tail rotation angle.
JiggleCoreResult advance_jiggle(JiggleWorkState &, const JiggleSpeed &, JiggleTrig &,
                                fidelity::Context &);
// NOTSA: the source compares the requested action's object with MILES_OBJECTS
// rows 0 and 1 to choose the vertex source model; any other object returns
// before the mode switch.
enum class JiggleSource { none, first, second };
struct JigglePlayer {
    bool present = false;
    JiggleSpeed speed{};
    JiggleSource source = JiggleSource::none;
};
// NOTSA: one imported tail model's mutable point words, three binary32 words
// each. Tails_Jiggle_Main walks the source points once and writes only the
// vertices its three regions select; unlike Sonic's quill block there is no
// normal pass and no point-to-normal cursor continuation.
struct JiggleTailGeometry {
    std::uint32_t *source_points = nullptr;
    std::size_t source_count = 0;
    std::uint32_t *destination_points = nullptr;
    std::size_t destination_count = 0;
};
enum class JiggleTailFailure { none, transform, geometry };
struct JiggleTailResult {
    JiggleTailFailure failure = JiggleTailFailure::none;
};
// NOTSA: Tails_Jiggle_Main's inline tail deformation. Two unit matrices are
// rotated about Z by the full and half tail angle; each vertex is transformed
// by the matrix its Y/Z/X region selects and shifted back by the same offset.
JiggleTailResult deform_tail_vertices(const JiggleTailGeometry &, std::int32_t angle,
                                      NinjaMatrixPrimitives &, fidelity::Context &);
// NOTSA: callees and unrecovered steps of Tails_Jiggle_Main. The model swap is
// the objects-4/5 epilogue; the deformation helper above is its inline loop.
struct JiggleCalls {
    virtual ~JiggleCalls() = default;
    virtual JigglePlayer player(std::uint8_t index) = 0;
    // NOTSA: the source's inline tail vertex deformation loop in Tails_Jiggle_Main.
    virtual void deform(JiggleSource source, std::int32_t angle) = 0;
    virtual void set_tail_models_deformed() = 0;
    virtual void set_tail_models_original() = 0;
    virtual JiggleTrig &trig() = 0;
    virtual fidelity::Context &arithmetic() = 0;
};
struct JiggleTaskWork {
    TaskWorkHandle allocation;
    JiggleWorkState state{};
    std::shared_ptr<JiggleCalls> calls;
};
// FUNCTION: SONIC 0x45b840 Tails_Jiggle_Main
void jiggle_main(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x45b810 Tails_Jiggle_Delete
void jiggle_delete(TaskScheduler &, const TaskHandle &);

// NOTSA: MilesInitializationEffect installs the shared face effect and its main
// selects the sibling/original object pair from the task flag and EV_CheckCansel.
struct InitializationEffectCalls : character_initialization_effect::Calls {
    // NOTSA: the shared EV_CheckCansel leaf declared by the Gamma core.
    virtual bool event_cancel() = 0;
};
// FUNCTION: SONIC 0x45e470 MilesInitializationEffect
void initialization_effect_start(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x45bb80 MilesInitializationEffectMain
void initialization_effect_main(TaskScheduler &, const TaskHandle &);
} // namespace sadx::miles_selection
