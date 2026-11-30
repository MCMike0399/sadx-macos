#pragma once
#include "cpu/fidelity_float.hpp"
#include "engine/character_pack.hpp"
#include "engine/task.hpp"
#include "player/player_join_vertices.hpp"
#include "player/player_motion.hpp"
#include <array>
#include <cstddef>

namespace sadx {
class NinjaMatrixPrimitives;
}

namespace sadx::sonic_model {
using ObjectId = character_pack::ResourceId;
using DirectAheadModels = std::array<ObjectId, 3>;
// NOTSA: session-lifetime storage for the source's shared Sonic model state.
// Imported objects remain owned by the character scene, including sibling edits.
struct State {
    // GLOBAL: SONIC 0x3c55e28 SonicWeldInfo size=888
    PlayerJoinTable joins;
    // GLOBAL: SONIC 0x3c55d68 MetalSonicWeldInfo size=192
    PlayerJoinTable metal_joins;
    // GLOBAL: SONIC 0x3c55d58 SonicDirectAheadModels size=12
    DirectAheadModels direct_ahead = {};
    // GLOBAL: SONIC 0x3c55d40 SonicModelSibling size=4
    ObjectId model_sibling = 0;
};
// NOTSA: references into the actual initialized player and primary owners.
struct Player {
    PlayerJoinTable *&joins;
    std::int16_t &join_mode;
    std::uint16_t &idle_timer;
    std::uint8_t &mode;
};
// NOTSA: helper composition, not a replacement implementation of either callee.
// PJoinVertexes retains its single provenance declaration in gamma_selection_core.hpp.
struct Calls {
    virtual ~Calls() = default;
    virtual void join_vertices() = 0;
    virtual void initialize_collision() = 0;
    // The source stores playerwk+0x10c (parameters.rad) into the first
    // collision record's extent word.
    virtual void store_collision_extent() = 0;
};
// NOTSA: inline SonicTheHedgehog model initialization prefix, ending before
// LoadCharTextures. This is not a source function entry or a complete actor update.
void initialize_prefix(State &, character_pack::ObjectState &, ObjectId attach, ObjectId root,
                       Player, bool alternate, Calls &);
// NOTSA: source-ordered continuation of the inline mode-zero branch. Concrete
// transports borrow canonical resources and captured player/primary owners.
struct InitializationCalls {
    virtual ~InitializationCalls() = default;
    virtual void load_textures(std::uint8_t character) = 0;
    virtual std::uint8_t metal() = 0;
    virtual void clear_free_word(unsigned index) = 0;
    virtual std::uint8_t player_index() = 0;
    virtual void load_collision_task(std::uint8_t index) = 0;
    virtual void set_motion() = 0;
    virtual std::int16_t stage() = 0;
    virtual std::uint16_t act() = 0;
    virtual character_pack::ObjectResource *join_target() = 0;
    virtual void publish_join_table(PlayerJoinTable &) = 0;
    virtual void join_vertices() = 0;
    virtual void create_effect(unsigned flags) = 0;
    virtual void install_callbacks() = 0;
};
// NOTSA: begins at the first LoadCharTextures and ends after common PSetMotion.
void initialize_resources(State &, InitializationCalls &);

// NOTSA: common-tail model links use live source slots; unavailable imported
// declarations stop at the first consumed slot, before any skipped weld call.
struct CommonTailCalls {
    virtual ~CommonTailCalls() = default;
    virtual std::uint16_t status() = 0;
    virtual std::uint8_t metal() = 0;
    virtual std::uint16_t equipment() = 0;
    virtual ObjectId model_slot(unsigned index) = 0;
    virtual void join_vertices() = 0;
};
// NOTSA: post-PSetMotion prefix; subsequent attachment/sound/display work is open.
void update_common_model_links(character_pack::ObjectState &, CommonTailCalls &);

// NOTSA: typed words of the source's 136-byte malloc block (task->mwp). Offsets
// are the words the recovered callback reads and writes; the three object
// pointers stay the separately imported identities above.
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
    virtual std::array<std::int32_t, 3> &object_angles(ObjectId) = 0;
    // The source copies the first sensor's yaw and pitch into SONIC_OBJECTS
    // slot 55 (the imported aura transform root) for player 0.
    virtual ObjectId action_model() = 0;
};
struct CollisionTaskWork {
    TaskWorkHandle allocation;
    std::array<ObjectId, 3> objects{};
    DirectAheadWorkState state{};
    std::shared_ptr<DirectAheadCalls> calls;
};
// FUNCTION: SONIC 0x493c70 SonicDirectAhead
void collision_task(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x7b3820 RestoreDirectAheadAngles
void restore_direct_ahead_angles(TaskScheduler &, const TaskHandle &);
// NOTSA: the source's zeroed 64-byte task motion work allocated for the jiggle
// child (CreateElementalTask image 3). Sonic_Jiggle_Main reads and writes only the
// two spring displacements and the three phase accumulators; the reported offsets
// are the source operands.
struct JiggleWorkState {
    std::array<std::uint8_t, 8> reserved_00{};
    float roll_motion = 0;                        // +0x08 spring displacement
    float swing_motion = 0;                       // +0x0c spring displacement
    std::array<std::uint8_t, 24> reserved_10{}; // +0x10..+0x27
    std::int32_t swing_pitch_phase = 0;           // +0x28 njSin phase, not advanced
    std::int32_t swing_yaw_phase = 0;             // +0x2c njCos phase
    std::int32_t roll_phase = 0;                  // +0x30 njCos phase
    std::array<std::uint8_t, 12> reserved_34{}; // +0x34..+0x3f
};
static_assert(sizeof(JiggleWorkState) == 64);
static_assert(offsetof(JiggleWorkState, roll_motion) == 8);
static_assert(offsetof(JiggleWorkState, swing_motion) == 12);
static_assert(offsetof(JiggleWorkState, swing_pitch_phase) == 40);
static_assert(offsetof(JiggleWorkState, swing_yaw_phase) == 44);
static_assert(offsetof(JiggleWorkState, roll_phase) == 48);
struct JiggleRotation {
    std::int32_t x = 0, y = 0, z = 0; // EntityData1 Rotation +0x14, +0x18, +0x1c
};
// NOTSA: the source trigonometric callees; the oracle scripts them and records
// the angle each one receives.
struct JiggleTrig {
    virtual ~JiggleTrig() = default;
    virtual float cosine(std::int32_t angle) = 0;
    virtual float sine(std::int32_t angle) = 0;
};
struct JiggleCoreResult {
    JiggleRotation rotation{};
    std::int32_t roll_cosine_angle = 0;
    std::int32_t yaw_cosine_angle = 0;
    std::int32_t pitch_sine_angle = 0;
};
// NOTSA: Sonic_Jiggle_Main's arithmetic core: vertical-speed clamp, spring
// damping, phase advance and the three rotation words. The camera-relative swing
// and vertex deformation are supplied by the caller.
JiggleCoreResult advance_jiggle(JiggleWorkState &, float vertical_speed, JiggleTrig &,
                                fidelity::Context &arithmetic);
// NOTSA: live player facts the jiggle callback reads. present is false when the
// source playertwp slot is null.
struct JigglePlayer {
    bool present = false;
    float vertical_speed = 0; // motionwk2 +0x08, spd.y
    NinjaVector position{};   // taskwk +0x20
};
// NOTSA: the camera-relative swing the source writes from unrecovered callees.
struct JiggleSwing {
    bool applied = false;
    float motion = 0;             // work +0x0c
    std::int32_t pitch_phase = 0; // work +0x28
    std::int32_t yaw_phase = 0;   // work +0x2c
};
// NOTSA: the live player facts Sonic_Jiggle_Main's swing block reads. The wind
// task is a separate global object; outside the stages that create it the source
// leaves the offset zero and continues with the player-relative swing.
struct JiggleSwingFacts {
    PlayerOrientation orientation{};             // playertwp rotation
    NinjaVector motion_speed{};                  // playermwp spd
    bool wind_present = false;
    NinjaVector wind_offset{};                   // zero when the wind object is absent
    const NinjaVector *contact_normal = nullptr; // playerwk cstsp->tnorm
};
// NOTSA: the swing's transform, CRT random draw and arithmetic owner. The
// reference adapter keeps the source boundary; the game tier owns no addresses.
struct JiggleSwingServices {
    virtual ~JiggleSwingServices() = default;
    // PConvertVector_P2G through the player coordinate owner.
    virtual bool to_global(const PlayerOrientation &, NinjaVector &) = 0;
    virtual std::uint32_t random() = 0; // the source CRT rand
    virtual fidelity::Context &arithmetic() = 0;
};
enum class JiggleSwingFailure { none, transform, vector_angle };
struct JiggleSwingResult {
    JiggleSwingFailure failure = JiggleSwingFailure::none;
    JiggleSwing swing{};
};
// NOTSA: Sonic_Jiggle_Main's swing block. The oracle scripts this block; the
// native composition produces the same three words.
JiggleSwingResult compute_swing(const JiggleSwingFacts &, JiggleSwingServices &);
// NOTSA: one imported quill model's mutable point and vertex-normal words, three
// binary32 words each, as the source's contiguous point/normal block.
struct JiggleGeometry {
    std::uint32_t *points = nullptr;
    std::size_t point_count = 0;
    std::uint32_t *normals = nullptr;
    std::size_t normal_count = 0;
};
enum class JiggleDeformFailure { none, transform };
struct JiggleDeformResult {
    JiggleDeformFailure failure = JiggleDeformFailure::none;
};
// NOTSA: Sonic_Jiggle_Main's inline three-pass quill deformation. The compiled
// pass-three cursors continue past the point arrays without reloading; in the
// source point/normal block that continuation is the vertex-normal array.
JiggleDeformResult deform_quill_vertices(const JiggleRotation &, const JiggleGeometry &source,
                                         const JiggleGeometry &destination,
                                         NinjaMatrixPrimitives &, fidelity::Context &);
// NOTSA: callees of Sonic_Jiggle_Main. The oracle scripts the wind sway and
// deformation; the native binding composes them from the owners above. The
// quill model swap is the SONIC_OBJECTS slot 49 epilogue.
struct JiggleCalls {
    virtual ~JiggleCalls() = default;
    virtual JigglePlayer player(std::uint8_t index) = 0;
    virtual JiggleSwing camera_swing(const NinjaVector &position) = 0;
    virtual void deform(const JiggleRotation &rotation) = 0;
    virtual void set_quill_model_deformed() = 0;
    virtual void set_quill_model_original() = 0;
    virtual JiggleTrig &trig() = 0;
    virtual fidelity::Context &arithmetic() = 0;
};
struct JiggleTaskWork {
    TaskWorkHandle allocation;
    JiggleWorkState state{};
    std::shared_ptr<JiggleCalls> calls;
};
// FUNCTION: SONIC 0x493730 SonicInitializationEffect
void initialize_effect(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x4937b0 Sonic_Jiggle_Main
void initialize_jiggle(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x493790 Sonic_Jiggle_Delete
void destroy_jiggle(TaskScheduler &, const TaskHandle &);
// STUB: SONIC 0x494860 SonicDestruct actor destruction remains unrecovered
void destroy(TaskScheduler &, const TaskHandle &);
// NOTSA: live EntityData1 fields SonicDisplay reads. The binding rejects an
// uninitialized field at its own consumption.
struct DisplayTask {
    std::array<std::int32_t, 3> &rotation;
    std::uint16_t &status;
    std::uint16_t &control_timer;
};
// NOTSA: live playerwk fields SonicDisplay reads and writes.
struct DisplayPlayer {
    std::int16_t &animation_mode, &join_mode;
    std::uint16_t &requested_animation, &current_animation;
};
// NOTSA: source-ordered rendering, weld and action transport for SonicDisplay.
// The owners stay in the runtime binding; this interface carries no layout.
struct DisplayCalls {
    virtual ~DisplayCalls() = default;
    virtual bool visible(const NinjaVector &position) = 0;
    virtual void set_depth_comparison(std::uint32_t mode) = 0;
    virtual void restore_depth_comparison() = 0;
    virtual void save_constant_attributes() = 0;
    virtual void on_constant_attributes(std::uint32_t and_mask, std::uint32_t or_mask) = 0;
    virtual void load_constant_attributes() = 0;
    virtual void save_control3d() = 0;
    virtual void set_control3d(std::uint32_t value) = 0;
    virtual void load_control3d() = 0;
    virtual void set_white_material() = 0;
    virtual void reset_material() = 0;
    virtual void set_palette(std::int32_t value) = 0;
    virtual std::uint8_t super_sonic() = 0;
    virtual std::uint8_t metal() = 0;
    virtual ObjectId root_sibling() = 0;
    virtual ObjectId cached_sibling() = 0;
    virtual void store_cached_sibling(ObjectId) = 0;
    virtual void publish_weld_table() = 0;
    virtual void store_weld_destination(ObjectId) = 0;
    virtual void join_vertices() = 0;
    virtual void select_texture(std::uint16_t animation) = 0;
    // The source's two free-word clears; zero is the non-stretch foot state.
    virtual void clear_free_word(unsigned index) = 0;
    // The stretch branch of Sonic_MorphStretchyFeet remains unrecovered.
    virtual void morph_stretchy_feet() = 0;
    // The non-stretch branch writes the imported original feet models back.
    virtual void restore_original_foot_models() = 0;
    virtual void push_matrix() = 0;
    virtual void pop_matrix() = 0;
    virtual NinjaVector collision_center() = 0;
    virtual void translate(const NinjaVector &) = 0;
    virtual void rotate_z(std::uint16_t angle) = 0;
    virtual void rotate_x(std::uint16_t angle) = 0;
    virtual void rotate_y(std::uint16_t angle) = 0;
    virtual void scale(const NinjaVector &) = 0;
    virtual bool has_event_action() = 0;
    // The source's status-0x100 hand-pose byte at playerwk +0x7e.
    virtual std::uint8_t hand_pose_flags() = 0;
    // Draws the primary's current event action through the shared owner.
    virtual void draw_event_model() = 0;
    // FUNCTION: SONIC 0x494570 Sonic_DrawShit
    virtual void draw_special_body() = 0;
    // FUNCTION: SONIC 0x494400 Sonic_DrawOtherShit
    virtual void draw_body(std::uint16_t animation) = 0;
    // STUB: SONIC 0x4a1630 Sonic_DisplayLightDashModel awaiting recovery
    virtual void draw_light_dash_model() = 0;
    virtual bool paused() = 0;
    // The shared CharacterShadow owner retains DrawCharacterShadow's seam.
    virtual void draw_shadow() = 0;
};
// FUNCTION: SONIC 0x4948c0 SonicDisplay
void display(DisplayCalls &, DisplayTask, DisplayPlayer, const NinjaVector &position);
// NOTSA: translate the source's null creation result for Sonic initialization.
// Only exhausted allocations with completed rollback are ordinary absence.
TaskHandle create_initialization_task(TaskScheduler &, unsigned flags, int level, TaskCallback);
// FUNCTION: SONIC 0x495860 CollisionCrashThing_Load
bool load_collision_task(const std::array<ObjectId, 3> &, std::uint8_t player, TaskScheduler &,
                         TaskWorkArena &, std::shared_ptr<DirectAheadCalls> calls = {});
} // namespace sadx::sonic_model
