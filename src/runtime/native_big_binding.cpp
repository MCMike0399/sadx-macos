#include "runtime/native_player_system.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_underwater_binding.hpp"
#include "runtime/object_draw_context.hpp"
#include "engine/animated_model.hpp"
#include "engine/collision_component.hpp"
#include "engine/render_state_snapshot.hpp"
#include "player/animation/animation_native_access.hpp"
#include "player/event_actions.hpp"
#include "player/player_vertex_weld.hpp"
#include "player/character_shadow.hpp"
#include "engine/view_check.hpp"
#include "game/game_mode.hpp"
#include "runtime/native_sonic_fields.hpp"
#include <cstring>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace sadx::big_selection {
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
};

namespace {
[[noreturn]] void missing(const char *boundary) {
    throw flow::UnrecoveredGameFlowCall(boundary);
}
[[noreturn]] void missing(const std::string &boundary) {
    throw flow::UnrecoveredGameFlowCall(boundary.c_str());
}
TaskWorkArena &arena(Context &context) {
    const auto owner = context.scheduler.work_arena();
    if (!owner)
        missing("native_big_task_arena");
    return *owner;
}
native::BigActorAssets &assets(Context &context) {
    if (!context.players.big_assets)
        missing("native_big_actor_assets");
    return *context.players.big_assets;
}
PlayerPhysicsState &physics(const Player &player) {
    if (!player || !player->physics)
        missing("native_big_player_physics");
    return *player->physics;
}
std::shared_ptr<collision_component::Work> collision(Context &context,
                                                     const TaskWorkHandle &primary_work) {
    auto component = collision_component::component(arena(context), primary_work);
    if (!component)
        missing("native_big_null_collision_component");
    return component;
}
collision_component::Info &collision_info(Context &context, const TaskWorkHandle &primary_work,
                                          unsigned record) {
    auto component = collision(context, primary_work);
    if (record >= component->info_count || record >= component->info.size())
        missing("native_big_collision_info_record");
    return component->info[record];
}
// NOTSA: the typed free-work fields share the actual player allocation identity.
native::PlayerSystem::BigExtraWork &extra(Context &context, const Player &player) {
    if (!player)
        missing("native_big_null_player_free_work");
    for (auto &work : context.players.big_work)
        if (work.allocation == player->allocation)
            return work;
    context.players.big_work.push_back({player->allocation, 0, {}});
    return context.players.big_work.back();
}
constexpr unsigned kMotionPlayerField = 0, kCollisionField = 56;
// DrawCharacterShadow's source literals and late queue facts.
constexpr float kShadowDepthCull = 20000.0f;
constexpr float kShadowFalloffPerUnit = 0.03f;
constexpr float kShadowGroundLift = 0.3f;
constexpr float kShadowVerticalSquash = 0.8f;
constexpr std::uint8_t kLateShadowFlags = 6;
constexpr float kShadowSortBias = -27952.0f;
constexpr unsigned kDirectMotionBytes = 0x88;
constexpr unsigned kCopiedWordsOffset = 0x58;
constexpr std::int32_t kHalfTurn = 0x8000;
void unrecovered_big_direct(TaskScheduler &, const TaskHandle &) {
    missing("native_big_direct_ahead");
}
void unrecovered_big_child_a(TaskScheduler &, const TaskHandle &) {
    missing("native_big_child_a");
}
void unrecovered_big_child_b(TaskScheduler &, const TaskHandle &) {
    missing("native_big_child_b");
}
void unrecovered_big_hud(TaskScheduler &, const TaskHandle &) {
    missing("native_big_hud_main");
}
// NOTSA: store the source player-index byte into a created child's primary.
void store_child_index(Context &context, const TaskHandle &child, std::uint8_t index) {
    player_initialization::establish_zeroed_primary(context.scheduler, child);
    player_initialization::bind_primary_view(child).player_index = index;
}
} // namespace

