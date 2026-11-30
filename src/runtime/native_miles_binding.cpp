#include "engine/animated_model.hpp"
#include "engine/collision_component.hpp"
#include "engine/model_morph.hpp"
#include "engine/render_state_snapshot.hpp"
#include "engine/view_check.hpp"
#include "game/game_mode.hpp"
#include "math/ninja_math.hpp"
#include "player/animation/animation_native_access.hpp"
#include "player/character_shadow.hpp"
#include "player/event_actions.hpp"
#include "player/event_face.hpp"
#include "player/face_morph.hpp"
#include "player/face_table.hpp"
#include "player/floor_angles.hpp"
#include "player/player_acceleration_air.hpp"
#include "player/player_ground_physics.hpp"
#include "player/player_input.hpp"
#include "player/player_movement.hpp"
#include "player/player_physics_constants.hpp"
#include "player/player_position.hpp"
#include "player/player_projection.hpp"
#include "player/player_reset_angle.hpp"
#include "player/player_scene_position_composition.hpp"
#include "player/player_task.hpp"
#include "player/selection_player_queries.hpp"
#include "player/sonic_player_internal.hpp"
#include "player/player_vertex_weld.hpp"
#include "runtime/native_character_shadow_draw.hpp"
#include "runtime/native_player_system.hpp"
#include "runtime/native_sonic_fields.hpp"
#include "runtime/native_underwater_binding.hpp"
#include "runtime/object_draw_context.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <optional>
#include <stdexcept>

namespace sadx::miles_selection {
// NOTSA: one display invocation borrows the captured renderer owners. The
// render-snapshot and animation state remain the Display's existing owners.
struct DisplayContext {
    Context &owner;
    explicit DisplayContext(Context &owner) : owner(owner) {}
    render_snapshot::View render_state() {
        auto &display = owner.rendering;
        return {display.render_snapshot_, display.control_3d_, display.constant_attribute_mask_,
                display.constant_attributes_};
    }
    auto &matrices() { return *owner.rendering.coordinates_; }
    auto &arithmetic() { return owner.rendering.arithmetic_; }
    void material() {
        auto &display = owner.rendering;
        render_snapshot::set_material(display.render_snapshot_, {1, 1, 1, 1}, display.queue_state_,
                                      display.queue_services(), display.arithmetic_);
    }
    object_draw::State draw_state() {
        auto &display = owner.rendering;
        return {display.fog_.special_flags,    display.fog_.active,
                display.queued_depth_,         display.frame_mode_.pending_logic_ticks,
                display.simple_model_enabled_, display.queue_state_.values.lighting_palette};
    }
    auto &animation_state() { return owner.rendering.animated_state_; }
};
namespace {
[[noreturn]] void missing(const char *boundary) { throw flow::UnrecoveredGameFlowCall(boundary); }
TaskWorkArena &arena(Context &context) {
    const auto owner = context.scheduler.work_arena();
    if (!owner)
        missing("native_miles_task_arena");
    return *owner;
}
native::MilesActorAssets &assets(Context &context) {
    if (!context.players.miles_assets)
        missing("native_miles_actor_assets");
    return *context.players.miles_assets;
}
character_pack::GeometryState &geometry(Context &context) { return context.scene.geometry; }
// NOTSA: bind one imported model's mutable arrays to the shared morph owner. The
// face-normal vectors are grown to the source's per-cap write width, which the
// packed primitive count under-reports for triangle caps.
struct BoundModel {
    std::vector<model_morph::MeshView> meshsets;
    model_morph::ModelView view{};
    BoundModel() = default;
    BoundModel(const BoundModel &) = delete;
    BoundModel &operator=(const BoundModel &) = delete;
    BoundModel(BoundModel &&other) noexcept : meshsets(std::move(other.meshsets)), view(other.view) {
        view.meshsets = meshsets.data();
    }
};
BoundModel bind_model(Context &context, character_pack::ResourceId id) {
    auto &owner = geometry(context);
    const auto model = owner.model(id);
    const auto meshsets = owner.pack().record(model.meshsets);
    BoundModel bound;
    bound.meshsets.reserve(model.mesh_count);
    for (std::uint32_t index = 0; index < model.mesh_count; ++index) {
        const auto offset = 4 + std::size_t(index) * 28;
        const auto word16 = [&](std::size_t at) {
            return static_cast<std::uint16_t>(meshsets.payload.at(at) |
                                              (meshsets.payload.at(at + 1) << 8));
        };
        const auto word32 = [&](std::size_t at) {
            return static_cast<std::uint32_t>(word16(at)) |
                   (static_cast<std::uint32_t>(word16(at + 2)) << 16);
        };
        model_morph::MeshView view{};
        view.topology = word16(offset) >> 14;
        view.primitive_count = word16(offset + 2);
        if (const auto indices = word32(offset + 4)) {
            view.indices = owner.indices(indices).data();
            view.index_count = owner.indices(indices).size();
        }
        if (const auto normals = word32(offset + 12)) {
            auto &words = owner.vector_words(normals);
            std::size_t needed = view.primitive_count;
            if (view.topology == 3) {
                std::size_t cursor = 0, triangles = 0;
                for (std::uint32_t cap = 0; cap < view.primitive_count; ++cap) {
                    const auto header =
                        static_cast<std::uint16_t>(view.indices[cursor]);
                    const unsigned size = header & 16383U;
                    if (size >= 3)
                        triangles = std::max<std::size_t>(triangles, size - 2);
                    cursor += static_cast<std::size_t>(size) + 1;
                }
                needed = std::max(needed, triangles);
            }
            if (words.size() < needed * 3)
                words.resize(needed * 3, 0);
            view.face_normals = words.data();
            view.face_normal_count = words.size() / 3;
        }
        bound.meshsets.push_back(view);
    }
    bound.view.points = owner.vector_words(model.points).data();
    bound.view.vertex_normals = model.normals ? owner.vector_words(model.normals).data() : nullptr;
    bound.view.vertex_count = model.vertex_count;
    bound.view.meshsets = bound.meshsets.data();
    bound.view.meshset_count = static_cast<std::uint32_t>(bound.meshsets.size());
    return bound;
}
model_morph::ModelView bind_points(Context &context, character_pack::ResourceId id) {
    auto &owner = geometry(context);
    const auto model = owner.model(id);
    return {owner.vector_words(model.points).data(), nullptr, model.vertex_count, nullptr, 0};
}
NinjaMath morph_math(Context &context) {
    DisplayContext display{context};
    return display.matrices().source_math(display.arithmetic());
}
// NOTSA: the source fade direction is the taskwk timer byte at +0x0d.
bool fade_backward(Context &context) {
    const auto timer = static_cast<std::uint32_t>(
        player_initialization::bind_task_counter(context.task));
    return ((timer >> 8) & 255U) == 255U;
}
PlayerPhysicsState &physics(const Player &player) {
    if (!player || !player->physics)
        missing("native_miles_player_physics");
    return *player->physics;
}
std::shared_ptr<collision_component::Work> collision(Context &context,
                                                     const TaskWorkHandle &primary_work) {
    auto component = collision_component::component(arena(context), primary_work);
    if (!component)
        missing("native_miles_null_collision_component");
    return component;
}
collision_component::Info &collision_info(Context &context, const TaskWorkHandle &primary_work,
                                          unsigned record) {
    auto component = collision(context, primary_work);
    if (record >= component->info_count || record >= component->info.size())
        missing("native_miles_collision_info_record");
    return component->info[record];
}
constexpr unsigned kMotionPlayerField = 0, kCollisionField = 56;
constexpr std::uint16_t kHurt = 4;
constexpr std::uint32_t kDamageAttribute = 0x10000;
constexpr std::uint8_t kMilesTaskId = 2;
constexpr std::uint16_t kAttackLocked = 0x2000;
constexpr std::uint16_t kDisableControl = 0x4000;
constexpr std::uint16_t kNextAction = 0x1000;
constexpr std::uint16_t kEventRetainedFlags = 0xdaff; // byte taskwk +5 & 0xda
constexpr std::uint8_t kEventMode = 0x3a;             // MD_MILES_EVENT
constexpr std::uint8_t kFallMode = 10;                // MD_MILES_FALL
constexpr std::uint16_t kFallAnimation = 0x13;
constexpr std::uint8_t kPropMode = 0x3d;              // MD_MILES_PROP
constexpr std::uint16_t kPropAnimation = 0x29;
// MilesCheckNextAction reads taskwk+1 with MOVSX and rejects 1..50.
constexpr std::int8_t kFirstSubmode = 1, kLastSubmode = 50;
// The selection preview stores SetInputP mode 49 for Miles.
constexpr std::int8_t kPropSubmode = 49;
constexpr std::uint16_t kStatusTransitionClear = 0xfeff; // clear 0x100
constexpr std::uint16_t kStatusTransitionSet = 0x0400;
constexpr std::uint16_t kTaskTimerClear = 0xfeff;
constexpr std::uint16_t kTaskTimerSet = 0x0001;
constexpr std::uint16_t kSoftLandingStatus = 0x100;
constexpr std::uint16_t kHoldingStatus = 0x800;
constexpr std::int16_t kChaoGardenFirstStage = 39;
constexpr std::int16_t kChaoGardenLastStage = 42;
// MilesStandTail's source gates, request set and idle clamp.
constexpr std::uint16_t kStandTailRequestGuard = 0x24;
constexpr std::int32_t kStandTailFirstGate = 0x11c7;
constexpr std::int32_t kStandTailSecondGate = 0x2000;
constexpr std::uint32_t kStandTailFloorAttribute = 0x4000;
constexpr std::uint16_t kStandTailLastRequest = 6;
constexpr std::int16_t kStandTailIdleClamp = 0x708;
constexpr std::uint16_t kStandTailRequest = 4;
std::uint32_t held_buttons(Context &context, std::uint8_t index) {
    if (!context.held_buttons)
        missing("native_miles_held_buttons");
    return context.held_buttons(index);
}
std::uint32_t jump_buttons(Context &context) {
    if (!context.jump_buttons)
        missing("native_miles_jump_buttons");
    return context.jump_buttons();
}
std::uint32_t attack_buttons(Context &context) {
    if (!context.attack_buttons)
        missing("native_miles_attack_buttons");
    return context.attack_buttons();
}
std::uint32_t grab_buttons(Context &context) {
    if (!context.grab_buttons)
        missing("native_miles_grab_buttons");
    return context.grab_buttons();
}
std::uint8_t secondary_mode(Context &context) {
    if (!context.task || !context.task->primary_state)
        missing("native_miles_secondary_mode_primary");
    const auto mode = player_initialization::secondary_mode(*context.task->primary_state);
    if (!mode)
        missing("native_miles_secondary_mode");
    return *mode;
}
// MilesDisplay task timer byte gate at taskwk+0xf, bit 2.
constexpr std::uint16_t kTailTimerFlag = 0x0400;
// NOTSA: store the source player-index byte into a created child's primary.
void store_child_index(Context &context, const TaskHandle &child, std::uint8_t index) {
    player_initialization::establish_zeroed_primary(context.scheduler, child);
    player_initialization::bind_primary_view(child).player_index = index;
}
template <std::size_t N>
std::size_t row_index(const std::array<unsigned, N> &rows, unsigned table_index,
                      const char *boundary) {
    const auto found = std::find(rows.begin(), rows.end(), table_index);
    if (found == rows.end())
        missing(boundary);
    return static_cast<std::size_t>(found - rows.begin());
}
} // namespace

State &state(Context &context) { return context.players.miles; }
Primary primary(Context &context, const TaskWorkHandle &work) {
    if (work != context.task->primary_work)
        missing("native_miles_primary_identity");
    return player_initialization::bind_primary_view(context.task);
}
Player player_for_motion(Context &context, const TaskWorkHandle &motion) {
    const auto reference = arena(context).reference(motion, kMotionPlayerField);
    if (!reference)
        missing("native_miles_motion_player_reference");
    if (!reference.work)
        return {};
    const auto found = context.players.registry.allocations.find(reference.work.get());
    if (found == context.players.registry.allocations.end())
        missing("native_miles_player_allocation_identity");
    return found->second;
}
TaskWorkHandle player_allocation(Context &, const Player &player) {
    return player ? player->allocation : TaskWorkHandle{};
}
std::uint16_t &requested_animation(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).requested_animation;
}
std::uint16_t &current_animation(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).current_animation;
}
std::uint16_t animation_mode(Context &, const Player &player) {
    const auto &value = physics(player).animation_mode;
    if (!value)
        missing("native_miles_display_animation_mode");
    return static_cast<std::uint16_t>(*value);
}
void set_animation_mode(Context &, const Player &player, std::uint16_t mode) {
    auto &value = physics(player).animation_mode;
    if (!value)
        missing("native_miles_display_animation_mode");
    *value = static_cast<std::int16_t>(mode);
}
float animation_frame(Context &context, const Player &player) {
    animation::View view{physics(player), player_allocation(context, player)};
    auto fields = animation::detail::NativeAccess{}.state(view);
    if (!fields.frame)
        missing("native_miles_display_animation_frame");
    return *fields.frame;
}
std::uint16_t &equipment(Context &, const Player &player) {
    auto &value = physics(player).equipment;
    if (!value)
        missing("native_miles_equipment");
    return *value;
}
std::uint16_t &idle_timer(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.idle_timer)
        missing("native_miles_idle_timer");
    return *fields.idle_timer;
}
bool has_held_task(Context &, const Player &player) {
    return bool(player_initialization::bind_initialized_player(player).held_task);
}
bool has_collision(Context &context, const TaskWorkHandle &primary_work) {
    const auto reference = arena(context).reference(primary_work, kCollisionField);
    if (!reference)
        missing("native_miles_collision_reference");
    return bool(reference.work);
}
std::uint32_t &collision_attributes(Context &context, const TaskWorkHandle &primary_work,
                                    unsigned record) {
    return collision_info(context, primary_work, record).attributes;
}
float &collision_first_extent(Context &context, const TaskWorkHandle &primary_work) {
    return collision_info(context, primary_work, 0).a;
}
std::int32_t floor_angle(Context &context, const TaskWorkHandle &primary_work, unsigned axis) {
    const auto task = collision(context, primary_work)->task.lock();
    if (!task)
        missing("native_miles_collision_task_backlink");
    return player_initialization::bind_primary_view(task).rotation.at(axis);
}
float vertical_speed(Context &context, const TaskWorkHandle &motion) {
    if (motion != context.task->motion_work)
        missing("native_miles_motion_identity");
    return player_initialization::bind_existing_motion(context.task)->motion.speed.y;
}
float player_radius(Context &, const Player &player) {
    if (!player)
        missing("native_miles_player_parameters");
    return player->parameters.rad;
}
float player_height(Context &, const Player &player) {
    if (!player)
        missing("native_miles_display_player_height");
    return player->parameters.height;
}
TaskCallback display_callback(Context &context) {
    if (!context.display)
        missing("native_miles_display_callback");
    return context.display;
}
TaskCallback destructor_callback(Context &context) {
    if (!context.destructor)
        missing("native_miles_destructor_callback");
    return context.destructor;
}
fidelity::ExactFloat exact(Context &context, float value) {
    return {context.rendering.arithmetic(), value};
}
std::int32_t game_mode(Context &context) { return context.bootstrap.game_mode; }
bool collision_range_skipped(Context &context, Primary) {
    try {
        const auto counter =
            static_cast<std::uint32_t>(player_initialization::bind_task_counter(context.task));
        return (counter >> 24 & 8) != 0;
    } catch (const player_initialization::Error &) {
        missing("native_miles_source_counter");
    }
}

