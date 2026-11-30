#pragma once
#include "engine/character_pack.hpp"
#include "engine/task.hpp"
#include "player/player_join_vertices.hpp"
#include <array>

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
    // slot 55 for player 0. That node is not part of the imported actor pack.
    virtual void store_action_model_angles(std::int32_t yaw, std::int32_t pitch) = 0;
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
// STUB: SONIC 0x493730 SonicInitializationEffect unrecovered effect callback
void initialize_effect(TaskScheduler &, const TaskHandle &);
// STUB: SONIC 0x4937b0 Sonic_Jiggle_Main jiggle task execution remains unrecovered
void initialize_jiggle(TaskScheduler &, const TaskHandle &);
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
    // The shared event-action owner retains DrawEventModel's seam.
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