State &state(Context &context) { return context.players.big; }
CurrentView current(Context &context) {
    return {context.players.current.primary, context.players.current.player};
}
Primary primary(Context &context, const TaskWorkHandle &work) {
    if (work != context.task->primary_work)
        missing("native_big_primary_identity");
    return player_initialization::bind_primary_view(context.task);
}
Player player_for_motion(Context &context, const TaskWorkHandle &motion) {
    const auto reference = arena(context).reference(motion, kMotionPlayerField);
    if (!reference)
        missing("native_big_motion_player_reference");
    if (!reference.work)
        return {};
    const auto found = context.players.registry.allocations.find(reference.work.get());
    if (found == context.players.registry.allocations.end())
        missing("native_big_player_allocation_identity");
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
std::uint16_t &previous_animation(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.previous_animation)
        missing("native_big_previous_animation");
    return *fields.previous_animation;
}
std::uint16_t &player_flags(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).flags;
}
std::uint16_t &equipment(Context &, const Player &player) {
    auto &value = physics(player).equipment;
    if (!value)
        missing("native_big_equipment");
    return *value;
}
std::uint16_t &item_word(Context &, const Player &player) {
    return player_initialization::bind_initialized_player(player).flags;
}
std::uint32_t &free_flags(Context &context, const Player &player) {
    return extra(context, player).free_flags;
}
TaskHandle &lure_handle(Context &context, const Player &player) {
    return extra(context, player).lure;
}
std::uint16_t &idle_timer(Context &, const Player &player) {
    auto fields = sonic::native_fields::player(physics(player));
    if (!fields.idle_timer)
        missing("native_big_idle_timer");
    return *fields.idle_timer;
}
bool has_collision(Context &context, const TaskWorkHandle &primary_work) {
    const auto reference = arena(context).reference(primary_work, kCollisionField);
    if (!reference)
        missing("native_big_collision_reference");
    return bool(reference.work);
}
std::uint8_t &collision_damage(Context &context, const TaskWorkHandle &primary_work,
                               unsigned record) {
    return collision_info(context, primary_work, record).damage;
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
        missing("native_big_collision_task_backlink");
    return player_initialization::bind_primary_view(task).rotation.at(axis);
}
bool has_held_task(Context &, const Player &player) {
    return bool(player_initialization::bind_initialized_player(player).held_task);
}
float vertical_speed(Context &context, const TaskWorkHandle &motion) {
    if (motion != context.task->motion_work)
        missing("native_big_motion_identity");
    return player_initialization::bind_existing_motion(context.task)->motion.speed.y;
}
float player_radius(Context &, const Player &player) {
    if (!player)
        missing("native_big_player_parameters");
    return player->parameters.rad;
}
TaskCallback display_callback(Context &context) {
    if (!context.display)
        missing("native_big_display_callback");
    return context.display;
}
TaskCallback destructor_callback(Context &context) {
    if (!context.destructor)
        missing("native_big_destructor_callback");
    return context.destructor;
}
fidelity::ExactFloat exact(Context &context, float value) {
    return {context.rendering.arithmetic(), value};
}
std::int32_t game_mode(Context &context) { return context.bootstrap.game_mode; }
std::int16_t stage(Context &context) { return context.stage; }
std::uint16_t act(Context &context) { return context.act; }