void initialize_player(Context &context, std::int32_t index, const TaskHandle &task) {
    if (!context.players.gamma_assets)
        missing("native_miles_parameters");
    player_initialization::NativeAccess access(context.players.gamma_assets->parameters,
                                               context.bootstrap.event_work, context.auxiliary);
    Player record;
    player_initialization::initialize(
        index, task, player_initialization::bind_existing_motion(task), context.scheduler,
        context.players.registry, access, context.rendering.arithmetic(), record);
}
void bind_animation_table(Context &context, const Player &player) {
    const auto &table = assets(context).animation_table;
    if (!table || table->records.size() != 136)
        missing("native_miles_complete_animation_table");
    player_initialization::bind_initialized_player(player).animation_table = table;
}
void bind_weld_table(Context &context, const Player &player) {
    if (context.players.miles_weld.rows.size() != 30)
        missing("native_miles_imported_weld_table");
    player_initialization::bind_initialized_player(player).join_table = &context.players.miles_weld;
}
void initialize_collision(Context &context, const TaskHandle &task, unsigned records,
                          std::uint8_t id) {
    auto view = player_initialization::bind_primary_view(task);
    (void)collision_component::initialize(
        arena(context), task, view.status, assets(context).collision_info,
        static_cast<std::int32_t>(records), id, context.rendering.arithmetic());
}
void load_character_textures(Context &context, std::uint8_t character) {
    if (!context.texture_state || !context.texture_services)
        missing("native_miles_character_texture_owner");
    regular_textures::load_character(character, context.character_textures, *context.texture_state,
                                     *context.texture_services);
}
void enter_collision_list(Context &context, Primary view) {
    if (!context.task)
        missing("native_miles_null_collision_task");
    if (!context.collision_entries)
        missing("native_miles_collision_entries");
    auto work = collision(context, context.task->primary_work);
    collision_component::enter_list(*context.collision_entries, work, view.status, context.stage);
}
// NOTSA: native boundary for RunUnderwaterStuff; the shared product owner is
// native::run_underwater.
void underwater(Context &context, Primary primary, const TaskWorkHandle &motion_work,
                const Player &player) {
    if (motion_work != context.task->motion_work)
        missing("native_miles_motion_identity");
    auto &body = physics(player);
    native::run_underwater(context.players, context.rendering, context.task, primary, body, player);
}
void set_motion(Context &context, const Player &player) {
    if (!context.players.miles_motion_assets)
        missing("native_miles_set_motion");
    animation::View view{physics(player), player_allocation(context, player)};
    animation::Runtime runtime{&arena(context), context.players.miles_motion_assets->resources(),
                               &context.scene.objects};
    const auto result = animation::update(view, runtime, context.rendering.arithmetic());
    if (!result)
        missing("native_miles_set_motion_failed");
}
void join_vertices(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    auto &join_mode = player_initialization::bind_join_vertex_mode(player);
    const auto mode = join_mode;
    auto &table = physics(player).animation_tail.join_table;
    if (!table)
        missing("native_miles_weld_table_field");
    if (!*table)
        missing("native_miles_weld_null_table");
    if (mode == 1) {
        if (!context.model_matrices)
            missing("native_miles_join_vertices_model_matrices");
        if (!context.players.miles_motion_assets)
            missing("native_miles_join_vertices_motion_assets");
        if (!vertex_weld::run_active(**table, arena(context), context.scene, physics(player),
                                     *context.model_matrices, context.rendering.matrix_primitives(),
                                     context.players.miles_motion_assets->resources(),
                                     context.players.weld_matrices,
                                     context.rendering.arithmetic()))
            missing("native_miles_join_vertices_motion_source");
        return;
    }
    if (mode == 0) {
        vertex_weld::initialize(**table, arena(context), context.scene);
        join_mode = 1;
    } else {
        vertex_weld::restore(**table, arena(context), context.scene);
    }
}
character_pack::ObjectResource &tail_object(Context &context, unsigned table_index) {
    constexpr std::array<unsigned, 6> kTailObjectRows = {28, 31, 48, 51, 62, 63};
    const auto index = row_index(kTailObjectRows, table_index, "native_miles_tail_object_row");
    return context.scene.objects.object(assets(context).tail_objects[index]);
}
character_pack::ResourceId sibling_object(Context &context, unsigned table_index) {
    constexpr std::array<unsigned, 8> kSiblingObjectRows = {32, 34, 52, 54, 60, 61, 64, 65};
    const auto index = row_index(kSiblingObjectRows, table_index, "native_miles_sibling_object_row");
    return assets(context).sibling_objects[index];
}
character_pack::ResourceId tail_model(Context &context, unsigned table_index) {
    constexpr std::array<unsigned, 3> kTailModelRows = {0, 1, 14};
    const auto index = row_index(kTailModelRows, table_index, "native_miles_tail_model_row");
    return assets(context).tail_models[index];
}
character_pack::ObjectResource &interpolation_object(Context &context, unsigned table_index) {
    constexpr std::array<unsigned, 2> kInterpolationObjectRows = {14, 15};
    const auto index =
        row_index(kInterpolationObjectRows, table_index, "native_miles_interpolation_object_row");
    return context.scene.objects.object(assets(context).interpolation_objects[index]);
}
character_pack::ObjectResource &fade_object(Context &context, unsigned table_index) {
    constexpr std::array<unsigned, 2> kFadeObjectRows = {12, 13};
    const auto index = row_index(kFadeObjectRows, table_index, "native_miles_fade_object_row");
    return context.scene.objects.object(assets(context).fade_objects[index]);
}
character_pack::ObjectResource &fade_branch_object(Context &context, unsigned table_index) {
    constexpr std::array<unsigned, 2> kFadeBranchObjectRows = {16, 17};
    const auto index =
        row_index(kFadeBranchObjectRows, table_index, "native_miles_fade_branch_object_row");
    return context.scene.objects.object(assets(context).fade_branch_objects[index]);
}
character_pack::ResourceId morph_model(Context &context, unsigned table_index) {
    constexpr std::array<unsigned, 7> kMorphModelRows = {7, 8, 9, 10, 11, 12, 13};
    const auto index = row_index(kMorphModelRows, table_index, "native_miles_morph_model_row");
    return assets(context).morph_models[index];
}
std::uint32_t constant_attribute_mask(Context &context) {
    auto view = DisplayContext{context}.render_state();
    return view.mask;
}
std::uint32_t constant_attributes(Context &context) {
    auto view = DisplayContext{context}.render_state();
    return view.attributes;
}
void set_constant_attributes(Context &context, std::uint32_t and_mask, std::uint32_t or_mask) {
    auto view = DisplayContext{context}.render_state();
    view.mask = and_mask;
    view.attributes = or_mask;
}
character_pack::ObjectResource &scene_object(Context &context, character_pack::ResourceId id) {
    return context.scene.objects.object(id);
}
PlayerJoinTable &weld_table(Context &context) { return context.players.miles_weld; }
// NOTSA: native boundary for CharacterShadow; source seam declared in the Miles core.
void character_shadow(Context &context, Primary task, const Player &player) {
    auto &state = physics(player);
    const auto field = [](auto &value, const char *boundary) -> auto & {
        if (!value)
            missing(boundary);
        return *value;
    };
    namespace shadow = sadx::character_shadow;
    shadow::ShadowWork work{
        field(state.shadow_angle_x, "native_miles_shadow_angle_x"),
        field(state.shadow_angle_z, "native_miles_shadow_angle_z"),
        state.shadow_attributes_top,
        field(state.shadow_attributes_bottom, "native_miles_shadow_attributes_bottom"),
        field(state.shadow_top_y, "native_miles_shadow_top_y"),
        field(state.shadow_bottom_y, "native_miles_shadow_bottom_y"),
        field(state.shadow_prior_attributes_top, "native_miles_shadow_prior_attributes_top"),
        field(state.shadow_prior_attributes_bottom, "native_miles_shadow_prior_attributes_bottom"),
        field(state.shadow_scale, "native_miles_shadow_scale")};
    const shadow::Body body{task.position.x, task.position.y, task.position.z, task.rotation[1],
                            task.player_index};
    struct Product final : shadow::Services {
        Context &context;
        const shadow::Body &body;
        shadow::ShadowWork &work;
        Product(Context &context, const shadow::Body &body, shadow::ShadowWork &work)
            : context(context), body(body), work(work) {}
        // The source land table has no entries on the reached selection path.
        // A loaded table takes the unrecovered walk instead of inventing land.
        shadow::LandCandidates list_land(const NinjaVector &, float) override {
            if (context.land_candidate_count > 0)
                missing("native_miles_shadow_land_list");
            return {};
        }
        fidelity::ExactFloat horizontal_distance(const NinjaVector &) override {
            missing("native_miles_shadow_distance");
        }
        shadow::ShadowHit get_zx_shadow(const NinjaVector &,
                                        const shadow::LandCandidate &) override {
            missing("native_miles_shadow_water_polygon");
        }
        shadow::ShadowHit polygon_test(const NinjaVector &,
                                       const shadow::LandCandidate &) override {
            missing("native_miles_shadow_polygon");
        }
        void splash() override { missing("native_miles_shadow_splash"); }
        void ripple(std::uint8_t, const NinjaVector &,
                    const std::array<std::int32_t, 3> &) override {
            missing("native_miles_shadow_ripple");
        }
        // NOTSA: the shared native DrawCharacterShadow body; MilesActorAssets has
        // no shadow object of its own, so the common import is borrowed from the
        // Gamma actor content.
        void draw_shadow() override {
            const native::CharacterShadowDraw draw{
                context.rendering,
                context.texture_state,
                context.scene.objects,
                context.model_environment,
                context.players.gamma_assets
                    ? context.players.gamma_assets->shadow_object
                    : std::optional<character_pack::ResourceId>{}};
            native::draw_character_shadow(draw, body, work);
        }
    } services(context, body, work);
    shadow::update(body, work, services, context.rendering.arithmetic());
}
std::uint16_t &item_word(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.item)
        missing("native_miles_item_word");
    return *fields.item;
}
std::uint16_t &wait_timer(Context &context) {
    try {
        return player_initialization::bind_wait_timer(context.task);
    } catch (const player_initialization::Error &) {
        missing("native_miles_wait_timer");
    }
}
std::int16_t stage(Context &context) { return context.stage; }
void chao_setup(Context &, const TaskWorkHandle &, const Player &, std::uint8_t) {
    missing("native_miles_chao_setup");
}
bool check_damage(Context &, Primary task, const TaskWorkHandle &, const Player &player) {
    // MilesCheckDamage returns zero for task id two, the pre-initialization
    // frame, and when the task hurt bit and the player damage-contact
    // attribute are both clear. Only the remaining branch can store a damage
    // mode; the preview supplies none of its other inputs.
    const bool contact_damage =
        player && player->physics && (player->physics->attributes & kDamageAttribute) != 0;
    if (task.id != kMilesTaskId && ((task.status & kHurt) != 0 || contact_damage))
        missing("native_miles_check_damage");
    return false;
}
void hurt_reaction(Context &, Primary, const Player &) {
    missing("native_miles_hurt_reaction");
}
void scatter_rings(Context &, std::uint8_t) { missing("native_miles_scatter_rings"); }
bool check_next_action(Context &context, Primary task, const TaskWorkHandle &,
                       const Player &player) {
    // MilesCheckNextAction: a nonzero event move mode runs the source reset and
    // returns zero; a live event path stores MD_MILES_EVENT; otherwise the
    // kNextAction bit gates the character-specific sub-mode jump table.
    auto &memory = arena(context);
    const auto primary_work = context.task->primary_work;
    std::uint8_t move = 0;
    try {
        move = event_actions::move_mode(memory, primary_work);
    } catch (...) {
        missing("native_miles_check_next_action_event_mode");
    }
    if (move != 0)
        missing("native_miles_check_next_action_event_move");
    bool path = false;
    try {
        path = event_actions::has_path(memory, primary_work);
    } catch (...) {
        missing("native_miles_check_next_action_event_path");
    }
    if (path) {
        task.status = static_cast<std::uint16_t>(task.status & kEventRetainedFlags);
        task.mode = kEventMode;
        return true;
    }
    if ((task.status & kNextAction) == 0)
        return false;
    const auto submode = static_cast<std::int8_t>(secondary_mode(context));
    if (submode < kFirstSubmode || submode > kLastSubmode)
        return false;
    switch (submode) {
    case kPropSubmode:
        // The source's 50-entry table maps sub-mode 49 to a PROP transition:
        // store the mode and request, clear the shared fade pair's current word
        // (playerwk free+0x1c), then clear the 0x100 status bit and set 0x400
        // while writing task timer bits 0 and 8.
        if (!player)
            missing("native_miles_check_next_action_player");
        task.mode = kPropMode;
        extra(context, player).display_current = 0.0f;
        requested_animation(context, player) = kPropAnimation;
        task.status = static_cast<std::uint16_t>((task.status & kStatusTransitionClear) |
                                                 kStatusTransitionSet);
        {
            auto &timer = player_initialization::bind_task_timer_high(context.task);
            timer = static_cast<std::uint16_t>((timer & kTaskTimerClear) | kTaskTimerSet);
        }
        return true;
    default:
        missing("native_miles_check_next_action_submode");
    }
}
bool check_fall(Context &context, Primary task, const TaskWorkHandle &, const Player &player) {
    // MilesCheckFall's first guard returns zero when either low status bit is
    // set. The reached preview has both clear, so the fall transition stores
    // MD_MILES_FALL and request 0x13. The soft-landing and held-object branches
    // stay named seams behind their status guards.
    if ((task.status & 3) != 0)
        return false;
    if ((task.status & kSoftLandingStatus) != 0)
        missing("native_miles_check_fall_soft_landing");
    if ((task.status & kHoldingStatus) != 0)
        missing("native_miles_check_fall_holding");
    task.mode = kFallMode;
    requested_animation(context, player) = kFallAnimation;
    return true;
}
bool check_jump(Context &context, Primary task, const TaskWorkHandle &, const Player &) {
    // MilesCheckJump calls JumpAllowed, which returns zero under the task
    // disable-control bit or when the held word has no jump mask bit; the
    // preview holds neither.
    if ((task.status & kDisableControl) != 0)
        return false;
    if ((held_buttons(context, task.player_index) & jump_buttons(context)) == 0)
        return false;
    missing("native_miles_check_jump");
}
void fall_continuation(Context &, Primary, const TaskWorkHandle &, const Player &) {
    // Tails_Act1 case 10 after the three checkers: playerwk speed.x compared
    // with zero around PCheckBreak, the MD_MILES_WALK re-entry (request 0x16)
    // and the shared fall tail gated on request 0x15. The preview's next-action
    // sub-mode returns before this path, so its callers stay named seams.
    missing("native_miles_fall_continuation");
}
bool check_grab(Context &context, Primary task, const TaskWorkHandle &, const Player &) {
    // MilesCheckGrab tests the held word against GrabButtons before any holder
    // query or mode store; the selection preview holds no button.
    if ((held_buttons(context, task.player_index) & grab_buttons(context)) == 0)
        return false;
    missing("native_miles_check_grab");
}
bool check_attack(Context &context, Primary task, const TaskWorkHandle &, const Player &) {
    // MilesCheckAttack tests the held word against AttackButtons and the task
    // 0x2000 lock before any mode store; the preview holds no button and never
    // sets that bit.
    if ((held_buttons(context, task.player_index) & attack_buttons(context)) == 0 ||
        (task.status & kAttackLocked) != 0)
        return false;
    missing("native_miles_check_attack");
}
bool stage_pickup(Context &context, Primary, const TaskWorkHandle &, const Player &) {
    // The stage pickup owner returns zero outside the Chao stages before any other test.
    if (context.stage < kChaoGardenFirstStage || context.stage > kChaoGardenLastStage)
        return false;
    missing("native_miles_stage_pickup");
}
bool stage_action(Context &context, Primary, const TaskWorkHandle &, const Player &,
                  std::uint32_t) {
    // The stage action owner returns zero outside the Chao stages before any other test.
    if (context.stage < kChaoGardenFirstStage || context.stage > kChaoGardenLastStage)
        return false;
    missing("native_miles_stage_action");
}
// NOTSA: binds GetAnalog to the canonical recovered input owner. The source
// passes null angle and magnitude outputs, so only activity is returned.
bool analog_input(Context &context, Primary) {
    if (!context.task || !context.task->primary_state)
        missing("native_miles_analog_primary");
    if (!context.input_runtime)
        missing("native_miles_analog_input_runtime");
    const auto result = get_player_input(input_task_view(*context.task->primary_state),
                                         *context.input_runtime, context.rendering.arithmetic(),
                                         nullptr, nullptr, {});
    if (!result)
        missing("native_miles_analog_input");
    return result.active.value_or(false);
}
float contact_depth(Context &, const Player &player) {
    const auto *direction = player_contact_direction(physics(player));
    if (!direction)
        missing("native_miles_contact_depth");
    return direction->y;
}
fidelity::ExactFloat speed_magnitude(Context &context, const TaskWorkHandle &motion) {
    if (motion != context.task->motion_work)
        missing("native_miles_motion_identity");
    const auto &speed =
        player_initialization::bind_existing_motion(context.task)->motion.speed;
    auto &arithmetic = context.rendering.arithmetic();
    return fidelity::ExactFloat::retained(
        arithmetic,
        fidelity::ExactFloat::vector_length_return(arithmetic, speed.x, speed.y, speed.z));
}
float slide_speed(Context &, const Player &player) {
    if (!player)
        missing("native_miles_player_parameters");
    return player->parameters.slide_speed;
}
// NOTSA: live player, event, scene and matrix owners for the two auxiliary
// children. The children run after the parent callback returns, so this borrows
// the session owners directly, never the transient step Context.
struct MilesAuxiliaryCalls final : AuxiliaryCalls {
    native::PlayerSystem &players;
    TaskScheduler &scheduler;
    native::Display &rendering;
    character_pack::SceneState &scene;
    explicit MilesAuxiliaryCalls(Context &context)
        : players(context.players), scheduler(context.scheduler),
          rendering(context.rendering), scene(context.scene) {}
    AuxiliaryPlayer player(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.primary.size())
            missing("native_miles_auxiliary_player_index");
        const auto &primary = registry.primary[index];
        if (!primary)
            return {};
        const auto &motion = registry.motion[index];
        if (!motion)
            missing("native_miles_auxiliary_player_motion");
        return {true, primary->orientation.angles[1], motion->target_yaw,
                motion->motion.speed.y};
    }
    std::uint8_t event_flag(std::uint8_t index) override {
        auto &registry = players.registry;
        if (index >= registry.tasks.size())
            missing("native_miles_auxiliary_player_index");
        // The source reads playertwp[index]->ewp (taskwk +0x3c), so borrow
        // the primary task's event owner rather than the playerwk block.
        const auto &task = registry.tasks[index];
        if (!task)
            missing("native_miles_auxiliary_player_task");
        const auto arena = scheduler.work_arena();
        if (!arena)
            missing("native_miles_auxiliary_task_arena");
        return event_actions::look_mode(*arena, task->primary_work);
    }
    std::array<std::int32_t, 3> &rotation(character_pack::ResourceId id) override {
        return scene.objects.object(id).rotation;
    }
    std::array<float, 3> &position(character_pack::ResourceId id) override {
        return scene.objects.object(id).position;
    }
    NinjaMatrixPrimitives &matrices() { return rendering.matrix_primitives(); }
    void push_unit_matrix() override {
        if (!matrices().push_unit_frame())
            missing("native_miles_auxiliary_matrix_capacity");
    }
    void set_unit_matrix() override { matrices().set_current_unit_matrix(); }
    void pop_matrix() override { matrices().end_frame(); }
    void rotate_z(std::int32_t angle) override {
        matrices().rotate_z(matrices().current_matrix(), angle, rendering.arithmetic());
    }
    void rotate_y(std::int32_t angle) override {
        matrices().rotate_y(matrices().current_matrix(), angle, rendering.arithmetic());
    }
    NinjaVector calculate_vector(const NinjaVector &input) override {
        NinjaVector result{};
        if (!matrices().calculate_vector(matrices().current_matrix(), input, result,
                                         rendering.arithmetic()))
            missing("native_miles_auxiliary_vector_transform");
        return result;
    }
    fidelity::ExactFloat vector_length(const NinjaVector &value) override {
        auto &arithmetic = rendering.arithmetic();
        return fidelity::ExactFloat::retained(
            arithmetic,
            fidelity::ExactFloat::vector_length_return(arithmetic, value.x, value.y, value.z));
    }
    void normalize(NinjaVector &value) override {
        (void)sadx::normalize_vector_extended(value, {0.0f, 1.0f}, rendering.arithmetic());
    }
    // NOTSA: the Miles tail line/plane intersection (the source helper that also
    // runs the parallel test), not the standalone LinePlaneParallel predicate
    // owned by BigDirectAhead. Plain float is this adapter's arithmetic tier.
    NinjaVector line_plane_intersection(const NinjaVector &line_point,
                                        const NinjaVector &line_direction,
                                        const NinjaVector &plane_point,
                                        const NinjaVector &plane_normal) override {
        const auto dot = [](const NinjaVector &a, const NinjaVector &b) {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        };
        const auto direction_length = std::sqrt(dot(line_direction, line_direction));
        const auto normal_length = std::sqrt(dot(plane_normal, plane_normal));
        const auto cosine =
            dot(line_direction, plane_normal) / (direction_length * normal_length);
        if (std::fabs(cosine) < 0.025f) {
            const auto normal_squared = dot(plane_normal, plane_normal);
            const NinjaVector delta{line_point.x - plane_point.x, line_point.y - plane_point.y,
                                    line_point.z - plane_point.z};
            const auto step = dot(plane_normal, delta) / normal_squared;
            return {line_point.x + step * plane_normal.x,
                    line_point.y + step * plane_normal.y,
                    line_point.z + step * plane_normal.z};
        }
        const auto step =
            dot(plane_normal, {plane_point.x - line_point.x, plane_point.y - line_point.y,
                               plane_point.z - line_point.z}) /
            dot(line_direction, plane_normal);
        return {line_point.x + step * line_direction.x,
                line_point.y + step * line_direction.y,
                line_point.z + step * line_direction.z};
    }
    [[noreturn]] void unrecovered(std::uint8_t mode) override {
        throw flow::UnrecoveredGameFlowCall(mode == 2 ? "native_miles_auxiliary_mode_2"
                                                      : "native_miles_auxiliary_mode_3");
    }
};
// NOTSA: the shared elemental-child setup both Miles auxiliaries perform.
void create_auxiliary(Context &context, TaskCallback callback,
                      const std::array<character_pack::ResourceId, 3> &objects,
                      std::uint8_t index, bool sensor) {
    const auto created = context.scheduler.create_element(2, 2, callback);
    if (!created || !created.task)
        return;
    constexpr unsigned kDirectMotionBytes = 0x88;
    auto allocation = arena(context).allocate(kDirectMotionBytes);
    if (!allocation) {
        (void)context.scheduler.destroy_task(created.task);
        return;
    }
    created.task->motion_work = allocation.work;
    store_child_index(context, created.task, index);
    auto calls = std::make_shared<MilesAuxiliaryCalls>(context);
    std::shared_ptr<AuxiliaryWorkBase> work;
    if (sensor) {
        auto sensor_work = std::make_shared<AuxiliarySensorWork>();
        sensor_work->saved.objects = objects;
        work = sensor_work;
    } else {
        auto tail_work = std::make_shared<AuxiliaryTailWork>();
        tail_work->saved.objects = objects;
        work = tail_work;
    }
    work->allocation = allocation.work;
    work->calls = std::move(calls);
    created.task->auxiliary_native_work = work;
}
void initialize_auxiliary_a(Context &context, std::uint8_t index) {
    create_auxiliary(context, auxiliary_a_task, assets(context).direct_ahead_objects, index,
                     true);
}
void initialize_auxiliary_b(Context &context, std::uint8_t index) {
    create_auxiliary(context, auxiliary_b_task, assets(context).direct_ahead_objects_b, index,
                     false);
}
// NOTSA: the mode-one tail. It compares the gravity/floor-normal inner product
// against two cosine gates and advances the idle timer; the slope-alignment aim
// and the stand request/voice callees stay named seams behind their guards.
void stand_tail(Context &context, const TaskWorkHandle &motion) {
    const auto player = player_for_motion(context, motion);
    if (!player || !player->physics)
        missing("native_miles_stand_tail_player");
    auto &requested = requested_animation(context, player);
    auto &idle = idle_timer(context, player);
    if (requested == kStandTailRequestGuard)
        return;
    const auto &physics_state = *player->physics;
    if (!physics_state.floor_normal)
        missing("native_miles_stand_tail_floor_normal");
    auto &fp = context.rendering.arithmetic();
    const NinjaVector gravity{context.bootstrap.gravity[0], context.bootstrap.gravity[1],
                              context.bootstrap.gravity[2]};
    const auto dot = fidelity::ExactFloat::retained(
        fp, inner_product_extended(gravity, *physics_state.floor_normal, fp));
    const auto stored = -dot;
    const auto first_gate =
        fidelity::ExactFloat::retained(fp, context.rendering.cosine(kStandTailFirstGate));
    if (first_gate.compare(stored) == X87Comparison::greater) {
        if ((physics_state.attributes & kStandTailFloorAttribute) == 0) {
            const auto second_gate = fidelity::ExactFloat::retained(
                fp, context.rendering.cosine(kStandTailSecondGate));
            if (second_gate.compare(stored) != X87Comparison::greater)
                missing("native_miles_stand_tail_slope_aim");
        }
        ++idle;
        return;
    }
    if (requested > kStandTailLastRequest) {
        ++idle;
        requested = 0;
        return;
    }
    if (static_cast<std::int16_t>(idle) > kStandTailIdleClamp) {
        idle = 0;
        requested = kStandTailRequest;
        missing("native_miles_stand_tail_voice");
    }
    ++idle;
}
void update_collision_center(Context &context) {
    // The collision center is the converted center-height offset plus the
    // task position, stored back into the first collision record.
    const auto view = player_initialization::bind_primary_view(context.task);
    const auto player = player_for_motion(context, context.task->motion_work);
    if (!player)
        missing("native_miles_collision_center_player");
    if (!has_collision(context, context.task->primary_work))
        missing("native_miles_collision_center_info");
    NinjaVector local{0.0f, player->parameters.center_height, 0.0f};
    const PlayerOrientation orientation{view.status, view.rotation};
    if (!context.rendering.convert_player_to_global(orientation, local))
        missing("native_miles_collision_center_convert");
    auto &center = collision_info(context, context.task->primary_work, 0).center;
    const auto add = [&context](float left, float right) {
        return (fidelity::ExactFloat(context.rendering.arithmetic(), left) +
                fidelity::ExactFloat(context.rendering.arithmetic(), right))
            .rounded();
    };
    center.x = add(view.position.x, local.x);
    center.y = add(view.position.y, local.y);
    center.z = add(view.position.z, local.z);
}
void update_held_task(Context &, const TaskWorkHandle &) { missing("native_miles_held_task"); }
// NOTSA: the typed free-work fields share the actual player allocation identity.
native::PlayerSystem::MilesExtraWork &miles_extra(Context &context, const Player &player) {
    if (!player)
        missing("native_miles_null_player_free_work");
    for (auto &work : context.players.miles_work)
        if (work.allocation == player->allocation)
            return work;
    context.players.miles_work.push_back({player->allocation, {}, {}, 0, 0});
    return context.players.miles_work.back();
}
ExtraView extra(Context &context, const Player &player) {
    auto &work = miles_extra(context, player);
    return {work.display_target, work.display_current};
}
void update_collision_range(Context &context, Primary view) {
    // Miles collision shape: every record enables, the first damage byte is
    // rewritten from the status bit, and two modes move record centers.
    if (!has_collision(context, context.task->primary_work))
        missing("native_miles_collision_range_info");
    const auto player = player_for_motion(context, context.task->motion_work);
    auto &first = collision_info(context, context.task->primary_work, 0);
    constexpr std::uint8_t kDamageClearLow = 0xfc;
    constexpr std::uint8_t kDamageClearHigh = 0xf3;
    constexpr std::uint8_t kDamageClearLowBit = 0xfd;
    constexpr std::uint8_t kDamageClearHighBit = 0xf7;
    constexpr std::uint16_t kStatusDamageBit = 0x100;
    constexpr std::int16_t kRangeModeNear = 0x0f;
    constexpr std::int16_t kRangeModeFar = 0x14;
    first.a = 4.0f;
    first.damage = first.damage & kDamageClearLow;
    first.damage = first.damage & kDamageClearHigh;
    constexpr std::uint32_t kEnabled = 16;
    collision_attributes(context, context.task->primary_work, 1) |= kEnabled;
    collision_attributes(context, context.task->primary_work, 2) |= kEnabled;
    collision_attributes(context, context.task->primary_work, 3) |= kEnabled;
    if ((view.status & kStatusDamageBit) != 0) {
        first.damage = static_cast<std::uint8_t>((first.damage & kDamageClearLowBit) | 1);
        first.damage = static_cast<std::uint8_t>((first.damage & kDamageClearHighBit) | 4);
    }
    auto &display = context.rendering;
    const auto exact = [&display](float value) {
        return fidelity::ExactFloat(display.arithmetic(), value);
    };
    if (view.mode == kRangeModeNear) {
        first.a = 2.25f;
        collision_attributes(context, context.task->primary_work, 3) &= ~kEnabled;
        const auto yaw = view.rotation[1];
        auto &third = collision_info(context, context.task->primary_work, 3).center;
        const auto cos_value = fidelity::ExactFloat::retained(display.arithmetic(), display.cosine(yaw));
        third.x = (exact(view.position.x) - (cos_value + cos_value)).rounded();
        third.y = (exact(view.position.y) + 8.25f).rounded();
        const auto sin_value = fidelity::ExactFloat::retained(display.arithmetic(), display.sine(yaw));
        const auto doubled_sin = sin_value + sin_value;
        third.z = (exact(view.position.z) - doubled_sin).rounded();
    } else if (view.mode == kRangeModeFar) {
        collision_attributes(context, context.task->primary_work, 1) &= ~kEnabled;
        collision_attributes(context, context.task->primary_work, 2) &= ~kEnabled;
        auto &extra_work = miles_extra(context, player);
        collision_info(context, context.task->primary_work, 1).center = extra_work.tail_a;
        collision_info(context, context.task->primary_work, 2).center = extra_work.tail_b;
    }
}
void set_collision_range(Context &context, const TaskWorkHandle &, const Player &player) {
    // SET_COLLI_RANGE stores the computed range on the collision work.
    if (!has_collision(context, context.task->primary_work))
        return;
    auto work = collision(context, context.task->primary_work);
    const auto motion = player_initialization::bind_existing_motion(context.task);
    auto &arithmetic = context.rendering.arithmetic();
    const auto length = fidelity::ExactFloat::retained(
        arithmetic, fidelity::ExactFloat::vector_length_return(
                        arithmetic, motion->motion.speed.x, motion->motion.speed.y,
                        motion->motion.speed.z));
    work->range = (length + fidelity::ExactFloat(arithmetic, player->parameters.height)).rounded();
}
void set_default_normal_camera_mode(std::int32_t, std::int32_t) {
    missing("native_miles_default_camera_mode");
}
bool check_view(Context &context, Primary view, float radius) {
    auto &display = context.rendering;
    view_check::Services services{[&display](const NinjaVector &point) {
        return display.calculate_current_point(point);
    }};
    return view_check::check_view(view.position, radius, display.view_check_state(), services,
                                  display.arithmetic());
}
void select_palette(Context &context, std::int32_t value) {
    if (!context.display_palette)
        missing("native_miles_display_palette_binding");
    context.display_palette(value);
}
void select_body_textures(Context &context) {
    constexpr unsigned kMiles = 2;
    const auto &catalog = context.character_textures;
    if (!catalog.tables || catalog.count <= kMiles)
        missing("native_miles_display_texture_catalog");
    const auto &table = catalog.tables[kMiles];
    if (!table.entries || table.count == 0 || !table.entries[0].textures ||
        !table.entries[0].archive || *table.entries[0].archive != "MILES")
        missing("native_miles_display_miles_texture_list");
    context.rendering.output().select_texture_list(*table.entries[0].textures);
}
void save_control(Context &context) {
    render_snapshot::save_control(DisplayContext{context}.render_state());
}
void set_control(Context &context, std::uint32_t value) {
    render_snapshot::set_control(DisplayContext{context}.render_state(), value);
}
void restore_control(Context &context) {
    render_snapshot::load_control(DisplayContext{context}.render_state());
}
void set_white_material(Context &context) { DisplayContext{context}.material(); }
void restore_material(Context &context) { context.rendering.reset_material(); }
void push_current_frame(Context &context) {
    if (!DisplayContext{context}.matrices().push_current_frame())
        missing("native_miles_display_matrix_capacity");
}
void push_unit_frame(Context &context) {
    if (!DisplayContext{context}.matrices().push_unit_frame())
        missing("native_miles_display_unit_matrix_capacity");
}
void pop_frame(Context &context) { DisplayContext{context}.matrices().end_frame(); }
void rotate(Context &context, Axis axis, std::uint16_t angle) {
    DisplayContext display{context};
    auto &matrix = display.matrices().current_matrix();
    switch (axis) {
    case Axis::X:
        display.matrices().rotate_x(matrix, angle, display.arithmetic());
        break;
    case Axis::Y:
        display.matrices().rotate_y(matrix, angle, display.arithmetic());
        break;
    case Axis::Z:
        display.matrices().rotate_z(matrix, angle, display.arithmetic());
        break;
    }
}
NinjaVector calculate_vector(Context &context, const NinjaVector &input) {
    DisplayContext display{context};
    NinjaVector result{};
    if (!display.matrices().calculate_vector(display.matrices().current_matrix(), input, result,
                                             display.arithmetic()))
        missing("native_miles_display_vector_transform");
    return result;
}
void translate(Context &context, const NinjaVector &value) {
    DisplayContext display{context};
    display.matrices().translate_matrix(display.matrices().current_matrix(), value,
                                        display.arithmetic());
}
void scale(Context &context, const NinjaVector &value) {
    DisplayContext display{context};
    display.matrices().scale_matrix(display.matrices().current_matrix(), value.x, value.y, value.z,
                                    display.arithmetic());
}
void store_collision_center(Context &context, const TaskWorkHandle &primary_work,
                            const NinjaVector &value) {
    auto work = collision(context, primary_work);
    if (work->info.empty())
        missing("native_miles_display_collision_record");
    work->info[0].center = value;
}
std::uint16_t task_timer_flags(Context &context) {
    try {
        return player_initialization::bind_task_timer_high(context.task);
    } catch (const player_initialization::Error &) {
        missing("native_miles_display_task_timer");
    }
}
void reset_display_scale(Context &context, const Player &player) {
    auto fields = extra(context, player);
    fields.display_target = 1.0f;
    fields.display_current = 0.0f;
}
bool display_tail_skipped(Context &context) {
    std::uint8_t counter = 0;
    if (!arena(context).read(context.task->primary_work, 8, &counter, sizeof(counter)))
        missing("native_miles_display_task_counter");
    return counter != 0 && (task_timer_flags(context) & kTailTimerFlag) == 0;
}
void finish_display(Context &context, const Player &) {
    select_palette(context, 0);
    if (paused(context))
        missing_display_shadow(context);
}
[[noreturn]] void missing_display_shadow(Context &) { missing("native_miles_display_shadow"); }
bool has_event_action(Context &context, const TaskWorkHandle &primary_work) {
    return event_actions::action_head(arena(context), primary_work) != nullptr;
}
[[noreturn]] void draw_event_model(Context &) { missing("native_miles_display_event_model"); }
[[noreturn]] void draw_generated_action(Context &, const Player &, float) {
    missing("native_miles_display_generated_action");
}
namespace {
// NOTSA: imported-action adapter for the animated model owner. MilesDisplay's
// generated branch keeps its own seam above.
class MilesMotionView final : public animated_model::Motion {
  public:
    MilesMotionView(const animation::Motion &motion, const animation::Resources &resources)
        : motion_(&motion), resources_(&resources) {}
    std::uint32_t frame_count() override { return motion_->frame_count; }
    std::uint16_t type() override { return motion_->type; }
    std::uint16_t interpolation() override { return motion_->input_function; }
    bool has_keys(unsigned node, unsigned channel) override {
        return nodes().at(node).keys.at(channel).id.has_value();
    }
    std::uint32_t key_count(unsigned node, unsigned channel) override {
        return nodes().at(node).counts.at(channel);
    }
    std::uint32_t key_word(unsigned node, unsigned channel, unsigned key, unsigned word) override {
        std::uint32_t result;
        const auto offset = std::size_t(key) * 16 + word * 4;
        const auto identity = nodes().at(node).keys.at(channel).id;
        if (!identity)
            missing("native_miles_display_motion_keys");
        const auto &keys = resources_->key_arrays.at(*identity);
        if (!keys.bytes || offset + 4 > keys.byte_extent ||
            keys.offset + offset + 4 > keys.bytes->size())
            missing("native_miles_display_motion_key_extent");
        std::memcpy(&result, keys.bytes->data() + keys.offset + offset, 4);
        return result;
    }

