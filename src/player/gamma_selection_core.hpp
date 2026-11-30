#pragma once

#include "cpu/fidelity_float.hpp"
#include "engine/ninja_matrix.hpp"
#include "engine/character_pack.hpp"
#include "player/player_initialization.hpp"
#include "player/player_scene_resources.hpp"

namespace sadx::gamma_selection {
struct Context;
using Player = player_initialization::PlayerHandle;
using Primary = player_initialization::PrimaryView;
using MaterialPointer = SceneMaterial *;
using PointPointer = NinjaVector *;
using ColorPointer = std::uint32_t *;
using TextureCoordinatesPointer = const void *;
using DisplayObjectPointer = character_pack::ObjectResource *;

// NOTSA: borrowed Sonic/Gamma publications, never a second current-player owner.
struct CurrentView {
    TaskWorkHandle &primary, &player;
};
// NOTSA: recovered fields of the actual E102WK allocation. The binding owns
// this view with that allocation; it must not create another player or pose.
struct ExtraView {
    std::uint8_t &laser_mode;
    std::uint16_t &general_timer;
    float &ground_y, &ground_distance;
    std::uint32_t &ground_attributes;
    float &walk_distance;
};
struct State {
    // GLOBAL: SONIC 0x3c53c40 e102_hover_flag size=1
    std::uint8_t hover = 0;
    // GLOBAL: SONIC 0x3c53c41 e102_hover_flag_p size=1
    std::uint8_t previous_hover = 0;
    // GLOBAL: SONIC 0x3c53c42 Gamma_IsTimeZero size=1
    std::uint8_t time_zero = 0;
    // GLOBAL: SONIC 0x3c53b18 GammaEventEnabled size=1
    std::uint8_t event_enabled = 0;
    // GLOBAL: SONIC 0x3c53bf8 GammaTimeHudEnabled size=1
    std::uint8_t time_hud_enabled = 0;
    // GLOBAL: SONIC 0x3c53b70 e102_work_ptr size=4
    TaskWorkHandle current_extra;
    // GLOBAL: SONIC 0x3c54608 GammaHeadlightMaterial size=4
    MaterialPointer headlight_material = nullptr;
    // The source groups these four fields as NJS_POINT3COL for late_DrawLine3D.
    // GLOBAL: SONIC 0x3c53b60 GammaLinePoints size=4
    PointPointer line_points = nullptr;
    // GLOBAL: SONIC 0x3c53b64 GammaLineColors size=4
    ColorPointer line_colors = nullptr;
    // GLOBAL: SONIC 0x3c53b68 GammaLineTexture size=4
    TextureCoordinatesPointer line_texture = nullptr;
    // GLOBAL: SONIC 0x3c53b6c GammaLinePointCount size=4
    std::uint32_t line_point_count = 0;
    // GLOBAL: SONIC 0x3c53f68 GammaLineVertices size=24
    std::array<NinjaVector, 2> line_vertices = {};
    // GLOBAL: SONIC 0x3c53ad8 GammaModelNode54Matrix size=64
    NinjaMatrix node54_matrix = {};
    // GLOBAL: SONIC 0x3c53bb8 GammaArmMatrix size=64
    NinjaMatrix arm_matrix = {};
    // GLOBAL: SONIC 0x3c545fc GammaDisplayVector size=12
    NinjaVector display_vector = {};
    // GLOBAL: SONIC 0x3c53f80 GammaDisplayFlagObjects size=40
    std::array<DisplayObjectPointer, 10> display_flag_objects = {};
    // GLOBAL: SONIC 0x3c53c48 GammaModelNode30Matrix size=64
    NinjaMatrix node30_matrix = {};
    // GLOBAL: SONIC 0x3c53b78 GammaModelNode39Matrix size=64
    NinjaMatrix node39_matrix = {};
    // GLOBAL: SONIC 0x3c53b20 GammaModelNode2Matrix size=64
    NinjaMatrix node2_matrix = {};
    // GLOBAL: SONIC 0x3c53c00 GammaModelNode37Matrix size=64
    NinjaMatrix node37_matrix = {};
};

// NOTSA: per-consumption bindings into existing native owners. Missing native
// facts fail here. Captured work handles preserve aliases if callees republish.
State &state(Context &);
CurrentView current(Context &);
Primary primary(Context &, const TaskWorkHandle &);
Player player_for_motion(Context &, const TaskWorkHandle &);
TaskWorkHandle player_allocation(Context &, const Player &);
TaskWorkHandle extra_work(Context &, const Player &);
void store_extra_work(Context &, const Player &, const TaskWorkHandle &);
ExtraView extra(Context &, const TaskWorkHandle &);
std::uint16_t &player_timer(Context &, const Player &);
std::uint16_t &player_flags(Context &, const Player &);
std::uint16_t &requested_animation(Context &, const Player &);
std::uint16_t &current_animation(Context &, const Player &);
float &eyes_height(Context &, const Player &);
float player_height(Context &, const Player &);
float forward_speed(Context &, const Player &);
float vertical_speed(Context &, const TaskWorkHandle &);
bool has_held_task(Context &, const Player &);
bool has_collision(Context &, const TaskWorkHandle &);
std::uint8_t &collision_damage(Context &, const TaskWorkHandle &, unsigned record);
std::uint32_t &collision_attributes(Context &, const TaskWorkHandle &, unsigned record);
float &collision_first_extent(Context &, const TaskWorkHandle &);
std::int32_t floor_angle(Context &, const TaskWorkHandle &, unsigned axis);
SceneMaterial &material(Context &, unsigned table_row, unsigned material_row);
ColorPointer line_colors(Context &);
TaskCallback display_callback(Context &);
TaskCallback destructor_callback(Context &);
fidelity::ExactFloat exact(Context &, float);
// NOTSA: delegates to the existing canonical PInitialize; no second initializer.
void initialize_player(Context &, std::int32_t index, const TaskHandle &);
// NOTSA: bind imported complete table and native weld resources at source stores.
void bind_animation_table(Context &, const Player &);
void bind_weld_table(Context &, const Player &);
// NOTSA: marks an unrecovered source mode body; must fail loudly.
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t mode);
// NOTSA: the GammaMain mode-one body. It runs the six shared physics leaves in
// source order; each leaf reports its own named seam when its owner is not composed.
void ground_mode(Context &, Primary, const TaskWorkHandle &motion, const Player &);

