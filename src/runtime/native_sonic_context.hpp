#pragma once
#include "engine/collision_component.hpp"
#include "engine/game_controller.hpp"
#include "player/animation/animation.hpp"
#include "player/player_acceleration_air.hpp"
#include "player/player_acceleration_alternate.hpp"
#include "player/player_movement.hpp"
#include "player/player_position.hpp"
#include "player/sonic_player.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_player_system.hpp"
#include "game/editor_state.hpp"
#include "game/game_bootstrap.hpp"
#include <functional>

namespace sadx::sonic {
// NOTSA: one borrowed view over the renderer's saved state for SonicDisplay.
// The source saves and restores control/constant-attribute/material state around
// the body, so the binding reaches the same canonical owners as Gamma's.
struct DisplayContext {
    native::Display &rendering;
    render_snapshot::View render_state() {
        return {rendering.render_snapshot_, rendering.control_3d_,
                rendering.constant_attribute_mask_, rendering.constant_attributes_};
    }
    void material() {
        render_snapshot::set_material(rendering.render_snapshot_, {1.0f, 1.0f, 1.0f, 1.0f},
                                      rendering.queue_state_, rendering.queue_services(),
                                      rendering.arithmetic_);
    }
    object_draw::State draw_state() {
        return {rendering.fog_.special_flags,    rendering.fog_.active,
                rendering.queued_depth_,         rendering.frame_mode_.pending_logic_ticks,
                rendering.simple_model_enabled_, rendering.queue_state_.values.lighting_palette};
    }
};
// NOTSA: shared motion owners borrowed by one controller invocation. Ground physics
// uses the native implementation; these dependencies contain no reference transport.
struct Motion {
    PlayerCoordinates &coordinates;
    const PlayerAccelerationRuntime &acceleration;
    const AirAccelerationConstants &air_constants;
    const AirAccelerationCallees &air_callees;
    const FloorAngleConstants &floor_constants;
    const CrtAsinRuntime &inverse;
    const PlayerPositionConstants &position_constants;
    // NOTSA: the native position composition is still a named missing operation.
    const AlternateSurfaceRuntime *surface = nullptr;
    const CoordinateAxisConstants *axis = nullptr;
    const ProjectionAngleConstants *projection = nullptr;
};
// NOTSA: Root supplies Session's actual owners at the callback. No registry,
// current-player slots, pose, collision scene or player parameters are copied here.
struct Context {
    native::PlayerSystem &players;
    TaskScheduler &scheduler;
    const TaskHandle &task;
    fidelity::Context &arithmetic;
    const std::int16_t *stage = nullptr;
    // NOTSA: borrowed session collision-entry owner; never a per-callback copy.
    collision_component::EntryState *collision_entries = nullptr;
    // Source land-candidate count. Zero is the empty table; a positive count
    // still takes the unrecovered shadow land walk.
    std::int16_t land_candidate_count = 0;
    const std::uint8_t *alternate_model = nullptr;
    const player_initialization::ParameterTable *parameters = nullptr;
    const PlayerEventFlags *events = nullptr;
    TaskCallback auxiliary = nullptr;
    std::shared_ptr<const animation::TableStorage> const *animation_table = nullptr;
    animation::Runtime *animation = nullptr;
    // NOTSA: SonicDisplay installs this callback on the actor object and reaches
    // the renderer/model owners below. Tests that stop before display leave them
    // unset, so each consumer reports its own missing boundary.
    TaskCallback display = nullptr;
    native::Display *rendering = nullptr;
    const native::ModelDrawEnvironment *model_environment = nullptr;
    const std::uint16_t *game_mode = nullptr;
    std::function<void(std::int32_t)> display_palette{};
    const GameLogicEnginePads *pads = nullptr;
    const GameControllerButtonMasks *button_masks = nullptr;
    const std::array<TaskHandle, 10> *reset_tasks = nullptr;
    TaskCallback spin_effect = nullptr, release_effect = nullptr, release_destructor = nullptr;
    Motion *motion = nullptr;
    // NOTSA: borrowed GetAnalog/gravity owners for the shared ground and fall
    // physics leaves. The binding builds its one Motion view from these when
    // the caller does not supply a complete Motion.
    const PlayerInputRuntime *input_runtime = nullptr;
    bootstrap::State *bootstrap = nullptr;
    // NOTSA: ordered live reads, kept separate even if the first is nonzero.
    // Missing native composition throws rather than assuming an editor default.
    std::function<std::int16_t()> read_editor{}, read_forced{};
    // NOTSA: the Sonic-consumed event link is distinct from preview's action tail.
    // Root binds the canonical event owner after its pinned-PC field identity is settled.
    std::function<std::uint8_t()> read_event_mode{};
    std::function<void(std::uint8_t)> write_event_mode{};
    std::function<bool()> read_event_link{};
    // NOTSA: borrows the Sonic owner's declarations and the session's live scene.
    native::SonicModelAssets *model = nullptr;
    const std::int16_t *act = nullptr;
    character_pack::SceneState *scene = nullptr;
    // NOTSA: the shared CRT rand state the source face fallback consumes.
    std::uint32_t *random_seed = nullptr;
    // Borrowed source InstanceMatrices for CalcMMMatrix output and the display's
    // shared Ninja matrix stack for the active weld's transforms.
    model_matrices::State *model_matrices = nullptr;
    NinjaMatrixPrimitives *matrix_primitives = nullptr;
    // NOTSA: PConvertVector_P2G through the display's recovered coordinate
    // owner. Consumers that own a full Motion may leave this unset.
    std::function<bool(const PlayerOrientation &, NinjaVector &)> convert_to_global{};
    regular_textures::CharacterCatalog character_textures{nullptr, nullptr, 0};
    regular_textures::State *texture_state = nullptr;
    regular_textures::Services *texture_services = nullptr;
};
// NOTSA: native-facing entry points execute the same template body as the reference adapter.
// NOTSA: bind event reads/stores to the callback's captured primary allocation.
void bind_event_work(Context &);
// NOTSA: bind live signed-word reads without copying either source owner.
void bind_editor_state(Context &, editor::View);
void run(Context &);
// NOTSA: the native display callback entry; the caller owns the source invocation.
void display(Context &, const TaskHandle &);
Reply action_checks(Context &);
Reply action_predicate(Context &, Predicate, std::optional<std::uint32_t> argument = {});
Reply dispatch(Context &);
Reply ground_input(Context &);
Reply copy_local_speed(Context &);
Reply update_collision_center(Context &);
} // namespace sadx::sonic