  private:
    const animation::Motion *motion_;
    const animation::Resources *resources_;
    const std::vector<animation::Node> &nodes() {
        if (!motion_->data.id)
            missing("native_miles_display_motion_data");
        return resources_->node_arrays.at(*motion_->data.id);
    }
};
void submit(Context &context, character_pack::ResourceId root, animated_model::Motion *motion,
            float frame) {
    if (!context.model_environment)
        missing("native_miles_display_model_environment");
    object_draw::Context draw{context.rendering, *context.model_environment};
    animated_model::action_clip_no_scale(root, motion, frame, draw.animated(),
                                         DisplayContext{context}.draw_state(), draw);
}
} // namespace
void draw_action(Context &context, const Player &player, std::uint16_t animation, float frame) {
    animation::View view{physics(player), player_allocation(context, player)};
    const animation::Table *content;
    try {
        content = &animation::detail::NativeAccess{}.table(view, animation::Phase::None);
    } catch (const animation::Stop &) {
        missing("native_miles_display_animation_table");
    }
    const auto record = content->records.find(animation);
    if (record == content->records.end())
        missing("native_miles_display_animation_record");
    const auto &resource = record->second.action;
    if (!animated_model::drawing_enabled(DisplayContext{context}.draw_state()))
        return;
    if (resource.status == animation::ResourceStatus::Unavailable) {
        const auto boundary = "native_miles_display_action_" + resource.unavailable_reason;
        throw flow::UnrecoveredGameFlowCall(boundary.c_str());
    }
    if (resource.status == animation::ResourceStatus::KnownNull) {
        submit(context, 0, nullptr, frame);
        return;
    }
    if (!context.players.miles_motion_assets)
        missing("native_miles_display_animation_runtime");
    const auto &resources = context.players.miles_motion_assets->resources();
    const auto action = resources.actions.find(resource.identity);
    if (action == resources.actions.end())
        missing("native_miles_display_animation_action");
    const auto &entry = action->second;
    if (!entry.object.id || !entry.motion.id) {
        submit(context,
               entry.object.id ? static_cast<character_pack::ResourceId>(*entry.object.id) : 0,
               nullptr, frame);
        return;
    }
    const auto motion = resources.motions.find(*entry.motion.id);
    if (motion == resources.motions.end())
        missing("native_miles_display_animation_motion");
    MilesMotionView view_motion(motion->second, resources);
    submit(context, static_cast<character_pack::ResourceId>(*entry.object.id), &view_motion,
           frame);
}
// NOTSA: the recovered composition forwards to the shared engine morph owner.
void display_fade(Context &context, const Player &player) {
    auto &first = fade_branch_object(context, 16);
    auto &second = fade_branch_object(context, 17);
    model_morph::FadeState state{{first.rotation[0], second.rotation[0],
                                  first.scale[0], first.scale[1], first.scale[2],
                                  second.scale[0], second.scale[1], second.scale[2]},
                                 extra(context, player).display_current, fade_backward(context),
                                 context.frame_mode ? context.frame_mode->logic_increment : 0};
    model_morph::display_fade(state, context.rendering.arithmetic());
}
void morph_tail_vertices(Context &context, character_pack::ResourceId destination,
                         character_pack::ResourceId source, std::int32_t frame, float weight) {
    auto math = morph_math(context);
    model_morph::deform_tail_vertices(bind_points(context, destination),
                                      bind_points(context, source), frame, weight, math,
                                      context.rendering.arithmetic());
}
void refresh_morphed_model(Context &context, character_pack::ResourceId model) {
    auto bound = bind_model(context, model);
    model_morph::refresh_morphed_model(bound.view, context.rendering.arithmetic());
}
void calculate_vertex_normals(Context &context, character_pack::ResourceId model) {
    auto bound = bind_model(context, model);
    model_morph::calculate_vertex_normals(bound.view, context.rendering.arithmetic());
}
void morph_points(Context &context, character_pack::ResourceId first,
                  character_pack::ResourceId second, character_pack::ResourceId destination,
                  float factor) {
    auto math = morph_math(context);
    auto a = bind_points(context, first);
    auto b = bind_points(context, second);
    auto d = bind_model(context, destination);
    model_morph::morph_points(a, b, d.view, factor, math, context.rendering.arithmetic());
}
[[noreturn]] void missing_display_timer_animation(Context &, Primary) {
    missing("native_miles_display_timer_animation");
}
bool paused(Context &context) {
    const auto mode = game_mode(context);
    return mode == 16 || mode == 25;
}
void destroy(Context &, const TaskHandle &) { missing("native_miles_destruct"); }
// NOTSA: the shared ground-physics adapter over the Miles task/player/motion/
// display owners. Every value is a borrow; a missing fact names its boundary.
namespace {
class MilesGroundAdapter {
  public:
    using Site = sonic::Site;
    using Operation = sonic::Operation;
    struct Reply {
        std::optional<std::uint32_t> value;
    };
    using Result = Reply;
    MilesGroundAdapter(Context &context, Primary, const TaskWorkHandle &, const Player &player)
        : context(context), record(player) {
        if (!context.task || !context.task->primary_state)
            missing("native_miles_ground_primary");
        if (!record || !record->physics)
            missing("native_miles_ground_player");
        if (!record->motion)
            missing("native_miles_ground_motion");
        if (!context.input_runtime)
            missing("native_miles_ground_input_runtime");
        const auto &gravity = context.bootstrap.gravity;
        gravity_value = NinjaVector{gravity[0], gravity[1], gravity[2]};
    }
    struct Scope {
        ~Scope() {}
    };
    Scope capture_motion() { return {}; }
    Result done(std::optional<std::uint32_t> value = {}) { return {value}; }
    PlayerTaskState &task() { return *context.task->primary_state; }
    PlayerMotionState &world() { return *record->motion; }
    PlayerOrientation &orientation() { return task().orientation; }
    Player require_player(Site) {
        if (!record || !record->physics)
            missing("native_miles_ground_player");
        return record;
    }
    Player player_unchecked() { return record; }
    void require_task(Site) { (void)task(); }
    void require_world(Site) { (void)world(); }
    void require_motion(Site, Operation = Operation::SetMotion) { (void)world(); }
    void require_speed_frame(Site site) {
        require_task(site);
        require_world(site);
    }
    void require_dispatch_frame(Site site) { require_speed_frame(site); }
    std::uint8_t index() { return task().player_index; }
    NinjaVector &speed(const Player &value) {
        if (!value || !value->physics)
            missing("native_miles_ground_player");
        return value->physics->motion.speed;
    }
    NinjaVector &world_speed() { return world().motion.speed; }
    std::uint32_t attributes(const Player &value) {
        if (!value || !value->physics)
            missing("native_miles_ground_player");
        return value->physics->attributes;
    }
    std::uint32_t attributes(const Player &value, Site) { return attributes(value); }
    std::uint32_t prior_attributes(const Player &value) {
        if (!value || !value->physics || !value->physics->prior_attributes)
            missing("native_miles_ground_prior_attributes");
        return *value->physics->prior_attributes;
    }
    std::uint32_t prior_attributes(const Player &value, Site) {
        return prior_attributes(value);
    }
    const NinjaVector &floor_normal(const Player &value, Site) {
        if (!value || !value->physics || !value->physics->floor_normal)
            missing("native_miles_ground_floor_normal");
        return *value->physics->floor_normal;
    }
    const NinjaVector &world_gravity(Site) { return gravity_value; }
    std::int32_t &target_yaw() { return world().target_yaw; }
    std::int32_t world_angle(unsigned axis, Site) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle)
            missing(axis == 0 ? "native_miles_ground_angle_x" : "native_miles_ground_angle_z");
        return *angle;
    }
    void world_angle(unsigned axis, std::int32_t value) {
        auto &angle = sonic::native_fields::motion_angle(world(), axis);
        if (!angle)
            missing(axis == 0 ? "native_miles_ground_angle_x" : "native_miles_ground_angle_z");
        *angle = value;
    }
    void alignment(const Player &value, float alignment) {
        if (!value || !value->physics)
            missing("native_miles_ground_player");
        value->physics->dotp = alignment;
    }
    PlayerParameters &parameters(const Player &value, Site) {
        if (!value)
            missing("native_miles_ground_parameters");
        return value->parameters;
    }
    PlayerCoordinates &coordinates() { return context.rendering.player_coordinates(); }
    auto &fp() { return context.rendering.arithmetic(); }
    struct Input {
        bool active = false;
        bool angle_written = false;
        std::int32_t angle = 0;
    };
    Input input(Site) {
        std::int32_t angle = 0;
        const auto result = get_player_input(input_task_view(task()), *context.input_runtime, fp(),
                                             &angle, nullptr, {});
        if (!result || !result.active)
            missing("native_miles_ground_input");
        return {*result.active, (result.outputs_written & 1) != 0, angle};
    }
    void require_angle(const Input &value, Site) {
        if (!value.angle_written)
            missing("native_miles_ground_input_angle");
    }
    std::array<std::int16_t, 2> raw_axes(Site) { missing("native_miles_ground_raw_axes"); }
    std::array<std::int32_t, 2> camera_angles(Site) {
        missing("native_miles_ground_camera_angles");
    }
    const CoordinateAxisConstants &axis() { return player_coordinate_axis_constants(); }
    double surface_angle_units() { return player_position_constants().angle_units; }
    double surface_positive_factor() { return player_position_constants().positive_factor; }
    std::int32_t project_angle(NinjaVector first, NinjaVector second, const NinjaVector &normal,
                               Site) {
        const auto result = projection_vector_angle(
            first, second, &normal, player_coordinate_axis_constants(),
            player_projection_angle_constants(), player_inverse_math(), fp());
        if (!result)
            missing("native_miles_ground_projection");
        return *result.angle;
    }
    void coordinate_result(const CoordinateResult &result, Site) {
        if (!result)
            missing("native_miles_ground_coordinate");
    }
    void world_to_player(NinjaVector &vector, Site site) {
        coordinate_result(coordinates().world_to_player(orientation(), vector, fp()), site);
    }
    void task_to_world(NinjaVector &vector, Site site) {
        coordinate_result(coordinates().task_to_world(&orientation(), vector, fp()), site);
    }
    NormalAngles floor_angles(const NinjaVector &normal, Site) {
        const auto result = floor_normal_angles(normal, player_floor_angle_constants(),
                                                player_inverse_math(), fp());
        if (!result.angles || result.failure != CrtAsinFailure::none)
            missing("native_miles_ground_floor_angles");
        return *result.angles;
    }
    void reset_ground_direction(const Player &, Site) {
        missing("native_miles_ground_reset_direction");
    }
    void passive_rotation(const Player &, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_passive(owners, fp()))
            missing("native_miles_ground_passive_rotation");
    }
    void blended_rotation(const Player &, std::int32_t target, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_blended(owners, target, fp()))
            missing("native_miles_ground_blended_rotation");
    }
    void regular_rotation(const Player &, std::int32_t target, Site) {
        auto owners = physics_owners();
        if (!ground_rotate_regular(owners, target, fp()))
            missing("native_miles_ground_regular_rotation");
    }

  private:
    PlayerGroundPhysics physics_owners() {
        return PlayerGroundPhysics{task(),
                                   world(),
                                   *record->physics,
                                   record->parameters,
                                   coordinates(),
                                   *context.input_runtime,
                                   gravity_value,
                                   ForcedInputAngleConversion{}};
    }
    Context &context;
    Player record;
    NinjaVector gravity_value{};
};
} // namespace
// NOTSA: PGetRotation via the shared ground-input template.
void get_rotation(Context &context, Primary task, const TaskWorkHandle &motion,
                  const Player &player) {
    MilesGroundAdapter adapter(context, task, motion, player);
    (void)sonic::detail::ground_input(adapter);
}
// NOTSA: PGetAcceleration over the shared rotation owners.
void get_acceleration(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime)
        missing("native_miles_ground_acceleration_owner");
    PlayerGroundPhysics owners{*context.task->primary_state,
                               *player->motion,
                               *player->physics,
                               player->parameters,
                               context.rendering.player_coordinates(),
                               *context.input_runtime,
                               NinjaVector{context.bootstrap.gravity[0],
                                           context.bootstrap.gravity[1],
                                           context.bootstrap.gravity[2]},
                               {}};
    if (!ground_calculate_acceleration(owners, context.rendering.arithmetic()))
        missing("native_miles_ground_acceleration");
}
// NOTSA: PGetSpeed over the shared movement owner.
void get_speed(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime ||
        !context.task || !context.task->primary_state)
        missing("native_miles_ground_speed_owner");
    const auto result = run_player_movement(
        *context.task->primary_state, *context.input_runtime, player->motion->motion,
        *player->physics, player->parameters, context.rendering.player_coordinates(),
        player_floor_angle_constants(), player_inverse_math(), context.rendering.arithmetic());
    if (!result)
        missing("native_miles_ground_speed");
}
// NOTSA: PSetPosition over the shared set_player_position and position-scene
// owners. The collision work borrows the canonical primary allocation; the
// CharacterSelect preview has no loaded stage land table, so the empty
// landscape path runs the recovered initial/early exit.
std::int32_t set_position(Context &context, Primary, const TaskWorkHandle &,
                          const Player &player) {
    if (!player || !player->physics || !player->motion || !context.task ||
        !context.task->primary_state)
        missing("native_miles_ground_position_owner");
    PlayerTaskState &task = *context.task->primary_state;
    PlayerPhysicsState &body = *player->physics;
    PlayerMotionState &world = *player->motion;

    auto component = collision(context, context.task->primary_work);
    PlayerPositionCollisionScene scene;
    scene.task_collision = PositionResourceRef{std::size_t{0}};
    PositionCollisionWork own;
    own.flags = component->flags;
    own.hit_count = component->hit_count;
    own.my_info_index = component->own_number;
    own.info_count = component->info_count;
    own.info = PositionResourceRef{std::size_t{0}};
    if (component->other.lock()) {
        own.hit_work = PositionResourceRef{std::size_t{1}};
        auto &other = *component->other.lock();
        PositionCollisionWork hit;
        hit.flags = other.flags;
        hit.hit_count = other.hit_count;
        hit.my_info_index = other.own_number;
        hit.info_count = other.info_count;
        scene.works[1] = hit;
    }
    scene.works[0] = own;
    PositionInfoTable table;
    for (std::size_t index = 0; index < component->info.size(); ++index) {
        const auto &source = component->info[index];
        PositionCollisionInfo info;
        info.form = static_cast<std::uint8_t>(source.form);
        info.push = source.push;
        info.damage = source.damage;
        info.attributes = source.attributes;
        info.a = source.a;
        info.center = source.center;
        info.c = source.c;
        info.angle_y = source.angles[1];
        table.records[static_cast<std::int16_t>(index)] = info;
    }
    scene.info_tables[0] = std::move(table);

    PlayerSceneLandscape landscape;
    landscape.dynamic_count = 0;
    landscape.static_enabled = 0;
    landscape.mesh_groups = SceneResourceReference{};
    landscape.candidate_count = 0;

    auto &coordinates = context.rendering.player_coordinates();
    auto &fp = context.rendering.arithmetic();
    NativeScenePositionOwners owners;
    owners.task = &task;
    owners.world = &world;
    owners.player = &body;
    owners.parameters = &player->parameters;
    owners.landscape = &landscape;
    owners.coordinates = &coordinates;
    owners.fp = &fp;
    owners.special_surface = &context.bootstrap.special_surface;
    owners.gravity = NinjaVector{context.bootstrap.gravity[0], context.bootstrap.gravity[1],
                                 context.bootstrap.gravity[2]};
    owners.initializer = &player_contact_initializer_constants();
    owners.rotation = &player_rotation_constants();
    owners.parameter_defaults = &player_contact_parameter_defaults();
    owners.attribute_constants = &player_contact_attribute_constants();
    owners.broadphase_constants = &player_scene_broadphase_constants();

    const char *seam = nullptr;
    const auto collide = [&owners, &seam](bool alternate, PlayerTaskState &caller_task,
                                          PlayerMotionState *caller_world,
                                          PlayerPhysicsState &caller_player,
                                          PlayerParameters &caller_parameters,
                                          PlayerCoordinates *caller_coordinates, auto &caller_fp) {
        NativeScenePositionOwners live = owners;
        live.task = &caller_task;
        live.world = caller_world;
        live.player = &caller_player;
        live.parameters = &caller_parameters;
        live.coordinates = caller_coordinates;
        live.fp = &caller_fp;
        const auto result = alternate ? position_player_in_scene_alternate(live)
                                      : position_player_in_scene(live);
        if (!result) {
            seam = result.seam;
            return PositionCollisionResult{PlayerPositionFailure::collision_owner_failed, {}, 0, {}};
        }
        return PositionCollisionResult{PlayerPositionFailure::none, result.outcome, 0, {}};
    };
    PlayerPositionCallees callees;
    callees.ordinary_collision = [&collide](PlayerTaskState &t, PlayerMotionState *m,
                                            PlayerPhysicsState &p, PlayerParameters &params,
                                            PlayerPositionCollisionScene &, PlayerCoordinates *c,
                                            auto &f) {
        return collide(false, t, m, p, params, c, f);
    };
    callees.alternate_collision = [&collide](PlayerTaskState &t, PlayerMotionState *m,
                                             PlayerPhysicsState &p, PlayerParameters &params,
                                             PlayerPositionCollisionScene &, PlayerCoordinates *c,
                                             auto &f) {
        return collide(true, t, m, p, params, c, f);
    };

    const PlayerPositionRuntime runtime{context.stage, context.act, player_inverse_math()};
    const auto result = set_player_position(task, &world, body, player->parameters, scene,
                                            player_position_constants(), player_rotation_constants(),
                                            runtime, callees, &coordinates, fp);
    if (!result)
        missing(seam ? seam : "native_miles_ground_position");
    if (!result.outcome)
        missing("native_miles_ground_position_outcome");
    return *result.outcome;
}
// NOTSA: PResetPosition via the shared copy-local-speed template.
void reset_position(Context &context, Primary primary, const TaskWorkHandle &motion,
                    const Player &player) {
    MilesGroundAdapter adapter(context, primary, motion, player);
    (void)sonic::detail::copy_local_speed(adapter);
}
// NOTSA: PResetAngle over the shared reset-angle owner. The source orientation
// is the task rotation; the transform callees are the canonical PConvertVector
// pair and the gravity targets are the bootstrap owner.
void reset_angle(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    if (!player || !player->physics || !context.task || !context.task->primary_state)
        missing("native_miles_fall_reset_angle_owner");
    ResetAngleCallees callees;
    callees.player_to_world = [&context](const PlayerOrientation *orientation, NinjaVector &vector,
                                         fidelity::Context &fp) {
        return context.rendering.player_coordinates().task_to_world(orientation, vector, fp);
    };
    callees.world_to_player = [&context](const PlayerOrientation &orientation, NinjaVector &vector,
                                         fidelity::Context &fp) {
        return context.rendering.player_coordinates().world_to_player(orientation, vector, fp);
    };
    auto &orientation = context.task->primary_state->orientation;
    switch (reset_player_angle(physics(player), player->parameters, orientation,
                               context.bootstrap.gravity_angle_x, context.bootstrap.gravity_angle_z,
                               callees, context.rendering.arithmetic())) {
    case ResetAngleResult::skipped:
    case ResetAngleResult::reset:
        return;
    case ResetAngleResult::unavailable_speed:
        missing("native_miles_fall_reset_angle_speed");
    case ResetAngleResult::unavailable_equipment:
        missing("native_miles_fall_reset_angle_equipment");
    case ResetAngleResult::unavailable_transform:
        missing("native_miles_fall_reset_angle_transform");
    }
}
// NOTSA: PResetAccelerationAir. The source declines while the signed player
// island number is not positive; the reached preview is zero, so it returns
// zero and PGetAccelerationAir runs. The positive-island body stays a seam.
std::int32_t reset_acceleration_air(Context &, Primary, const TaskWorkHandle &,
                                    const Player &player) {
    if (!player || !player->physics)
        missing("native_miles_fall_reset_acceleration_air_owner");
    const auto island = player_initialization::bind_underwater_player(player).island_number;
    if (static_cast<std::int16_t>(island) <= 0)
        return 0;
    missing("native_miles_fall_reset_acceleration_air_body");
}
// NOTSA: PGetAccelerationAir through the shared air-acceleration owner. The
// reached preview has clear gravity-flag and inactive input, so only the
// gravity term, world transform and inactive-input store are consumed.
void get_acceleration_air(Context &context, Primary, const TaskWorkHandle &,
                          const Player &player) {
    if (!player || !player->physics || !player->motion || !context.input_runtime ||
        !context.task || !context.task->primary_state)
        missing("native_miles_fall_acceleration_air_owner");
    PlayerAccelerationRuntime runtime;
    const auto &gravity = context.bootstrap.gravity;
    runtime.world_gravity = NinjaVector{gravity[0], gravity[1], gravity[2]};
    runtime.input = *context.input_runtime;
    AirAccelerationCallees callees;
    callees.world_to_player = [&context](const PlayerOrientation &orientation, NinjaVector &vector,
                                         fidelity::Context &fp) {
        return context.rendering.player_coordinates().world_to_player(orientation, vector, fp);
    };
    const AirAccelerationConstants constants{0.0f}; // observed source zero word
    const auto result =
        get_player_acceleration_air(*context.task->primary_state, *player->motion, *player->physics,
                                    player->parameters, constants, runtime, callees,
                                    context.rendering.arithmetic());
    if (!result)
        missing("native_miles_fall_acceleration_air");
}
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t) {
    missing("native_miles_unrecovered_mode");
}
// NOTSA: live owners for Tails_Jiggle_Main. They are copied from the creation
// callback so later frames keep working; the stack Context is never captured.
// The tail deformation borrows the scene geometry and the engine matrix owner.
class JiggleServices final : public miles_selection::JiggleCalls {
  public:
    JiggleServices(native::PlayerSystem &players, character_pack::SceneState *scene,
                   NinjaMatrixPrimitives *primitives, fidelity::Context &arithmetic)
        : players_(players), scene_(scene), matrices_(primitives), arithmetic_(arithmetic) {
        if (primitives)
            math_ = std::make_unique<NinjaMath>(primitives->source_math(arithmetic));
    }
    miles_selection::JigglePlayer player(std::uint8_t index) override {
        auto &registry = players_.registry;
        if (index >= registry.primary.size())
            missing("native_miles_jiggle_player_index");
        if (!registry.primary[index])
            return {};
        if (!registry.motion[index])
            missing("native_miles_jiggle_player_motion");
        miles_selection::JigglePlayer result;
        result.present = true;
        result.speed = {registry.motion[index]->motion.speed.x,
                        registry.motion[index]->motion.speed.y,
                        registry.motion[index]->motion.speed.z};
        result.source = tail_source(index);
        return result;
    }
    // The source reads model 2 or 3 according to the requested action's object
    // and writes the deformed model 4. The imported model 4 already starts as a
    // copy of model 2; the two source models differ only inside the overwritten
    // mid region, so skipped vertices stay equal for either source.
    void deform(miles_selection::JiggleSource source, std::int32_t angle) override {
        if (source == miles_selection::JiggleSource::none)
            return;
        if (!matrices_)
            missing("native_miles_jiggle_matrix_owner");
        auto &assets = miles_assets();
        auto &scene_state = scene();
        const unsigned source_row = source == miles_selection::JiggleSource::first ? 0U : 1U;
        const auto source_model = scene_state.geometry.model(assets.jiggle_models[source_row]);
        const auto destination_model = scene_state.geometry.model(assets.jiggle_models[2]);
        auto &source_points = scene_state.geometry.vector_words(source_model.points);
        auto &destination_points = scene_state.geometry.vector_words(destination_model.points);
        const miles_selection::JiggleTailGeometry geometry{
            source_points.data(), source_model.vertex_count, destination_points.data(),
            destination_model.vertex_count};
        const auto result = miles_selection::deform_tail_vertices(geometry, angle, *matrices_,
                                                                  arithmetic_);
        if (result.failure == miles_selection::JiggleTailFailure::geometry)
            missing("native_miles_jiggle_deformation_geometry");
        if (result.failure == miles_selection::JiggleTailFailure::transform)
            missing("native_miles_jiggle_deformation_transform");
    }
    void set_tail_models_deformed() override {
        auto &assets = miles_assets();
        scene().objects.object(assets.jiggle_objects[0]).model = assets.jiggle_models[2];
        scene().objects.object(assets.jiggle_objects[1]).model = assets.jiggle_models[2];
    }
    void set_tail_models_original() override {
        auto &assets = miles_assets();
        scene().objects.object(assets.jiggle_objects[0]).model = assets.jiggle_models[0];
        scene().objects.object(assets.jiggle_objects[1]).model = assets.jiggle_models[1];
    }
    miles_selection::JiggleTrig &trig() override { return trig_; }
    fidelity::Context &arithmetic() override { return arithmetic_; }