void initialize_player(Context &context, std::int32_t index, const TaskHandle &task) {
    if (!context.players.gamma_assets)
        missing("native_big_parameters");
    player_initialization::NativeAccess access(context.players.gamma_assets->parameters,
                                               context.bootstrap.event_work, context.auxiliary);
    Player record;
    player_initialization::initialize(index, task,
        player_initialization::bind_existing_motion(task), context.scheduler,
        context.players.registry, access, context.rendering.arithmetic(), record);
}
void bind_animation_table(Context &context, const Player &player) {
    const auto &table = assets(context).animation_table;
    if (!table || table->records.size() != 105)
        missing("native_big_complete_animation_table");
    player_initialization::bind_initialized_player(player).animation_table = table;
}
void bind_weld_table(Context &context, const Player &player) {
    if (context.players.big_weld.rows.size() != 17)
        missing("native_big_imported_weld_table");
    player_initialization::bind_initialized_player(player).join_table = &context.players.big_weld;
}
void initialize_collision(Context &context, const TaskHandle &task, unsigned records,
                          std::uint8_t id) {
    auto view = player_initialization::bind_primary_view(task);
    (void)collision_component::initialize(arena(context), task, view.status,
        assets(context).collision_info, static_cast<std::int32_t>(records), id,
        context.rendering.arithmetic());
}
void load_character_textures(Context &context, std::uint8_t character) {
    if (!context.texture_state || !context.texture_services)
        missing("native_big_character_texture_owner");
    regular_textures::load_character(character, context.character_textures,
                                     *context.texture_state, *context.texture_services);
}
void load_big_pvm_textures(Context &) { missing("native_big_pvm_textures"); }
void calculate_collision_range(Context &context, Primary) {
    if (!context.task)
        missing("native_big_calculate_collision_range");
    auto work = collision(context, context.task->primary_work);
    collision_component::calculate_range(work.get(), context.rendering.arithmetic());
}
void enter_collision_list(Context &context, Primary view) {
    if (!context.task)
        missing("native_big_null_collision_task");
    if (!context.collision_entries)
        missing("native_big_collision_entries");
    auto work = collision(context, context.task->primary_work);
    collision_component::enter_list(*context.collision_entries, work, view.status, context.stage);
}
// NOTSA: native boundary for RunUnderwaterStuff; the shared product owner is
// native::run_underwater.
void underwater(Context &context, Primary primary, const TaskWorkHandle &motion_work,
                const Player &player) {
    if (motion_work != context.task->motion_work)
        missing("native_big_motion_identity");
    auto &body = physics(player);
    native::run_underwater(context.players, context.rendering, context.task, primary, body,
                           player);
}
[[noreturn]] void unrecovered_mode(Context &, std::uint8_t) {
    missing("native_big_unrecovered_mode");
}
bool check_damage(Context &, const TaskWorkHandle &) { missing("native_big_check_damage"); }
void hurt_reaction(Context &, const TaskWorkHandle &) { missing("native_big_hurt_reaction"); }
void scatter_rings(Context &, std::uint8_t) { missing("native_big_scatter_rings"); }
bool stand_check_a(Context &, const TaskWorkHandle &) { missing("native_big_stand_check_a"); }
bool stand_check_b(Context &) { missing("native_big_stand_check_b"); }
bool stand_check_c(Context &, const TaskWorkHandle &) { missing("native_big_stand_check_c"); }
bool stand_check_d(Context &, const TaskWorkHandle &) { missing("native_big_stand_check_d"); }
bool stand_check_e(Context &, const TaskWorkHandle &) { missing("native_big_stand_check_e"); }
bool stand_check_f(Context &, const TaskWorkHandle &) { missing("native_big_stand_check_f"); }
bool stage_pickup(Context &context, Primary, const TaskWorkHandle &, const Player &) {
    // The recovered owner returns zero outside the Chao stages.
    if (context.stage < 39 || context.stage > 42)
        return false;
    missing("native_big_stage_pickup");
}
bool stage_action(Context &context, Primary, const Player &) {
    if (context.stage < 39 || context.stage > 42)
        return false;
    missing("native_big_stage_action");
}
void chao_setup(Context &, const TaskWorkHandle &, std::uint8_t) { missing("native_big_chao_setup"); }
bool analog_input(Context &, Primary) { missing("native_big_analog_input"); }
float analog_magnitude(Context &) { missing("native_big_analog_magnitude"); }
float contact_depth(Context &, const Player &player) {
    const auto &contact = physics(player).contact_work;
    if (!contact)
        missing("native_big_contact_depth");
    const auto &[direction, radius, center, displacement, angle_x, angle_z, count, selected,
                 v1, v2, v3, v4, v5, v6] = *contact;
    (void)radius;
    (void)center;
    (void)displacement;
    (void)angle_x;
    (void)angle_z;
    (void)count;
    (void)selected;
    (void)v1;
    (void)v2;
    (void)v3;
    (void)v4;
    (void)v5;
    (void)v6;
    if (!direction)
        missing("native_big_contact_depth");
    return direction->y;
}
float &slide_threshold(Context &context, const Player &player) {
    return extra(context, player).slide_threshold;
}
std::uint16_t &wait_timer(Context &context) {
    try {
        return player_initialization::bind_wait_timer(context.task);
    } catch (const player_initialization::Error &) {
        missing("native_big_wait_timer");
    }
}
TaskHandle create_flag_task(Context &, const TaskHandle &) {
    missing("native_big_create_flag_task");
}
void setup_for_player(Context &context, const TaskWorkHandle &motion, std::uint8_t index) {
    const auto created = context.scheduler.create_element(2, 2, unrecovered_big_direct);
    if (!created || !created.task)
        return;
    auto allocation = arena(context).allocate(kDirectMotionBytes);
    if (!allocation) {
        (void)context.scheduler.destroy_task(created.task);
        return;
    }
    created.task->motion_work = allocation.work;
    store_child_index(context, created.task, index);
    // The source copies the parent's first three motion words into the new
    // motion work at +0x58: the player pointer word has no native identity
    // yet, so the typed speed words are copied and the pointer word stays
    // zero until the child callback that consumes it is recovered.
    const auto parent_motion = player_initialization::bind_existing_motion(context.task);
    const auto word_of = [](float value) {
        std::uint32_t word = 0;
        std::memcpy(&word, &value, sizeof(word));
        return word;
    };
    const std::array<std::uint32_t, 3> words{0, word_of(parent_motion->motion.speed.x),
                                             word_of(parent_motion->motion.speed.y)};
    for (unsigned word = 0; word < words.size(); ++word) {
        if (!arena(context).write(allocation.work, kCopiedWordsOffset + word * 4, &words[word],
                                  sizeof(words[word])))
            missing("native_big_setup_motion_copy");
    }
    (void)motion;
}
void get_rotation(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_big_get_rotation");
}
void get_acceleration(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_big_get_acceleration");
}
void get_speed(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_big_get_speed");
}
std::int32_t set_position(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_big_set_position");
}
void reset_position(Context &, Primary, const TaskWorkHandle &, const Player &) {
    missing("native_big_reset_position");
}
void set_motion(Context &context, const Player &player) {
    if (!context.players.big_motion_assets)
        missing("native_big_set_motion");
    animation::View view{physics(player), player_allocation(context, player)};
    animation::Runtime runtime{&arena(context), context.players.big_motion_assets->resources(),
                               &context.scene.objects};
    const auto result = animation::update(view, runtime, context.rendering.arithmetic());
    if (!result)
        missing("native_big_set_motion_failed");
}
void join_vertices(Context &context, Primary, const TaskWorkHandle &, const Player &player) {
    auto &join_mode = player_initialization::bind_join_vertex_mode(player);
    const auto mode = join_mode;
    auto &table = physics(player).animation_tail.join_table;
    if (!table)
        missing("native_big_weld_table_field");
    if (!*table)
        missing("native_big_weld_null_table");
    if (mode == 1) {
        if (!context.model_matrices)
            missing("native_big_join_vertices_model_matrices");
        if (!context.players.big_motion_assets)
            missing("native_big_join_vertices_motion_assets");
        if (!vertex_weld::run_active(**table, arena(context), context.scene, physics(player),
                                     *context.model_matrices, context.rendering.matrix_primitives(),
                                     context.players.big_motion_assets->resources(),
                                     context.players.weld_matrices,
                                     context.rendering.arithmetic()))
            missing("native_big_join_vertices_motion_source");
        return;
    }
    if (mode == 0) {
        vertex_weld::initialize(**table, arena(context), context.scene);
        join_mode = 1;
    } else {
        vertex_weld::restore(**table, arena(context), context.scene);
    }
}
void update_rod(Context &context, const TaskWorkHandle &) {
    const auto view = player_initialization::bind_primary_view(context.task);
    auto work = collision(context, context.task->primary_work);
    if (work->info.size() < 2)
        missing("native_big_rod_collision_info");
    auto &display = context.rendering;
    if (!display.push_current_matrix())
        missing("native_big_rod_matrix_capacity");
    if (view.rotation[2] != 0)
        display.rotate_current_z(view.rotation[2]);
    if (view.rotation[0] != 0)
        display.rotate_current_x(view.rotation[0]);
    if (view.rotation[1] != kHalfTurn)
        display.rotate_current_y(view.rotation[1]);
    auto &first = work->info[0].center;
    first = display.calculate_current_vector(first);
    const auto add = [&display](float left, float right) {
        return fidelity::ExactFloat(display.arithmetic(), left) + right;
    };
    first.x = add(first.x, view.position.x).rounded();
    first.y = add(first.y, view.position.y).rounded();
    first.z = add(first.z, view.position.z).rounded();
    auto &second = work->info[1].center;
    second = display.calculate_current_vector(second);
    second.x = add(second.x, first.x).rounded();
    second.y = add(second.y, first.y).rounded();
    second.z = add(second.z, first.z).rounded();
    display.pop_current_matrix();
}
bool check_view(Context &context, Primary view) {
    auto &display = context.rendering;
    view_check::Services services{[&display](const NinjaVector &point) {
        return display.calculate_current_point(point);
    }};
    constexpr float kViewRadius = 25.0f;
    return view_check::check_view(view.position, kViewRadius, display.view_check_state(), services,
                                  display.arithmetic());
}
void set_z_compare(Context &context, std::uint32_t mode) {
    context.rendering.set_depth_comparison(mode);
}
void reset_z_compare(Context &context) { context.rendering.restore_depth_comparison(); }
void select_palette(Context &context, std::int32_t value) {
    if (!context.display_palette)
        missing("native_big_display_palette_binding");
    context.display_palette(value);
}
void save_attributes(Context &context) {
    render_snapshot::save_attributes(DisplayContext{context}.render_state());
}
void on_attributes(Context &context, std::uint32_t mask, std::uint32_t attributes) {
    render_snapshot::on_attributes(DisplayContext{context}.render_state(), mask, attributes);
}
void load_attributes(Context &context) {
    render_snapshot::load_attributes(DisplayContext{context}.render_state());
}
void save_control(Context &context) {
    render_snapshot::save_control(DisplayContext{context}.render_state());
}
void set_control(Context &context, std::uint32_t value) {
    render_snapshot::set_control(DisplayContext{context}.render_state(), value);
}
void load_control(Context &context) {
    render_snapshot::load_control(DisplayContext{context}.render_state());
}
void push_current_frame(Context &context) {
    if (!context.rendering.push_current_matrix())
        missing("native_big_display_matrix_capacity");
}
void translate_to_collision_center(Context &context, const TaskWorkHandle &primary_work) {
    auto work = collision(context, primary_work);
    if (work->info.empty())
        missing("native_big_display_collision_record");
    const auto &center = work->info[0].center;
    context.rendering.translate_current_matrix(center.x, center.y, center.z);
}
void rotate(Context &context, Axis axis, std::uint16_t angle) {
    switch (axis) {
    case Axis::X:
        context.rendering.rotate_current_x(angle);
        break;
    case Axis::Y:
        context.rendering.rotate_current_y(angle);
        break;
    case Axis::Z:
        context.rendering.rotate_current_z(angle);
        break;
    default:
        missing("native_big_display_rotation_axis");
    }
}
void scale(Context &context, const NinjaVector &value) {
    context.rendering.scale_current_matrix(value.x, value.y, value.z);
}
void pop_frame(Context &context) { context.rendering.pop_current_matrix(); }
void select_body_textures(Context &context) {
    constexpr std::size_t kBig = 7;
    // BigDisplay selects texlist_big, the second BIG-family binding. The first
    // binding is FISHING; the source list pointer names the BIG archive.
    constexpr std::size_t kBigTextureBinding = 1;
    const auto &catalog = context.character_textures;
    if (!catalog.tables || catalog.count <= kBig)
        missing("native_big_display_texture_catalog");
    const auto &table = catalog.tables[kBig];
    if (!table.entries || table.count <= kBigTextureBinding)
        missing("native_big_display_big_texture_list");
    const auto &binding = table.entries[kBigTextureBinding];
    if (!binding.textures || binding.archive != std::string_view("BIG"))
        missing("native_big_display_big_texture_list");
    context.rendering.output().select_texture_list(*binding.textures);
}
void set_white_material(Context &context) { DisplayContext{context}.material(); }
void reset_material(Context &context) { context.rendering.reset_material(); }
std::uint16_t animation_mode(Context &, const Player &player) {
    auto &value = physics(player).animation_mode;
    if (!value)
        missing("native_big_display_animation_mode");
    return static_cast<std::uint16_t>(*value);
}
float animation_frame(Context &context, const Player &player) {
    animation::View view{physics(player), player_allocation(context, player)};
    auto fields = animation::detail::NativeAccess{}.state(view);
    if (!fields.frame)
        missing("native_big_display_animation_frame");
    return *fields.frame;
}
bool has_event_action(Context &context, const TaskWorkHandle &primary_work) {
    try {
        return event_actions::action_head(arena(context), primary_work) != nullptr;
    } catch (const event_actions::Error &) {
        missing("native_big_display_event_work");
    }
}
[[noreturn]] void draw_event_model(Context &) { missing("native_big_display_event_model"); }
[[noreturn]] void draw_edit_object(Context &, std::uint16_t) {
    missing("native_big_display_edit_mode");
}
namespace {
// NOTSA: imported-action adapter for the animated model owner.
class ImportedMotionView final : public animated_model::Motion {
  public:
    ImportedMotionView(const animation::Motion &motion, const animation::Resources &resources)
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
            missing("native_big_display_motion_keys");
        const auto &keys = resources_->key_arrays.at(*identity);
        if (!keys.bytes || offset + 4 > keys.byte_extent ||
            keys.offset + offset + 4 > keys.bytes->size())
            missing("native_big_display_motion_key_extent");
        std::memcpy(&result, keys.bytes->data() + keys.offset + offset, 4);
        return result;
    }