// STUB: SONIC 0x42fb00 EV_CheckCansel
std::int32_t event_cancel(Context &);
// STUB: SONIC 0x426690 IsTimeZero
std::uint8_t is_time_zero(Context &);
// NOTSA: binds the recovered gamma_laser_mode core to the E102WK history and
// the shared NormalizedAnalogs owner.
void update_laser_mode(Context &, const TaskWorkHandle &, std::uint8_t index, bool mode_three);
// NOTSA: CheckEditMode binding borrows the native owners or calls the reference.
std::int32_t check_edit_mode(Context &);
// The reached entry/damage prefix, the per-mode dispatch and the mode-one stand
// checker chain are recovered in the core; mode bodies and checker transitions
// stay named seams until their bodies land.
// FUNCTION: SONIC 0x481460 GammaProcessAction
void process_action(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// NOTSA: binds the recovered gamma_action_state time-over core to the task,
// E102WK and player request fields.
void update_action_state(Context &, Primary, const Player &);
// The raw byte body compares the stage word against the four Chao garden stages.
// FUNCTION: SONIC 0x4146b0 IsLevelChaoGarden
bool is_level_chao_garden(Context &);
// The Chao-garden entry branch: its result feeds the per-player garden store.
// STUB: SONIC 0x47ee30 GammaChaoSetup
void chao_setup(Context &, const TaskWorkHandle &motion, const Player &, std::uint8_t index);
// STUB: SONIC 0x47f0a0 GammaCheckDamage
bool check_damage(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// STUB: SONIC 0x47f520 GammaHurtReaction
void hurt_reaction(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// Source seam owned by the Big core's identical DamegeRingScatter declaration.
void scatter_rings(Context &, std::uint8_t index);
// The mode-one chain stops at the first nonzero transition. Only checkers whose
// preview-zero branch an existing owner proves return zero; transition bodies
// stay missing() seams.
// STUB: SONIC 0x480870 GammaCheckNextAction
bool check_next_action(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// STUB: SONIC 0x480e70 GammaCheckFall
bool check_fall(Context &, Primary, const TaskWorkHandle &motion, const Player &);
// STUB: SONIC 0x480730 GammaCheckJump
bool check_jump(Context &, Primary, const Player &);
// STUB: SONIC 0x47f130 GammaCheckGrab
bool check_grab(Context &, Primary, const Player &);
// NOTSA: native/reference bindings to the canonical stage pickup/action owners.
bool stage_pickup(Context &, Primary, const TaskWorkHandle &motion, const Player &);
bool stage_action(Context &, Primary, const TaskWorkHandle &motion, const Player &,
                  std::uint32_t argument);
// NOTSA: native/reference binding to the canonical GetAnalog input gate.
bool analog_input(Context &, Primary);
// NOTSA: the whole source stand slide gate: contact normal y below the 0.77
// steepness limit and njScalor(playerwk.spd) above the player slide_speed.
bool slide_gate(Context &, const Player &);
// NOTSA: playerwk attribute bit1 that selects the water-run store.
bool has_water_run_attribute(Context &, const Player &);
// NOTSA: E102WK se_flag bit0 cancel after the water-run mode/request stores.
void cancel_water_run_effect(Context &, const Player &);
// NOTSA: the source task wait timer at taskwk+6.
std::uint16_t &wait_timer(Context &);
// NOTSA: native binding to canonical collision_component::initialize.
void initialize_collision(Context &, const TaskHandle &, unsigned records, std::uint8_t id);
// NOTSA: native binding to canonical regular_textures::load_character.
void load_character_textures(Context &, std::uint8_t character);
// STUB: SONIC 0x40b2d0 CAlloc
TaskWorkHandle allocate_zero(Context &, unsigned count, unsigned bytes);
// STUB: SONIC 0x4c2e10 GammaInitializeCursors
void initialize_cursors(Context &, const TaskWorkHandle &);
// FUNCTION: SONIC 0x4c5420 GammaLoadSetupResource
void load_setup_resource(Context &);
// NOTSA: time-HUD composition remains unimplemented; creation belongs to TaskScheduler::create_child.
void create_time_hud(Context &, unsigned level, const TaskHandle &);
// FUNCTION: SONIC 0x49fb10 GammaInitializeEffects
void initialize_effects(Context &);
// FUNCTION: SONIC 0x44a800 PSetMotion
void set_motion(Context &, const Player &);
// STUB: SONIC 0x43fa90 PJoinVertexes
void join_vertices(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: binds gamma_input_buffer::restore to the actual extra-work and input owners.
void update_laser_targets(Context &, const TaskWorkHandle &, std::uint8_t index);
// NOTSA: native/reference binding to the canonical model-matrix getter.
void get_model_matrix(Context &, unsigned node, NinjaMatrix &);
// FUNCTION: SONIC 0x784fb0 njRotateZ
void rotate_z(Context &, NinjaMatrix &, std::int32_t angle);
// NOTSA: binds gamma_fan::update to the passed player and existing extra work.
void update_fan(Context &, Primary, const Player &, const TaskWorkHandle &);
// NOTSA: native/reference transport to the canonical Gamma display prefix.
void display(Context &, const TaskHandle &);
// STUB: SONIC 0x47eed0 E102Destruct
void destroy(Context &, const TaskHandle &);
// NOTSA: native binding calls gamma_target_effects::update.
void update_target_effects(Context &, Primary, const Player &, const TaskWorkHandle &);
// NOTSA: native binding calls gamma_gun_effects::update.
void update_gun_effects(Context &, const TaskHandle &, const Player &, const TaskWorkHandle &);
// STUB: SONIC 0x481180 GammaUpdateHeldTask
void update_held_task(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native binding calls gamma_shadow::update.
fidelity::ExactFloat shadow(Context &, Primary, float scale);
// STUB: SONIC 0x4c2f50 GammaGroundAttributes
std::uint32_t ground_attributes(Context &, Primary);
// STUB: SONIC 0x4c33c0 GammaRunningEffects
void running_effects(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native binding calls collision_component::calculate_range.
void calculate_collision_range(Context &, Primary);
// NOTSA: native binding calls collision_component::enter_list.
void enter_collision_list(Context &, Primary);
// NOTSA: native binding calls the shared native::run_underwater product owner.
void underwater(Context &, Primary, const TaskWorkHandle &, const Player &);
// NOTSA: native binding calls TaskScheduler::run_children.
void run_children(Context &, const TaskHandle &);
// NOTSA: source stage and act are borrowed signed/unsigned 16-bit owners.
std::int16_t stage(Context &);
std::uint16_t act(Context &);

// STUB: SONIC 0x483430 E102 mode 0 and common tail recovered; other modes unresolved
void run(Context &, const TaskHandle &);
} // namespace sadx::gamma_selection