  private:
    native::MilesActorAssets &miles_assets() {
        if (!players_.miles_assets)
            missing("native_miles_jiggle_actor_assets");
        return *players_.miles_assets;
    }
    character_pack::SceneState &scene() {
        if (!scene_)
            missing("native_miles_jiggle_scene");
        return *scene_;
    }
    // The source compares the requested action's object with MILES_OBJECTS rows
    // 0 and 1 before any mode work; any other object skips the tick.
    miles_selection::JiggleSource tail_source(std::uint8_t index) {
        auto &registry = players_.registry;
        if (index >= registry.players.size() || !registry.players[index])
            missing("native_miles_jiggle_player_physics");
        const auto &player = registry.players[index];
        if (!player->physics)
            missing("native_miles_jiggle_player_physics");
        const auto &initialized = player_initialization::bind_initialized_player(player);
        if (!players_.miles_assets || !players_.miles_motion_assets)
            missing("native_miles_jiggle_animation_assets");
        const auto &table = players_.miles_assets->animation_table;
        const auto animation = initialized.requested_animation;
        if (!table || table->records.find(animation) == table->records.end())
            missing("native_miles_jiggle_animation_row");
        const auto &record = table->records.at(animation);
        if (record.action.status != animation::ResourceStatus::Loaded)
            missing("native_miles_jiggle_animation_action");
        const auto &resources = players_.miles_motion_assets->resources();
        const auto found = resources.actions.find(record.action.identity);
        if (found == resources.actions.end() || !found->second.object.id)
            missing("native_miles_jiggle_action_object");
        const auto object = static_cast<character_pack::ResourceId>(*found->second.object.id);
        const auto &assets = *players_.miles_assets;
        if (object == assets.jiggle_source_objects[0])
            return miles_selection::JiggleSource::first;
        if (object == assets.jiggle_source_objects[1])
            return miles_selection::JiggleSource::second;
        return miles_selection::JiggleSource::none;
    }
    struct Trig final : miles_selection::JiggleTrig {
        explicit Trig(const std::unique_ptr<NinjaMath> &math) : math(math) {}
        const std::unique_ptr<NinjaMath> &math;
        float cosine(std::int32_t angle) override {
            if (!math)
                missing("native_miles_jiggle_trig");
            return math->cos(angle);
        }
    };
    native::PlayerSystem &players_;
    character_pack::SceneState *scene_ = nullptr;
    NinjaMatrixPrimitives *matrices_ = nullptr;
    fidelity::Context &arithmetic_;
    std::unique_ptr<NinjaMath> math_;
    Trig trig_{math_};
};
// NOTSA: the live player/scene owners and source identities for the shared
// CharacterInitializationEffect installer, main and executor.
class InitializationEffectServices final
    : public miles_selection::InitializationEffectCalls {
  public:
    InitializationEffectServices(native::PlayerSystem &players, TaskScheduler &scheduler,
                                 character_pack::SceneState *scene,
                                 bootstrap::State &bootstrap, fidelity::Context &arithmetic)
        : players_(players), scheduler_(scheduler), scene_(scene), bootstrap_(bootstrap),
          arithmetic_(arithmetic) {}
    character_initialization_effect::Handle object_slot(unsigned index) override {
        auto &assets = miles_assets();
        if (index < kFirstEffectRow || index > kLastEffectRow)
            missing("native_miles_initialization_effect_object_slot");
        return assets.effect_objects[index - kFirstEffectRow];
    }
    character_initialization_effect::Handle motion_slot(unsigned index) override {
        if (index != 0)
            missing("native_miles_initialization_effect_motion_slot");
        return miles_assets().effect_motion;
    }
    void set_object_sibling(character_initialization_effect::Handle object,
                            character_initialization_effect::Handle sibling) override {
        if (!scene_)
            missing("native_miles_initialization_effect_scene");
        scene_->objects.object(object).sibling = sibling;
    }
    bool player_present(unsigned index) override {
        auto &registry = players_.registry;
        return index < registry.primary.size() && registry.primary[index] != nullptr;
    }
    void update_event_face(unsigned index) override {
        auto &registry = players_.registry;
        // The effect executor indexes playertwp and reads its +0x3c event work,
        // so borrow the player's primary task work, not the playerwk allocation.
        if (index >= registry.primary.size() || !registry.primary[index] ||
            index >= registry.tasks.size() || !registry.tasks[index])
            missing("native_miles_initialization_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("native_miles_initialization_effect_event_arena");
        const auto arena = scheduler_.work_arena();
        if (!arena)
            missing("native_miles_initialization_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("native_miles_initialization_effect_event_work");
        event_face::Work work;
        if (!arena->read(event, kEventFaceOffset, &work, sizeof(work)))
            missing("native_miles_initialization_effect_event_face");
        event_face::PinnedServices services{&bootstrap_.random_seed};
        event_face::update(work, services);
        if (!arena->write(event, kEventFaceOffset, &work, sizeof(work)))
            missing("native_miles_initialization_effect_event_face");
    }
    void store_player_face(unsigned index,
                           const character_initialization_effect::FaceWork *face) override {
        auto &registry = players_.registry;
        if (index >= registry.players.size() || !registry.players[index])
            missing("native_miles_initialization_effect_player");
        auto &player = registry.players[index];
        if (!player->physics)
            missing("native_miles_initialization_effect_player_physics");
        player->physics->face_work = face;
    }
    character_initialization_effect::EventFace event_face(unsigned index) override {
        auto &registry = players_.registry;
        // The executor's event face is playertwp[index]->ewp (taskwk +0x3c).
        if (index >= registry.primary.size() || !registry.primary[index] ||
            index >= registry.tasks.size() || !registry.tasks[index])
            missing("native_miles_initialization_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("native_miles_initialization_effect_event_arena");
        const auto arena = scheduler_.work_arena();
        if (!arena)
            missing("native_miles_initialization_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("native_miles_initialization_effect_event_work");
        std::array<std::uint8_t, 6> bytes{};
        if (!arena->read(event, kEventFaceOffset, bytes.data(), bytes.size()))
            missing("native_miles_initialization_effect_event_face");
        character_initialization_effect::EventFace face;
        face.last_face = bytes[0];
        face.face = bytes[1];
        face.frame_count = static_cast<std::int16_t>(
            static_cast<std::uint16_t>(bytes[2] | (bytes[3] << 8)));
        face.frame = static_cast<std::int16_t>(
            static_cast<std::uint16_t>(bytes[4] | (bytes[5] << 8)));
        return face;
    }
    character_initialization_effect::FaceTableRow
    face_table_row(character_initialization_effect::Handle table, std::uint8_t index) override {
        if (table == 0)
            return {};
        const auto rows = face_table::sequence(static_cast<std::uint16_t>(table - 1));
        if (index >= rows.count)
            return {};
        return {rows.data[index].frames, rows.data[index].next_face};
    }
    void apply_face_morph(const character_initialization_effect::FaceWork &face,
                          character_initialization_effect::Handle object) override {
        if (!scene_)
            missing("native_miles_initialization_effect_scene");
        if (object == 0)
            missing("native_miles_initialization_effect_face_morph_object");
        std::int16_t node_index = 0;
        try {
            face_morph::morph_face_objects(object, face, node_index, scene_->objects,
                                           scene_->geometry, scene_->geometry.pack(),
                                           arithmetic_);
        } catch (const std::exception &) {
            missing("native_miles_initialization_effect_face_morph");
        }
    }
    bool event_cancel() override {
        return selection_player_queries::event_cancel(bootstrap_.cutscene_task);
    }

  private:
    native::MilesActorAssets &miles_assets() {
        if (!players_.miles_assets)
            missing("native_miles_initialization_effect_assets");
        return *players_.miles_assets;
    }
    static constexpr unsigned kFirstEffectRow = 66, kLastEffectRow = 70;
    static constexpr std::uint32_t kEventFaceOffset = 0x5c;
    native::PlayerSystem &players_;
    TaskScheduler &scheduler_;
    character_pack::SceneState *scene_;
    bootstrap::State &bootstrap_;
    fidelity::Context &arithmetic_;
};
TaskHandle create_child_task(Context &context, unsigned kind, std::int32_t level,
                             std::uint8_t index) {
    TaskCallback callback = nullptr;
    std::uint32_t flags = 0;
    switch (kind) {
    case 0:
        flags = 2;
        callback = miles_selection::initialization_effect_start;
        break;
    case 1:
        flags = 3;
        callback = miles_selection::jiggle_main;
        break;
    default:
        // The source creates only the two level-3 children; this guard is not
        // reached by the recovered mode-zero path.
        missing("native_miles_child_task_kind");
    }
    const auto created = context.scheduler.create_element(flags, level, callback);
    if (!created || !created.task)
        return {};
    store_child_index(context, created.task, index);
    if (kind == 0) {
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = std::make_shared<InitializationEffectServices>(
            context.players, context.scheduler, &context.scene, context.bootstrap,
            context.rendering.arithmetic());
        created.task->auxiliary_native_work = std::move(work);
    } else {
        auto work = std::make_shared<miles_selection::JiggleTaskWork>();
        work->allocation = created.task->motion_work;
        work->calls = std::make_shared<JiggleServices>(
            context.players, &context.scene, &context.rendering.matrix_primitives(),
            context.rendering.arithmetic());
        created.task->auxiliary_native_work = std::move(work);
    }
    return created.task;
}
} // namespace sadx::miles_selection