  private:
    const animation::Motion *motion_;
    const animation::Resources *resources_;
    const std::vector<animation::Node> &nodes() {
        if (!motion_->data.id)
            missing("native_big_display_motion_data");
        return resources_->node_arrays.at(*motion_->data.id);
    }
};
void submit_action(Context &context, character_pack::ResourceId root,
                   animated_model::Motion *motion, float frame) {
    if (!context.model_environment)
        missing("native_big_display_model_environment");
    object_draw::Context draw{context.rendering, *context.model_environment};
    // The source ds_ActionClip computes the scale magnitude and passes it, but
    // this build stores zero in CallbackModelScale before and after the draw,
    // so the canonical no-scale owner is the same arithmetic.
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
        missing("native_big_display_animation_table");
    }
    const auto &resource = content->records.at(animation).action;
    if (!animated_model::drawing_enabled(DisplayContext{context}.draw_state()))
        return;
    if (resource.status == animation::ResourceStatus::Unavailable)
        missing("native_big_display_action_" + resource.unavailable_reason);
    if (resource.status == animation::ResourceStatus::KnownNull) {
        submit_action(context, 0, nullptr, frame);
        return;
    }
    if (!context.players.big_motion_assets)
        missing("native_big_display_animation_runtime");
    const auto &resources = context.players.big_motion_assets->resources();
    const auto &action = resources.actions.at(resource.identity);
    if (!action.object.id || !action.motion.id) {
        submit_action(context,
                      action.object.id ? static_cast<character_pack::ResourceId>(*action.object.id) : 0,
                      nullptr, frame);
        return;
    }
    ImportedMotionView motion(resources.motions.at(*action.motion.id), resources);
    submit_action(context, static_cast<character_pack::ResourceId>(*action.object.id), &motion,
                  frame);
}
bool paused(Context &context) {
    const auto mode = context.bootstrap.game_mode;
    return mode == 16 || mode == 25;
}
void destroy(Context &, const TaskHandle &) { missing("native_big_destruct"); }
void update_held_task(Context &, const TaskWorkHandle &) { missing("native_big_held_task"); }
// NOTSA: native boundary for CharacterShadow; source seam declared in the Big core.
void character_shadow(Context &context, Primary task, const Player &player) {
    auto &state = physics(player);
    const auto field = [](auto &value, const char *boundary) -> auto & {
        if (!value)
            missing(boundary);
        return *value;
    };
    namespace shadow = sadx::character_shadow;
    shadow::ShadowWork work{
        field(state.shadow_angle_x, "native_big_shadow_angle_x"),
        field(state.shadow_angle_z, "native_big_shadow_angle_z"),
        state.shadow_attributes_top,
        field(state.shadow_attributes_bottom, "native_big_shadow_attributes_bottom"),
        field(state.shadow_top_y, "native_big_shadow_top_y"),
        field(state.shadow_bottom_y, "native_big_shadow_bottom_y"),
        field(state.shadow_prior_attributes_top, "native_big_shadow_prior_attributes_top"),
        field(state.shadow_prior_attributes_bottom, "native_big_shadow_prior_attributes_bottom"),
        field(state.shadow_scale, "native_big_shadow_scale")};
    const shadow::Body body{task.position.x, task.position.y, task.position.z,
                            task.rotation[1], task.player_index};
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
                missing("native_big_shadow_land_list");
            return {};
        }
        fidelity::ExactFloat horizontal_distance(const NinjaVector &) override {
            missing("native_big_shadow_distance");
        }
        shadow::ShadowHit get_zx_shadow(const NinjaVector &,
                                        const shadow::LandCandidate &) override {
            missing("native_big_shadow_water_polygon");
        }
        shadow::ShadowHit polygon_test(const NinjaVector &, const shadow::LandCandidate &) override {
            missing("native_big_shadow_polygon");
        }
        void splash() override { missing("native_big_shadow_splash"); }
        void ripple(std::uint8_t, const NinjaVector &,
                    const std::array<std::int32_t, 3> &) override {
            missing("native_big_shadow_ripple");
        }
        // NOTSA: native boundary for DrawCharacterShadow. The source draws the
        // common shadow blob through the late queue after selecting the common
        // texture list and composing the task position with the shadow angles.
        void draw_shadow() override {
            if (context.rendering.pending_logic_ticks() != 0)
                return;
            auto &arithmetic = context.rendering.arithmetic();
            const auto vertical =
                fidelity::ExactFloat(arithmetic, body.y) - kShadowDepthCull;
            if (vertical.compare(work.bottom_y) != X87Comparison::less)
                return;
            const auto difference =
                fidelity::ExactFloat(arithmetic, body.y) - work.bottom_y;
            auto gap = difference + 1.0f;
            // FABS clears the sign without quieting a signaling NaN.
            if (gap.is_negative())
                gap = -gap;
            const auto denominator = gap * kShadowFalloffPerUnit + 1.0f;
            const auto scale =
                (fidelity::ExactFloat(arithmetic, work.scale) / denominator).rounded();
            // SetRegularTexture selects the common list. An unloaded list is an
            // absent selection, as in the recovered Gamma shadow binding.
            if (context.texture_state && context.texture_state->common)
                context.rendering.output().select_texture_list(*context.texture_state->common);
            if (!context.rendering.push_current_matrix())
                missing("native_big_shadow_matrix_capacity");
            const auto lifted =
                (fidelity::ExactFloat(arithmetic, work.bottom_y) + kShadowGroundLift).rounded();
            context.rendering.translate_current_matrix(body.x, lifted, body.z);
            if (work.angle_z != 0)
                context.rendering.rotate_current_z(static_cast<std::uint16_t>(work.angle_z));
            if (work.angle_x != 0)
                context.rendering.rotate_current_x(static_cast<std::uint16_t>(work.angle_x));
            if (body.yaw != 0) {
                // The source tests the full word, then negates the low 16 bits.
                const auto angle =
                    static_cast<std::uint16_t>(-static_cast<std::uint16_t>(body.yaw));
                context.rendering.rotate_current_y(angle);
            }
            const auto flattened =
                (fidelity::ExactFloat(arithmetic, scale) * kShadowVerticalSquash).rounded();
            context.rendering.scale_current_matrix(scale, scale, flattened);
            draw_late();
            context.rendering.pop_current_matrix();
        }
        // A missing queued texture list returns and the caller pops. A ready
        // list allocates the type-1 late model node for the imported shadow
        // blob; the frame consumes the mesh after the matrix stack unwinds.
        void draw_late() {
            if (context.rendering.late_texture_list_not_ready())
                return;
            // BigActorAssets has no shadow object of its own; the common
            // object_shadow import lives in the Gamma actor content.
            if (!context.players.gamma_assets)
                missing("native_big_shadow_asset_owner");
            const auto shadow_object = context.players.gamma_assets->shadow_object;
            if (!shadow_object)
                missing("native_big_shadow_object");
            if (!context.model_environment)
                missing("native_big_shadow_environment");
            const auto model = context.scene.objects.object(*shadow_object).model;
            const auto environment = *context.model_environment;
            auto &display = context.rendering;
            const auto *list = context.texture_state ? context.texture_state->common : nullptr;
            auto draw_mesh = [&display, environment, model, list] {
                if (list)
                    display.output().select_texture_list(*list);
                object_draw::Context draw{display, environment};
                object_draw::draw_model(draw, model);
            };
            const auto queued = context.rendering.queue_late_model(
                model, kLateShadowFlags, kShadowSortBias, std::move(draw_mesh));
            if (!queued)
                missing("native_big_shadow_model_queue");
            if (queued.route != LateModelRoute::queued)
                missing("native_late_model_immediate");
        }
    } services(context, body, work);
    shadow::update(body, work, services, context.rendering.arithmetic());
}
void stand_tail(Context &, const TaskWorkHandle &) { missing("native_big_stand_tail"); }
character_pack::ObjectResource &equipment_object(Context &context, unsigned table_index) {
    if (table_index < 31 || table_index >= 37)
        missing("native_big_equipment_object_row");
    return context.scene.objects.object(assets(context).equipment_objects[table_index - 31]);
}
character_pack::ResourceId equipment_identity(Context &context, unsigned table_index) {
    if (table_index < 31 || table_index >= 37)
        missing("native_big_equipment_object_row");
    return assets(context).equipment_objects[table_index - 31];
}
character_pack::ResourceId equipment_model(Context &context, unsigned table_index) {
    if (table_index < 2 || table_index >= 4)
        missing("native_big_equipment_model_row");
    return assets(context).equipment_models[table_index - 2];
}
float &morph_amount(Context &context, const Player &player) {
    return extra(context, player).morph_amount;
}
bool check_morph(Context &, const TaskWorkHandle &) { missing("native_big_check_morph"); }
void morph_vertices(Context &, unsigned, float) { missing("native_big_morph_vertices"); }
TaskHandle create_child_task(Context &context, unsigned kind, std::int32_t level, std::uint8_t index) {
    TaskCallback callback = nullptr;
    std::uint32_t flags = 0;
    switch (kind) {
    case 0:
        flags = 2;
        callback = unrecovered_big_child_a;
        break;
    case 1:
        flags = 3;
        callback = unrecovered_big_child_b;
        break;
    case 2:
        flags = 2;
        callback = unrecovered_big_hud;
        break;
    default:
        missing("native_big_child_task_kind");
    }
    const auto created = context.scheduler.create_element(flags, level, callback);
    if (!created || !created.task)
        return {};
    store_child_index(context, created.task, index);
    return created.task;
}
TaskHandle create_lure_task(Context &, const TaskHandle &) { missing("native_big_lure_task"); }
} // namespace sadx::big_selection
