#include "cpu/crt_rand.hpp"
#include "engine/animated_model.hpp"
#include "engine/render_state_snapshot.hpp"
#include "engine/view_check.hpp"
#include "player/animation/animation_native_access.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/character_shadow.hpp"
#include "player/event_actions.hpp"
#include "player/event_face.hpp"
#include "player/event_model.hpp"
#include "player/face_morph.hpp"
#include "player/face_table.hpp"
#include "player/ground_acceleration.hpp"
#include "player/player_ground_physics.hpp"
#include "player/player_physics.hpp"
#include "player/player_physics_constants.hpp"
#include "player/player_reset_angle.hpp"
#include "player/player_scene_position_composition.hpp"
#include "player/player_vertex_weld.hpp"
#include "player/sonic_player_internal.hpp"
#include "player/sonic_player_seams.hpp"
#include "runtime/model_draw_environment.hpp"
#include "runtime/native_character_shadow_draw.hpp"
#include "runtime/native_sonic_context.hpp"
#include "runtime/native_sonic_fields.hpp"
#include "runtime/native_underwater_binding.hpp"
#include "runtime/object_draw_context.hpp"

namespace sadx::sonic {
void bind_editor_state(Context &context, editor::View state) {
    context.read_editor = [state] {
        return static_cast<std::int16_t>(state.mission_status);
    };
    context.read_forced = [state] {
        return static_cast<std::int16_t>(state.status);
    };
}

namespace {
[[noreturn]] void missing(const char *name) { throw Unavailable(name); }
template <class T> T &require(std::optional<T> &value, const char *name) {
    if (!value)
        missing(name);
    return *value;
}
template <class T> const T &require(const std::optional<T> &value, const char *name) {
    if (!value)
        missing(name);
    return *value;
}
// NOTSA: distinguish an observed null link from a released native owner.
template <class T> std::shared_ptr<T> lock_link(const std::weak_ptr<T> &link, const char *name) {
    auto value = link.lock();
    const std::weak_ptr<T> empty;
    if (!value && (link.owner_before(empty) || empty.owner_before(link)))
        missing(name);
    return value;
}
namespace shadow = sadx::character_shadow;
// CharacterShadow's action compare: two action words whose frames clear the
// collision hit state instead of entering the collision list. The first is the
// super-stand action the hold-brake branch requests; the second's meaning is
// not established.
constexpr std::uint16_t kSuperStandAction = 0x4b;
constexpr std::uint16_t kUnidentifiedSkipAction = 0x8f;
// The source clear keeps collision flag bits five through seven.
constexpr std::uint16_t kCollisionFlagKeep = 0xffe0;
// NOTSA: imported-action adapter for the body draw; the generated branch keeps
// its own allocation-backed view. Both carry the same key layout.
class SonicMotionView final : public animated_model::Motion {
  public:
    SonicMotionView(const animation::Motion &motion, const animation::Resources &resources)
        : imported_(&motion), resources_(&resources) {}
    SonicMotionView(const PlayerAnimationAllocatedMotion &motion, TaskWorkArena &arena)
        : generated_(&motion), arena_(&arena) {}
    std::uint32_t frame_count() override {
        if (imported_)
            return imported_->frame_count;
        if (!generated_->frame_count)
            missing("sonic_draw_motion_frame_count");
        return *generated_->frame_count;
    }
    std::uint16_t type() override {
        if (imported_)
            return imported_->type;
        if (!generated_->type)
            missing("sonic_draw_motion_type");
        return *generated_->type;
    }
    std::uint16_t interpolation() override {
        if (imported_)
            return imported_->input_function;
        if (!generated_->input_function)
            missing("sonic_draw_motion_layout");
        return *generated_->input_function;
    }
    bool has_keys(unsigned node, unsigned channel) override {
        if (imported_)
            return nodes().at(node).keys.at(channel).id.has_value();
        const auto reference = arena_->reference(data(), node * stride() + channel * 4);
        if (!reference)
            missing("sonic_draw_generated_key_reference");
        return bool(reference.work);
    }
    std::uint32_t key_count(unsigned node, unsigned channel) override {
        if (imported_)
            return nodes().at(node).counts.at(channel);
        std::uint32_t result;
        if (!arena_->read(data(), node * stride() + stride() / 2 + channel * 4, &result, 4))
            missing("sonic_draw_motion_count");
        return result;
    }
    std::uint32_t key_word(unsigned node, unsigned channel, unsigned key,
                           unsigned word) override {
        std::uint32_t result;
        const auto offset = std::size_t(key) * 16 + word * 4;
        if (imported_) {
            const auto identity = nodes().at(node).keys.at(channel).id;
            if (!identity)
                missing("sonic_draw_motion_keys");
            const auto &keys = resources_->key_arrays.at(*identity);
            if (!keys.bytes || offset + 4 > keys.byte_extent ||
                keys.offset + offset + 4 > keys.bytes->size())
                missing("sonic_draw_motion_key_extent");
            std::memcpy(&result, keys.bytes->data() + keys.offset + offset, 4);
        } else {
            const auto keys = arena_->reference(data(), node * stride() + channel * 4);
            if (!keys || !arena_->read(keys.work, offset, &result, 4))
                missing("sonic_draw_generated_keys");
        }
        return result;
    }

  private:
    const animation::Motion *imported_ = nullptr;
    const animation::Resources *resources_ = nullptr;
    const PlayerAnimationAllocatedMotion *generated_ = nullptr;
    TaskWorkArena *arena_ = nullptr;
    const std::vector<animation::Node> &nodes() {
        if (!imported_->data.id)
            missing("sonic_draw_motion_data");
        return resources_->node_arrays.at(*imported_->data.id);
    }
    unsigned stride() { return (interpolation() & 15U) == 3 ? 24 : 16; }
    TaskWorkHandle data() {
        if (!generated_->data || !*generated_->data)
            missing("sonic_draw_generated_data");
        return *generated_->data;
    }
};
// NOTSA: one body submit through the canonical animated-model owner. The owners
// are borrowed directly so a transient adapter need not retain the Context.
void submit_body_owners(native::Display &rendering, const native::ModelDrawEnvironment &environment,
                        sonic_model::ObjectId root, animated_model::Motion *motion,
                        float frame) {
    object_draw::Context draw{rendering, environment};
    animated_model::action_clip_no_scale(root, motion, frame, draw.animated(),
                                         DisplayContext{rendering}.draw_state(), draw);
}
void submit_body(Context &context, sonic_model::ObjectId root, animated_model::Motion *motion,
                 float frame) {
    if (!context.rendering)
        missing("sonic_display_rendering");
    if (!context.model_environment)
        missing("sonic_display_model_environment");
    submit_body_owners(*context.rendering, *context.model_environment, root, motion, frame);
}
// NOTSA: binds the shared event-model body to Sonic's display owners. It borrows
// the session players and renderer directly instead of retaining the transient
// per-callback Context, matching the fixed characteristic-effect adapters. The
// event node carries imported identity pairs, so the reached pose uses the same
// animated-model renderer as the installed table action.
class EventModelCalls final : public event_model::Services {
  public:
    EventModelCalls(native::PlayerSystem &players, native::Display &rendering,
                    const native::ModelDrawEnvironment &environment,
                    std::function<void(std::int32_t)> palette)
        : players_(players), rendering_(rendering), environment_(environment),
          palette_(std::move(palette)) {}
    void select_textures(texture_lifetime::List &list) override {
        rendering_.output().select_texture_list(list);
    }
    void select_light(std::int32_t light) override {
        if (!palette_)
            missing("sonic_draw_event_palette");
        palette_(light);
    }
    std::uint32_t motion_frame_count(character_pack::ResourceId motion) override {
        return find_motion(motion).frame_count;
    }
    void draw_pose(character_pack::ResourceId object, character_pack::ResourceId motion,
                   float frame, std::uint32_t flags) override {
        // late_Action and late_ActionMesh carry other queue flags; the reached
        // single PLON pose is the flag-zero late_ActionEx shape.
        if (flags != 0)
            missing("sonic_draw_event_flags");
        const auto &row = find_motion(motion);
        SonicMotionView view(row, motion_resources());
        submit_body_owners(rendering_, environment_, object, &view, frame);
    }
    [[noreturn]] void unrecovered(const char *reason) override { missing(reason); }

  private:
    const animation::Motion &find_motion(character_pack::ResourceId motion) {
        const auto &resources = motion_resources();
        const auto found = resources.motions.find(static_cast<std::size_t>(motion));
        if (found == resources.motions.end())
            missing("sonic_draw_event_motion");
        return found->second;
    }
    const animation::Resources &motion_resources() {
        if (!players_.sonic_animation_assets)
            missing("sonic_draw_event_assets");
        return players_.sonic_animation_assets->resources();
    }
    native::PlayerSystem &players_;
    native::Display &rendering_;
    const native::ModelDrawEnvironment &environment_;
    std::function<void(std::int32_t)> palette_;
};
// NOTSA: live owners for the jiggle child. They are copied from the creation
// callback so the task keeps working on later frames; the stack Context is never
// captured. The swing and deformation borrow the same owners the display uses.
class JiggleServices final : public sonic_model::JiggleCalls {
  public:
    JiggleServices(native::PlayerSystem &players, native::SonicModelAssets *model,
                   character_pack::SceneState *scene, NinjaMatrixPrimitives *matrices,
                   fidelity::Context &arithmetic, std::uint32_t *random_seed,
                   std::uint8_t player_index,
                   std::function<bool(const PlayerOrientation &, NinjaVector &)> to_global,
                   std::function<bool()> missed_frames)
        : players_(players), model_(model), scene_(scene), matrices_(matrices),
          arithmetic_(arithmetic), random_seed_(random_seed), player_index_(player_index),
          to_global_(std::move(to_global)), missed_frames_(std::move(missed_frames)),
          swing_services_(*this) {
        if (matrices_)
            math_ = std::make_unique<NinjaMath>(matrices_->source_math(arithmetic_));
    }
    sonic_model::JigglePlayer player(std::uint8_t index) override {
        auto &registry = players_.registry;
        if (index >= registry.primary.size())
            missing("sonic_jiggle_player_index");
        const auto &primary = registry.primary[index];
        if (!primary)
            return {};
        const auto &motion = registry.motion[index];
        if (!motion)
            missing("sonic_jiggle_player_motion");
        if (!primary->position)
            missing("sonic_jiggle_player_position");
        return {true, motion->motion.speed.y, *primary->position};
    }
    sonic_model::JiggleSwing camera_swing(const NinjaVector &position) override {
        auto &registry = players_.registry;
        if (player_index_ >= registry.primary.size() || !registry.primary[player_index_])
            missing("sonic_jiggle_swing_primary");
        if (!registry.motion[player_index_])
            missing("sonic_jiggle_swing_motion");
        sonic_model::JiggleSwingFacts facts;
        facts.orientation = registry.primary[player_index_]->orientation;
        facts.motion_speed = registry.motion[player_index_]->motion.speed;
        // The wind task is a global object created only by the stages that use
        // it; the preview has no wind owner, so the source sees a null windtp.
        facts.wind_present = false;
        if (player_index_ < registry.players.size() && registry.players[player_index_] &&
            registry.players[player_index_]->physics)
            facts.contact_normal =
                player_contact_direction(*registry.players[player_index_]->physics);
        (void)position; // consumed by the wind callee only when a wind task exists
        const auto result = sonic_model::compute_swing(facts, swing_services_);
        if (result.failure == sonic_model::JiggleSwingFailure::transform)
            missing("sonic_jiggle_swing_transform");
        if (result.failure == sonic_model::JiggleSwingFailure::vector_angle)
            missing("sonic_jiggle_swing_vector_angle");
        return result.swing;
    }
    void deform(const sonic_model::JiggleRotation &rotation) override {
        // The source runs the deformation only when no logic frame was missed.
        if (missed_frames_ && missed_frames_())
            return;
        if (!model_ || !scene_ || !matrices_)
            missing("sonic_jiggle_deformation");
        auto &geometry = scene_->geometry;
        const auto original = geometry.model(model_->quill_original_model());
        const auto deformed = geometry.model(model_->quill_deformed_model());
        auto &source_points = geometry.vector_words(original.points);
        auto &destination_points = geometry.vector_words(deformed.points);
        sonic_model::JiggleGeometry source{source_points.data(), original.vertex_count, nullptr,
                                           0};
        sonic_model::JiggleGeometry destination{destination_points.data(), deformed.vertex_count,
                                                nullptr, 0};
        if (original.normals && deformed.normals) {
            source.normals = geometry.vector_words(original.normals).data();
            source.normal_count = original.vertex_count;
            destination.normals = geometry.vector_words(deformed.normals).data();
            destination.normal_count = deformed.vertex_count;
        }
        const auto result = sonic_model::deform_quill_vertices(rotation, source, destination,
                                                               *matrices_, arithmetic_);
        if (result.failure != sonic_model::JiggleDeformFailure::none)
            missing("sonic_jiggle_deformation_transform");
    }
    // The Sonic_Jiggle_Main epilogue and Sonic_Jiggle_Delete write the model
    // word of SONIC_OBJECTS row 49. In the native scene that row is the
    // imported object identity and the values are record identities, never
    // source addresses.
    void set_quill_model_deformed() override { set_quill_model(true); }
    void set_quill_model_original() override { set_quill_model(false); }
    sonic_model::JiggleTrig &trig() override { return trig_; }
    fidelity::Context &arithmetic() override { return arithmetic_; }

  private:
    struct SwingServices final : sonic_model::JiggleSwingServices {
        explicit SwingServices(JiggleServices &owner) : owner(owner) {}
        bool to_global(const PlayerOrientation &orientation, NinjaVector &vector) override {
            if (!owner.to_global_)
                missing("sonic_jiggle_swing_transform");
            return owner.to_global_(orientation, vector);
        }
        std::uint32_t random() override {
            if (!owner.random_seed_)
                missing("sonic_jiggle_swing_random");
            return crt_rand_seed_6443bf(*owner.random_seed_);
        }
        fidelity::Context &arithmetic() override { return owner.arithmetic_; }
        JiggleServices &owner;
    };
    void set_quill_model(bool deformed) {
        if (!model_)
            missing(deformed ? "sonic_jiggle_quill_model" : "sonic_jiggle_quill_model_restore");
        model_->set_quill_model(deformed);
    }
    struct Trig final : sonic_model::JiggleTrig {
        explicit Trig(const std::unique_ptr<NinjaMath> &math) : math(math) {}
        const std::unique_ptr<NinjaMath> &math;
        float cosine(std::int32_t angle) override {
            if (!math)
                missing("sonic_jiggle_trig");
            return math->cos(angle);
        }
        float sine(std::int32_t angle) override {
            if (!math)
                missing("sonic_jiggle_trig");
            return math->sin(angle);
        }
    };
    native::PlayerSystem &players_;
    native::SonicModelAssets *model_;
    character_pack::SceneState *scene_;
    NinjaMatrixPrimitives *matrices_;
    fidelity::Context &arithmetic_;
    std::uint32_t *random_seed_;
    std::uint8_t player_index_;
    std::function<bool(const PlayerOrientation &, NinjaVector &)> to_global_;
    std::function<bool()> missed_frames_;
    std::unique_ptr<NinjaMath> math_;
    Trig trig_{math_};
    SwingServices swing_services_;
};
// NOTSA: the imported face-work declarations and the live player/scene owners for
// the shared CharacterInitializationEffect callbacks.
class EffectServices final : public character_initialization_effect::Calls {
  public:
    EffectServices(native::PlayerSystem &players, TaskScheduler &scheduler,
                   native::SonicModelAssets *model, character_pack::SceneState *scene,
                   fidelity::Context &arithmetic, std::uint32_t *random_seed)
        : players_(players), scheduler_(scheduler), model_(model), scene_(scene),
          arithmetic_(arithmetic), random_seed_(random_seed) {}
    character_initialization_effect::Handle object_slot(unsigned index) override {
        if (!model_)
            missing("character_initialization_effect_model");
        if (index < kFirstEffectSlot || index > kLastEffectSlot)
            missing("character_initialization_effect_object_slot");
        return model_->effect_object(index - kFirstEffectSlot);
    }
    character_initialization_effect::Handle motion_slot(unsigned index) override {
        if (!model_)
            missing("character_initialization_effect_model");
        if (index != 0)
            missing("character_initialization_effect_motion_slot");
        return model_->effect_motion();
    }
    void set_object_sibling(character_initialization_effect::Handle object,
                            character_initialization_effect::Handle sibling) override {
        if (!scene_)
            missing("character_initialization_effect_scene");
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
            missing("character_initialization_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("character_initialization_effect_event_arena");
        const auto arena = scheduler_.work_arena();
        if (!arena)
            missing("character_initialization_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("character_initialization_effect_event_work");
        event_face::Work work;
        if (!arena->read(event, kEventFaceOffset, &work, sizeof(work)))
            missing("character_initialization_effect_event_face");
        event_face::PinnedServices services{random_seed_};
        event_face::update(work, services);
        if (!arena->write(event, kEventFaceOffset, &work, sizeof(work)))
            missing("character_initialization_effect_event_face");
    }
    void store_player_face(unsigned index,
                           const character_initialization_effect::FaceWork *face) override {
        auto &registry = players_.registry;
        if (index >= registry.players.size() || !registry.players[index])
            missing("character_initialization_effect_player");
        auto &player = registry.players[index];
        if (!player->physics)
            missing("character_initialization_effect_player_physics");
        player->physics->face_work = face;
    }
    character_initialization_effect::EventFace event_face(unsigned index) override {
        auto &registry = players_.registry;
        // The executor's event face is playertwp[index]->ewp (taskwk +0x3c).
        if (index >= registry.primary.size() || !registry.primary[index] ||
            index >= registry.tasks.size() || !registry.tasks[index])
            missing("character_initialization_effect_player");
        const auto &task = registry.tasks[index];
        if (!task->primary_work)
            missing("character_initialization_effect_event_arena");
        const auto arena = scheduler_.work_arena();
        if (!arena)
            missing("character_initialization_effect_event_arena");
        const auto event = event_actions::event_work(*arena, task->primary_work);
        if (!event)
            missing("character_initialization_effect_event_work");
        std::array<std::uint8_t, 6> bytes{};
        if (!arena->read(event, kEventFaceOffset, bytes.data(), bytes.size()))
            missing("character_initialization_effect_event_face");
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
            missing("character_initialization_effect_scene");
        if (object == 0)
            missing("character_initialization_effect_face_morph_object");
        std::int16_t node_index = 0;
        try {
            face_morph::morph_face_objects(object, face, node_index, scene_->objects,
                                           scene_->geometry, scene_->geometry.pack(),
                                           arithmetic_);
        } catch (const std::exception &) {
            missing("character_initialization_effect_face_morph");
        }
    }

  private:
    static constexpr unsigned kFirstEffectSlot = 45, kLastEffectSlot = 47;
    static constexpr std::uint32_t kEventFaceOffset = 0x5c;
    native::PlayerSystem &players_;
    TaskScheduler &scheduler_;
    native::SonicModelAssets *model_;
    character_pack::SceneState *scene_;
    fidelity::Context &arithmetic_;
    std::uint32_t *random_seed_;
};
struct Binding {
    using Result = Reply;
    // NOTSA: a source helper borrows its dependency owner once, while separate
    // later helper calls may see a runtime binding replaced by a callback.
    Motion *captured_motion = nullptr;
    bool motion_pinned = false;
    // NOTSA: the one Motion view built from the borrowed session owners when the
    // caller supplies no complete Motion. Its referenced pieces outlive it here.
    std::optional<PlayerAccelerationRuntime> owned_acceleration;
    AirAccelerationCallees owned_air_callees;
    AirAccelerationConstants owned_air_constants{0.0f};
    std::optional<Motion> owned_motion;
    Motion *motion_dependencies() {
        if (motion_pinned)
            return captured_motion;
        if (context.motion)
            return context.motion;
        if (!context.rendering || !context.input_runtime)
            return nullptr;
        if (!owned_motion) {
            owned_acceleration.emplace();
            owned_acceleration->input = *context.input_runtime;
            if (context.bootstrap) {
                const auto &g = context.bootstrap->gravity;
                owned_acceleration->world_gravity = NinjaVector{g[0], g[1], g[2]};
            }
            auto *rendering = context.rendering;
            owned_air_callees.world_to_player = [rendering](const PlayerOrientation &orientation,
                                                            NinjaVector &vector,
                                                            fidelity::Context &fp) {
                return rendering->player_coordinates().world_to_player(orientation, vector, fp);
            };
            owned_motion.emplace(Motion{context.rendering->player_coordinates(),
                                        *owned_acceleration, owned_air_constants, owned_air_callees,
                                        player_floor_angle_constants(), player_inverse_math(),
                                        player_position_constants()});
        }
        return &*owned_motion;
    }
    struct MotionScope {
        Binding &binding;
        Motion *previous;
        bool pinned;
        explicit MotionScope(Binding &binding)
            : binding(binding), previous(binding.captured_motion), pinned(binding.motion_pinned) {
            binding.captured_motion = binding.motion_dependencies();
            binding.motion_pinned = true;
        }
        MotionScope(const MotionScope &) = delete;
        ~MotionScope() {
            binding.captured_motion = previous;
            binding.motion_pinned = pinned;
        }
    };
    MotionScope capture_motion() { return MotionScope(*this); }

    using Record = player_initialization::PlayerHandle;
    using Player = PlayerBorrow<player_initialization::Player>;
    Context &context;
    // NOTSA: source locals retain the callback argument and captured work views.
    const TaskHandle object;
    TaskWorkHandle primary_allocation, motion_allocation;
    std::shared_ptr<PlayerTaskState> primary_state;
    std::shared_ptr<PlayerMotionState> motion_state;
    Record captured;
    bool resolved = false;
    explicit Binding(Context &context) : context(context), object(context.task) {}
    TaskWorkArena &arena() {
        auto value = context.scheduler.work_arena();
        if (!value)
            missing("sonic_task_arena");
        return *value;
    }
    PlayerTaskState &task() {
        if (!primary_state) {
            if (!object || !object->primary_state || !object->primary_work)
                missing("sonic_primary_state");
            primary_state = object->primary_state;
            primary_allocation = object->primary_work;
        }
        return *primary_state;
    }
    std::shared_ptr<PlayerMotionState> world() {
        if (!motion_state) {
            motion_state = player_initialization::bind_existing_motion(object);
            motion_allocation = object->motion_work;
        }
        return motion_state;
    }
    Record resolve() {
        (void)world();
        if (!motion_allocation)
            missing("sonic_motion_work");
        const auto ref = arena().reference_view(motion_allocation, 0);
        if (!ref || ref.byte_offset)
            missing("sonic_motion_player_reference");
        if (!ref.work)
            return {};
        if (ref.work->released())
            missing("sonic_released_player");
        const auto found = context.players.registry.allocations.find(ref.work.get());
        if (found == context.players.registry.allocations.end())
            missing("sonic_player_allocation");
        auto value = found->second;
        if (value && value->motion && value->motion != world())
            missing("sonic_conflicting_motion");
        return value;
    }
    Result done(std::optional<std::uint32_t> value = {}) { return {value, {}}; }
    Player player(Site) {
        if (!resolved) {
            captured = resolve();
            resolved = true;
        }
        return {captured.get(), captured ? captured->physics.get() : nullptr};
    }
    Player player_unchecked() {
        return {captured.get(), captured ? captured->physics.get() : nullptr};
    }
    Player require_player(Site site) {
        auto value = player(site);
        if (!value || !value.physics)
            missing("sonic_player_physics");
        return value;
    }
    fidelity::Context &fp() { return context.arithmetic; }
    TaskScheduler &scheduler() { return context.scheduler; }
    PlayerOrientation &orientation() { return task().orientation; }
    std::uint8_t index() { return task().player_index; }
    void require_task(Site) { (void)task(); }
    void require_world(Site) { (void)world(); }
    void require_speed_frame(Site site) {
        require_task(site);
        require_world(site);
    }
    void require_dispatch_frame(Site site) { require_speed_frame(site); }
    void require_motion(Site, Operation = Operation::SetMotion) {
        if (!motion_dependencies())
            missing("sonic_motion_dependencies");
    }
    void entry() {
        if (!object)
            missing("sonic_task");
        (void)task();
        (void)world();
        captured = resolve();
        resolved = true;
        actor_current::set_primary(context.players.current, primary_allocation);
        actor_current::set_player(context.players.current,
                                  captured ? captured->allocation : TaskWorkHandle{});
    }
    void publish_super(std::uint8_t value) {
        actor_current::set_super_sonic(context.players.current, value);
    }
    std::uint8_t mode(Site) { return require(native_fields::primary(task()).mode, "sonic_mode"); }
    std::uint8_t mode_unchecked() {
        return require(native_fields::primary(task()).mode, "sonic_mode");
    }
    void mode(std::uint8_t value) { native_fields::primary(task()).mode = value; }
    std::uint8_t submode(Site) {
        return require(native_fields::primary(task()).submode, "sonic_submode");
    }
    std::uint8_t task_id(Site) {
        return require(native_fields::primary(task()).id, "sonic_task_id");
    }
    std::uint16_t control_timer(Site) {
        return require(native_fields::primary(task()).control_timer, "sonic_control_timer");
    }
    void control_timer(std::uint16_t value) {
        native_fields::primary(task()).control_timer = value;
    }
    std::uint8_t event_mode(Site) {
        if (!context.read_event_mode)
            missing("sonic_event_mode_binding");
        return context.read_event_mode();
    }
    void event_mode(std::uint8_t value) {
        if (!context.write_event_mode)
            missing("sonic_event_mode_store_binding");
        context.write_event_mode(value);
    }
    bool event_link(Site) {
        if (!context.read_event_link)
            missing("sonic_event_link_binding");
        return context.read_event_link();
    }
    std::uint16_t stage(Site) {
        if (!context.stage)
            missing("sonic_stage");
        return static_cast<std::uint16_t>(*context.stage);
    }
    std::uint8_t alternate(Site) {
        if (!context.alternate_model)
            missing("sonic_alternate_model");
        return *context.alternate_model;
    }
    std::int16_t editor(Site) {
        if (!context.read_editor)
            missing("sonic_check_edit_mode_editor");
        return context.read_editor();
    }
    std::int16_t forced(Site) {
        if (!context.read_forced)
            missing("sonic_check_edit_mode_forced");
        return context.read_forced();
    }
    PlayerParameters &parameters(const Player &p, Site) {
        if (!p || p.record->stage < player_initialization::Stage::ParametersCopied)
            missing("sonic_player_parameters");
        return p.record->parameters;
    }
    PlayerPhysicsState &physics(const Player &p) {
        if (!p || !p.physics)
            missing("sonic_player_physics");
        return *p.physics;
    }
    NinjaVector &speed(const Player &p) { return physics(p).motion.speed; }
    std::uint32_t attributes(const Player &p) { return physics(p).attributes; }
    std::uint16_t word(const Player &p, Word field, Site) {
        auto v = native_fields::player(physics(p));
        switch (field) {
#define U(field, name)                                                                             \
    case Word::field:                                                                              \
        return static_cast<std::uint16_t>(require(v.name, "sonic_" #field))
            U(Equipment, equipment);
            U(Flags, flags);
            U(JumpTimer, jump_timer);
            U(IdleTimer, idle_timer);
            U(Timer, timer);
            U(ReleaseTimer, release_timer);
            U(ReleasePhase, release_phase);
            U(RequestedAnimation, requested_animation);
            U(CurrentAnimation, current_animation);
            U(PreviousAnimation, previous_animation);
#undef U
        }
        missing("sonic_player_word");
    }
    void word(const Player &p, Word field, std::uint16_t value) {
        auto v = native_fields::player(physics(p));
        switch (field) {
#define U(field, name)                                                                             \
    case Word::field:                                                                              \
        v.name = value;                                                                            \
        return
#define I(field, name)                                                                             \
    case Word::field:                                                                              \
        v.name = static_cast<std::int16_t>(value);                                                 \
        return
            U(Equipment, equipment);
            U(Flags, flags);
            I(JumpTimer, jump_timer);
            U(IdleTimer, idle_timer);
            U(Timer, timer);
            I(ReleaseTimer, release_timer);
            I(ReleasePhase, release_phase);
            U(RequestedAnimation, requested_animation);
            U(CurrentAnimation, current_animation);
            U(PreviousAnimation, previous_animation);
#undef U
#undef I
        }
    }
    float charge(const Player &p, Site) {
        return require(native_fields::player(physics(p)).charge, "sonic_charge");
    }
    void charge(const Player &p, float value) { native_fields::player(physics(p)).charge = value; }
    TaskHandle moving_task(const Player &p, Site) {
        return require(native_fields::player(physics(p)).moving, "sonic_moving_task");
    }
    void held_task(const Player &p, TaskHandle value) {
        native_fields::player(physics(p)).held = std::move(value);
    }
    const NinjaVector &contact_direction(const Player &p, Site) {
        auto &contact = require(physics(p).contact_work, "sonic_contact_work");
        return require(native_fields::contact_direction(contact), "sonic_contact_direction");
    }
    const NinjaVector &floor_normal(const Player &p, Site) {
        return require(physics(p).floor_normal, "sonic_floor_normal");
    }
    std::uint32_t prior_attributes(const Player &p, Site) {
        return require(physics(p).prior_attributes, "sonic_previous_attributes");
    }
    void alignment(const Player &p, float value) { physics(p).dotp = value; }
    NinjaVector &world_speed() { return world()->motion.speed; }
    // PClearSpeed zeroes the motion-work speed and the playerwk
    // speed independently; both owners are present on the event path.
    void clear_speed(const Player &p, Site) {
        sadx::clear_speed(&world()->motion, &physics(p).motion);
    }
    std::int32_t &target_yaw() { return world()->target_yaw; }
    std::int32_t world_angle(unsigned axis, Site) {
        auto value = world();
        return require(native_fields::motion_angle(*value, axis), "sonic_motion_angle");
    }
    void world_angle(unsigned axis, std::int32_t value) {
        auto state = world();
        (native_fields::motion_angle(*state, axis)) = value;
    }
    const NinjaVector &world_gravity(Site) {
        require_motion(Site::GravityVector);
        return require(motion_dependencies()->acceleration.world_gravity, "sonic_world_gravity");
    }
    Player registered_player(std::uint8_t index, Site) {
        if (index >= context.players.registry.players.size())
            missing("sonic_registered_player_index");
        const auto &record = context.players.registry.players[index];
        return {record.get(), record ? record->physics.get() : nullptr};
    }
    NinjaVector &registered_speed(const Player &p, Site) { return speed(p); }
    NinjaVector moving_force(const TaskHandle &moving, Site) {
        NinjaVector vector;
        if (!arena().read(moving->force_work, 16, &vector, 12))
            missing("sonic_moving_force");
        return vector;
    }
    NinjaVector &registered_force(std::uint8_t index, Site, Site) {
        if (index >= context.players.registry.motion.size())
            missing("sonic_registered_motion_index");
        auto &motion = context.players.registry.motion[index];
        if (!motion)
            missing("sonic_registered_motion");
        return motion->motion.acceleration;
    }
    void require_collision_reference(Site) {
        if (!object || !primary_allocation)
            missing("sonic_collision_primary");
        auto ref = arena().reference(primary_allocation, 56);
        if (!ref)
            missing("sonic_collision_reference");
    }
    bool has_collision(Site site) {
        require_collision_reference(site);
        return static_cast<bool>(arena().reference(primary_allocation, 56).work);
    }
    std::shared_ptr<collision_component::Work> collision(Site site) {
        require_collision_reference(site);
        auto work = collision_component::component(arena(), primary_allocation);
        if (!work)
            missing("sonic_collision_component");
        return work;
    }
    using Collision = std::shared_ptr<collision_component::Work>;
    Collision infos(const Collision &work, Site) {
        if (!work)
            missing("sonic_collision_info");
        return work;
    }
    collision_component::Info *info(const Collision &work, std::int16_t index, Site) {
        if (index < 0 || static_cast<std::size_t>(index) >= work->info.size())
            missing("sonic_collision_info_index");
        return &work->info[index];
    }
    std::uint8_t damage(collision_component::Info *record, Site) { return record->damage; }
    void damage(collision_component::Info *record, std::uint8_t value) { record->damage = value; }
    std::uint32_t info_attributes(collision_component::Info *record, Site) {
        return record->attributes;
    }
    void info_attributes(collision_component::Info *record, std::uint32_t value) {
        record->attributes = value;
    }
    void center(collision_component::Info *record, NinjaVector value) { record->center = value; }
    NinjaVector &center(collision_component::Info *record) { return record->center; }
    std::uint16_t collision_flags(const Collision &work, Site) { return work->flags; }
    std::int16_t collision_index(const Collision &work, Site) { return work->own_number; }
    bool has_hit(const Collision &work, Site) {
        return static_cast<bool>(lock_link(work->other, "sonic_released_hit_collision"));
    }
    Collision required_hit(const Collision &work, Site, Site) {
        auto other = lock_link(work->other, "sonic_released_hit_collision");
        if (!other)
            missing("sonic_hit_collision");
        return other;
    }
    TaskHandle empty_actor() { return {}; }
    TaskHandle hit_actor(const Collision &work, Site read, Site task, Site primary) {
        return collision_actor(required_hit(work, read, task), read, task, primary);
    }
    TaskHandle collision_actor(const Collision &work, Site, Site, Site) {
        auto owner = lock_link(work->task, "sonic_released_collision_actor");
        if (!owner || !owner->primary_work || !owner->primary_state)
            missing("sonic_collision_actor");
        return owner;
    }
    PlayerTaskState &actor(const TaskHandle &owner) {
        if (!owner || !owner->primary_state)
            missing("sonic_actor_primary");
        return *owner->primary_state;
    }
    std::uint8_t actor_id(const TaskHandle &owner, Site) {
        return require(native_fields::primary(actor(owner)).id, "sonic_actor_id");
    }
    std::uint16_t actor_timer(const TaskHandle &owner, Site) {
        return require(native_fields::primary(actor(owner)).control_timer,
                       "sonic_actor_control_timer");
    }
    std::int32_t actor_counter(const TaskHandle &owner, Site) {
        return require(native_fields::primary(actor(owner)).counter, "sonic_actor_counter");
    }
    std::int32_t actor_angle(const TaskHandle &owner, unsigned axis, Site) {
        return actor(owner).orientation.angles[axis];
    }
    TaskHandle hit_task(const Collision &work, Site read, Site required, Site) {
        return lock_link(required_hit(work, read, required)->task,
                         "sonic_released_collision_actor");
    }
    NinjaVector position(Site) { return require(task().position, "sonic_position"); }
    NinjaVector position(const std::shared_ptr<const PlayerTaskState> &work, Site) {
        return require(work->position, "sonic_collision_position");
    }
    std::shared_ptr<const PlayerTaskState> collision_return(const Result &r, Site) {
        return r.task_work;
    }
    bool pad(bool held, Button button, Site, Site) {
        if (!context.button_masks || !context.pads)
            missing("sonic_controls");
        auto &[roll_mask, jump_mask, hold_mask, action_mask, pickup_mask] = *context.button_masks;
        const std::optional<std::uint32_t> *mask = nullptr;
        switch (button) {
        case Button::Roll:
            mask = &roll_mask;
            break;
        case Button::Jump:
            mask = &jump_mask;
            break;
        case Button::Hold:
            mask = &hold_mask;
            break;
        case Button::StageAction:
            mask = &action_mask;
            break;
        case Button::StagePickup:
            mask = &pickup_mask;
            break;
        }
        if (index() >= context.pads->records.size())
            missing("sonic_pad_index");
        const auto value = context.pads->records[index()].read_u32(
            held ? GameLogicController::held_offset : GameLogicController::pressed_offset);
        return (require(value, "sonic_pad_word") & require(*mask, "sonic_button_mask")) != 0;
    }
    Input input(Site site) {
        require_motion(site);
        std::int32_t angle = 0;
        const auto result = get_player_input(
            input_task_view(task()), motion_dependencies()->acceleration.input, fp(), &angle,
            nullptr, motion_dependencies()->acceleration.forced_angle);
        if (!result || !result.active)
            missing("sonic_get_player_input");
        return {*result.active, (result.outputs_written & 1) != 0, angle};
    }
    Result input_reply(bool active) { return done(active ? 1 : 0); }
    void require_angle(const Input &input, Site) {
        if (!input.angle_written)
            missing("sonic_input_angle");
    }
    // STUB: SONIC 0x43b9c0 PCheckHoldObject native collision/registry composition remains open
    Result hold(Site) { missing("sonic_get_hold"); }
    // STUB: SONIC 0x41bed0 FUN_0041bed0 native position composition remains open
    NinjaVector normal(Site) { missing("sonic_collision_normal"); }
    void attach_normal(Result &) {}
    double angle_units() {
        require_motion(Site::WallNormal);
        return motion_dependencies()->position_constants.angle_units;
    }
    double positive_factor() {
        require_motion(Site::WallNormal);
        return motion_dependencies()->position_constants.positive_factor;
    }
    std::uint8_t character(Site site) {
        require_motion(site);
        return require(motion_dependencies()->acceleration.input.current_character,
                       "sonic_current_character");
    }
    void require_value(const Result &r, Site, Operation = Operation::SetMotion) {
        if (!r.value)
            missing("sonic_callee_return");
    }
    void require_argument(const std::optional<std::uint32_t> &value, Site) {
        if (!value)
            missing("sonic_packed_action");
    }
    Result set_motion(Site site) {
        if (!context.animation)
            missing("sonic_set_motion");
        auto p = require_player(site);
        animation::View view{physics(p), p.record->allocation};
        const auto result = animation::update(view, *context.animation, fp());
        if (!result)
            missing("sonic_set_motion_failed");
        return done();
    }

    Result event_effect(Site) {
        calls::event_effect(context);
        return done();
    }
    Result upgrade_release(Site) { return done(calls::upgrade_release(context)); }
    Result play_sound(std::uint32_t id, Site) {
        calls::play_sound(context, id);
        return done();
    }
    Result play_attached_sound(std::uint32_t id, Site) {
        calls::play_attached_sound(context, id);
        return done();
    }
    Result stop_sound(std::uint32_t id, Site) {
        calls::stop_sound(context, id);
        return done();
    }
    Result drop_held(Site) {
        calls::drop_held(context);
        return done();
    }
    Result special_jump(Site) {
        calls::special_jump(context);
        return done();
    }
    Result special_jump_animation(Site) {
        calls::special_jump_animation(context);
        return done();
    }
    Result play_voice(Site) {
        calls::play_voice(context);
        return done();
    }
    Result wall_turn(Site) { return done(calls::wall_turn(context)); }
    Result notify_damage(std::uint8_t index, Site) {
        calls::notify_damage(context, index);
        return done();
    }
    Result stage_query(Site) { return done(calls::stage_query(context)); }
    Result stage_apply(std::uint8_t index, std::uint32_t value, Site) {
        calls::stage_apply(context, index, value);
        return done();
    }
    Result idle_animation(Site) {
        calls::idle_animation(context);
        return done();
    }
    Result bounce(Site) {
        calls::bounce(context);
        return done();
    }
    Result walk_animation(Site) {
        calls::walk_animation(context);
        return done();
    }
    Result find_collision(std::int32_t yaw, Site) {
        auto r = done();
        r.task_work = calls::find_collision(context, yaw);
        return r;
    }
    void event_camera(Site site) {
        calls::event_camera(context);
        (void)site;
    }
    [[noreturn]] void unrecovered(Site, Operation) { missing("sonic_unrecovered_body"); }
    struct ModelCalls final : sonic_model::Calls {
        Binding &binding;
        const Player &player;
        native::SonicModelAssets &model;
        ModelCalls(Binding &binding, const Player &player, native::SonicModelAssets &model)
            : binding(binding), player(player), model(model) {}
        void join_vertices() override {
            auto &mode =
                require(native_fields::player(binding.physics(player)).join_mode, "sonic_join_mode");
            binding.join_model_vertices(player, mode);
        }
        void initialize_collision() override {
            (void)collision_component::initialize(binding.arena(), binding.object,
                                                  binding.orientation().flags, model.collision(), 2, 0,
                                                  binding.fp());
        }
        void store_collision_extent() override {
            const auto collision =
                collision_component::component(binding.arena(), binding.primary_allocation);
            if (!collision || collision->info.empty())
                missing("sonic_model_collision_info");
            // playerwk+0x10c is parameters.rad: the 132-byte parameter block
            // starts at playerwk+0x9c (weight at +0x114 minus its offset 0x78).
            collision->info[0].a = player.record->parameters.rad;
        }
    };
    // NOTSA: live player and imported object owners for the direct-ahead sensors.
    // The source stores its 136-byte block in task->mwp; the typed fields live in
    // CollisionTaskWork and are not copied from the arena.
    struct DirectAheadCalls final : sonic_model::DirectAheadCalls {
        // The collision task runs after the parent callback returns, so this
        // owner borrows the session players/scheduler/scene directly.
        native::PlayerSystem &players;
        TaskScheduler &scheduler;
        character_pack::SceneState *scene;
        native::SonicModelAssets *model;
        explicit DirectAheadCalls(Context &context)
            : players(context.players), scheduler(context.scheduler), scene(context.scene),
              model(context.model) {}
        sonic_model::DirectAheadPlayer player(std::uint8_t index) override {
            auto &registry = players.registry;
            if (index >= registry.primary.size())
                missing("sonic_direct_ahead_player_index");
            const auto &primary = registry.primary[index];
            if (!primary)
                return {};
            const auto &motion = registry.motion[index];
            if (!motion)
                missing("sonic_direct_ahead_player_motion");
            return {true, primary->orientation.angles[1], motion->target_yaw};
        }
        std::uint8_t event_flag(std::uint8_t index) override {
            auto &registry = players.registry;
            if (index >= registry.tasks.size())
                missing("sonic_direct_ahead_player_index");
            // The source reads playertwp[index]->ewp (taskwk +0x3c), so borrow
            // the primary task's event owner rather than the playerwk block.
            const auto &task = registry.tasks[index];
            if (!task)
                missing("sonic_direct_ahead_player_task");
            const auto arena = scheduler.work_arena();
            if (!arena)
                missing("sonic_direct_ahead_task_arena");
            return event_actions::look_mode(*arena, task->primary_work);
        }
        std::array<std::int32_t, 3> &object_angles(sonic_model::ObjectId id) override {
            if (!scene)
                missing("sonic_direct_ahead_scene");
            return scene->objects.object(id).rotation;
        }
        sonic_model::ObjectId action_model() override {
            if (!model)
                missing("sonic_direct_ahead_model_assets");
            return model->action_model();
        }
    };
    struct ResourceCalls final : sonic_model::InitializationCalls {
        Binding &binding;
        const Player &player;
        native::SonicModelAssets &model;
        std::int16_t &join_mode;
        const TaskWorkHandle allocation;
        ResourceCalls(Binding &binding, const Player &player, native::SonicModelAssets &model,
                      std::int16_t &join_mode)
            : binding(binding), player(player), model(model), join_mode(join_mode),
              allocation(player.record->allocation) {}
        void load_textures(std::uint8_t character) override {
            auto &context = binding.context;
            if (!context.texture_state || !context.texture_services)
                missing("sonic_character_texture_owner");
            regular_textures::load_character(character, context.character_textures,
                                             *context.texture_state, *context.texture_services);
        }
        std::uint8_t metal() override { return binding.alternate(Site::InitializeAlternate); }
        void clear_free_word(unsigned index) override {
            // Native transport into the canonical playerwk free union. No
            // typed owner currently shadows these two source-written words.
            constexpr unsigned kFreeTailOffset = 148;
            const std::uint32_t zero = 0;
            if (!binding.arena().write(allocation, kFreeTailOffset + index * sizeof(zero), &zero,
                                       sizeof(zero)))
                missing("sonic_initialization_free_word");
        }
        std::uint8_t player_index() override { return binding.index(); }
        void load_collision_task(std::uint8_t index) override {
            (void)sonic_model::load_collision_task(
                model.state().direct_ahead, index, binding.scheduler(), binding.arena(),
                std::make_shared<DirectAheadCalls>(binding.context));
        }
        void set_motion() override {
            if (!binding.context.animation)
                missing("sonic_set_motion");
            animation::View view{binding.physics(player), allocation};
            const auto result = animation::update(view, *binding.context.animation, binding.fp());
            if (!result) {
                const auto text = "sonic_motion_phase_" +
                                  std::to_string(static_cast<unsigned>(result.phase)) + "_failure_" +
                                  std::to_string(static_cast<unsigned>(result.failure)) + ":" +
                                  result.unavailable_resource_reason;
                throw Unavailable(text.c_str());
            }
        }
        std::int16_t stage() override {
            if (!binding.context.stage)
                missing("sonic_stage");
            return *binding.context.stage;
        }
        std::uint16_t act() override {
            if (!binding.context.act)
                missing("sonic_act");
            return static_cast<std::uint16_t>(*binding.context.act);
        }
        character_pack::ObjectResource *join_target() override {
            return &model.objects().object(model.join_target());
        }
        void publish_join_table(PlayerJoinTable &table) override {
            binding.physics(player).animation_tail.join_table = &table;
        }
        void join_vertices() override { binding.join_model_vertices(player, join_mode); }
        void create_effect(unsigned flags) override {
            const auto callback =
                flags == 2 ? sonic_model::initialize_effect : sonic_model::initialize_jiggle;
            const auto task =
                sonic_model::create_initialization_task(binding.scheduler(), flags, 3, callback);
            if (!task)
                return;
            player_initialization::establish_zeroed_primary(binding.scheduler(), task);
            player_initialization::bind_primary_view(task).player_index = binding.index();
            // The source stores the prepared 32-byte effect work in the task's
            // motion field and the 64-byte jiggle spring work in its own motion
            // work; both typed owners borrow session services, never the Context.
            if (flags == 2) {
                auto work = std::make_shared<character_initialization_effect::TaskWork>();
                work->calls = std::make_shared<EffectServices>(
                    binding.context.players, binding.scheduler(), binding.context.model,
                    binding.context.scene, binding.context.arithmetic,
                    binding.context.random_seed);
                task->auxiliary_native_work = std::move(work);
            } else {
                auto work = std::make_shared<sonic_model::JiggleTaskWork>();
                work->allocation = task->motion_work;
                work->calls = std::make_shared<JiggleServices>(
                    binding.context.players, binding.context.model, binding.context.scene,
                    binding.context.matrix_primitives, binding.context.arithmetic,
                    binding.context.random_seed, binding.index(),
                    binding.context.convert_to_global,
                    [rendering = binding.context.rendering] {
                        return rendering && rendering->pending_logic_ticks() != 0;
                    });
                task->auxiliary_native_work = std::move(work);
            }
        }
        void install_callbacks() override {
            binding.object->destructor = sonic_model::destroy;
            if (!binding.context.display)
                missing("sonic_display_callback");
            binding.object->display = binding.context.display;
        }
    };
    struct CommonCalls final : sonic_model::CommonTailCalls {
        Binding &binding;
        const Player &player;
        std::int16_t &mode;
        CommonCalls(Binding &binding, const Player &player, std::int16_t &mode)
            : binding(binding), player(player), mode(mode) {}
        std::uint16_t status() override { return binding.orientation().flags; }
        std::uint8_t metal() override { return binding.alternate(Site::InitializeAlternate); }
        std::uint16_t equipment() override {
            return binding.word(player, Word::Equipment, Site::CommonAnimation);
        }
        sonic_model::ObjectId model_slot(unsigned index) override {
            // Only importer-declared export slots resolve; do not infer the
            // other slots from a similar object.
            if (binding.context.model) {
                if (const auto slot = binding.context.model->common_slot(index))
                    return *slot;
            }
            const auto boundary = "sonic_common_model_slot_" + std::to_string(index);
            throw Unavailable(boundary.c_str());
        }
        void join_vertices() override { binding.join_model_vertices(player, mode); }
    };
    void join_model_vertices(const Player &player, std::int16_t &mode) {
        const auto with_table = [&](auto operation) {
            auto &table = require(physics(player).animation_tail.join_table, "sonic_join_table");
            if (!table)
                missing("sonic_null_join_table");
            if (!context.scene)
                missing("sonic_character_scene");
            operation(*table, arena(), *context.scene);
        };
        const auto process_active = [&] {
            if (!context.model_matrices)
                missing("sonic_join_vertices_model_matrices");
            if (!context.matrix_primitives)
                missing("sonic_join_vertices_matrix_primitives");
            if (!context.players.sonic_animation_assets)
                missing("sonic_join_vertices_motion_assets");
            auto &table = require(physics(player).animation_tail.join_table, "sonic_join_table");
            if (!table)
                missing("sonic_null_join_table");
            if (!context.scene)
                missing("sonic_character_scene");
            if (!vertex_weld::run_active(*table, arena(), *context.scene, physics(player),
                                         *context.model_matrices, *context.matrix_primitives,
                                         context.players.sonic_animation_assets->resources(),
                                         context.players.weld_matrices, fp()))
                missing("sonic_join_vertices_motion_source");
        };
        vertex_weld::update_prefix(mode, process_active, [&] { with_table(vertex_weld::initialize); },
                                   [&] { with_table(vertex_weld::restore); });
    }
    void display() {
        auto p = require_player(Site::CommonTail);
        if (!primary_allocation)
            primary_allocation = object->primary_work;
        if (!primary_allocation)
            missing("sonic_display_primary");
        auto fields = native_fields::player(physics(p));
        auto primary = player_initialization::bind_primary_view(object);
        sonic_model::DisplayTask display_task{
            primary.rotation, primary.status,
            require(native_fields::primary(task()).control_timer,
                    "sonic_display_control_timer")};
        sonic_model::DisplayPlayer display_player{
            require(physics(p).animation_mode, "sonic_display_animation_mode"),
            require(fields.join_mode, "sonic_display_join_mode"),
            require(fields.requested_animation, "sonic_display_requested_animation"),
            require(fields.current_animation, "sonic_display_current_animation")};
        struct Calls final : sonic_model::DisplayCalls {
            Binding &binding;
            Player &player;
            sonic_model::DisplayPlayer &display_player;
            Calls(Binding &binding, Player &player, sonic_model::DisplayPlayer &display_player)
                : binding(binding), player(player), display_player(display_player) {}
            auto &rendering() {
                if (!binding.context.rendering)
                    missing("sonic_display_rendering");
                return *binding.context.rendering;
            }
            bool visible(const NinjaVector &position) override {
                auto &display = rendering();
                view_check::Services services{[&display](const NinjaVector &point) {
                    return display.calculate_current_point(point);
                }};
                constexpr float kViewRadius = 15.0f;
                return view_check::check_view(position, kViewRadius, display.view_check_state(),
                                              services, display.arithmetic());
            }
            void set_depth_comparison(std::uint32_t mode) override {
                rendering().set_depth_comparison(mode);
            }
            void restore_depth_comparison() override { rendering().restore_depth_comparison(); }
            void save_constant_attributes() override {
                render_snapshot::save_attributes(DisplayContext{rendering()}.render_state());
            }
            void on_constant_attributes(std::uint32_t and_mask, std::uint32_t or_mask) override {
                render_snapshot::on_attributes(DisplayContext{rendering()}.render_state(), and_mask,
                                               or_mask);
            }
            void load_constant_attributes() override {
                render_snapshot::load_attributes(DisplayContext{rendering()}.render_state());
            }
            void save_control3d() override {
                render_snapshot::save_control(DisplayContext{rendering()}.render_state());
            }
            void set_control3d(std::uint32_t value) override {
                render_snapshot::set_control(DisplayContext{rendering()}.render_state(), value);
            }
            void load_control3d() override {
                render_snapshot::load_control(DisplayContext{rendering()}.render_state());
            }
            void set_white_material() override { DisplayContext{rendering()}.material(); }
            void reset_material() override { rendering().reset_material(); }
            void set_palette(std::int32_t value) override {
                if (!binding.context.display_palette)
                    missing("sonic_display_palette");
                binding.context.display_palette(value);
            }
            std::uint8_t super_sonic() override {
                return actor_current::read_super_sonic(binding.context.players.current);
            }
            std::uint8_t metal() override {
                return binding.context.alternate_model ? *binding.context.alternate_model : 0;
            }
            sonic_model::ObjectId root_sibling() override {
                if (!binding.context.model)
                    missing("sonic_display_model");
                const auto &model = *binding.context.model;
                return model.objects().object(model.root()).sibling;
            }
            sonic_model::ObjectId cached_sibling() override {
                if (!binding.context.model)
                    missing("sonic_display_model");
                return binding.context.model->state().model_sibling;
            }
            void store_cached_sibling(sonic_model::ObjectId value) override {
                if (!binding.context.model)
                    missing("sonic_display_model");
                binding.context.model->state().model_sibling = value;
            }
            void publish_weld_table() override {
                if (!binding.context.model)
                    missing("sonic_display_model");
                binding.physics(player).animation_tail.join_table =
                    &binding.context.model->state().joins;
            }
            void store_weld_destination(sonic_model::ObjectId value) override {
                if (!binding.context.model)
                    missing("sonic_display_model");
                auto &rows = binding.context.model->state().joins.rows;
                if (rows.size() <= 11)
                    missing("sonic_display_weld_row");
                rows[11].destination_object = &binding.context.model->objects().object(value);
            }
            void join_vertices() override {
                binding.join_model_vertices(player, display_player.join_mode);
            }
            void select_texture(std::uint16_t animation) override {
                constexpr unsigned kSonic = 0;
                constexpr std::uint16_t kSuperFirst = 0x86, kSuperLast = 0x91;
                if (animation >= kSuperFirst && animation <= kSuperLast)
                    missing("sonic_display_super_texture_list");
                const auto &catalog = binding.context.character_textures;
                if (!catalog.tables || catalog.count <= kSonic)
                    missing("sonic_display_texture_catalog");
                const auto &table = catalog.tables[kSonic];
                if (!table.entries || table.count == 0 || !table.entries[0].textures ||
                    table.entries[0].archive != std::optional<std::string_view>("SONIC"))
                    missing("sonic_display_sonic_texture_list");
                rendering().output().select_texture_list(*table.entries[0].textures);
            }
            void clear_free_word(unsigned index) override {
                // NOTSA: SonicDisplay reaches Sonic_MorphStretchyFeet through the
                // display body; its non-stretch path zeroes the same playerwk
                // free-union words (0x94/0x98) that Sonic initialization clears
                // via clear_free_word(0/1), so write the playerwk allocation,
                // never the smaller task work block.
                constexpr unsigned kFreeTailOffset = 148;
                const std::uint32_t zero = 0;
                if (!binding.arena().write(player.record->allocation,
                                           kFreeTailOffset + index * sizeof(zero), &zero,
                                           sizeof(zero)))
                    missing("sonic_display_free_word");
            }
            void morph_stretchy_feet() override { missing("sonic_morph_stretchy_feet"); }
            void restore_original_foot_models() override {
                // The non-stretch branch stores the imported original feet models
                // into source slots 16 and 21. The pack imports no stretch variant,
                // and Sonic_MorphStretchyFeet is the only recovered writer of those
                // slots, so the native object records already hold the value the
                // source writes. Slot declarations would make this a same-value
                // store; without them there is no different value to publish.
            }
            void push_matrix() override {
                if (!rendering().push_current_matrix())
                    missing("sonic_display_matrix_capacity");
            }
            void pop_matrix() override { rendering().pop_current_matrix(); }
            NinjaVector collision_center() override {
                auto work = binding.collision(Site::CommonTail);
                if (!work || work->info.empty())
                    missing("sonic_display_collision_record");
                return work->info[0].center;
            }
            void translate(const NinjaVector &value) override {
                rendering().translate_current_matrix(value.x, value.y, value.z);
            }
            void rotate_z(std::uint16_t angle) override {
                rendering().rotate_current_z(angle);
            }
            void rotate_x(std::uint16_t angle) override {
                rendering().rotate_current_x(angle);
            }
            void rotate_y(std::uint16_t angle) override {
                rendering().rotate_current_y(angle);
            }
            void scale(const NinjaVector &value) override {
                rendering().scale_current_matrix(value.x, value.y, value.z);
            }
            bool has_event_action() override {
                return event_actions::action_head(binding.arena(), binding.object->primary_work) !=
                       nullptr;
            }
            std::uint8_t hand_pose_flags() override { missing("sonic_display_hand_pose"); }
            void draw_event_model() override {
                auto &context = binding.context;
                if (!context.rendering)
                    missing("sonic_display_rendering");
                if (!context.model_environment)
                    missing("sonic_display_model_environment");
                // SonicDisplay's event branch calls the shared event-model
                // wrapper, which supplies PaletteLightType to the body; the
                // wrapper supplies the light, not this adapter.
                event_model::Inputs inputs;
                inputs.missed_frames = context.rendering->pending_logic_ticks() != 0;
                inputs.loop_count = context.rendering->logic_increment();
                EventModelCalls calls{context.players, *context.rendering,
                                      *context.model_environment, context.display_palette};
                event_model::draw_event_model(binding.arena(), binding.object->primary_work, calls,
                                              inputs);
            }
            animation::detail::NativeAccess::StateFields animation_fields() {
                animation::View view{binding.physics(player), player.record->allocation};
                return animation::detail::NativeAccess{}.state(view);
            }
            float frame() { return require(animation_fields().frame, "sonic_display_frame"); }
            void draw_special_body() override {
                const auto drawing =
                    DisplayContext{rendering()}.draw_state();
                if (!animated_model::drawing_enabled(drawing))
                    return;
                auto &buffer = require(animation_fields().buffer, "sonic_display_buffer");
                if (!buffer) {
                    submit_body(binding.context, 0, nullptr, frame());
                    return;
                }
                const auto &action = *buffer;
                if (!action.object || !action.motion)
                    missing("sonic_display_generated_header");
                if (!action.object->id || !*action.motion) {
                    submit_body(binding.context,
                                action.object->id ? static_cast<sonic_model::ObjectId>(
                                                        *action.object->id)
                                                  : 0,
                                nullptr, frame());
                    return;
                }
                SonicMotionView motion(**action.motion, binding.arena());
                submit_body(binding.context, static_cast<sonic_model::ObjectId>(*action.object->id),
                            &motion, frame());
            }
            void draw_body(std::uint16_t animation) override {
                if (!binding.context.players.sonic_animation_assets)
                    missing("sonic_display_animation_assets");
                animation::View view{binding.physics(player), player.record->allocation};
                const animation::Table *content;
                try {
                    content = &animation::detail::NativeAccess{}.table(view, animation::Phase::None);
                } catch (const animation::Stop &) {
                    missing("sonic_display_animation_table");
                }
                const auto found = content->records.find(animation);
                if (found == content->records.end())
                    missing("sonic_display_animation_row");
                const auto &resource = found->second.action;
                if (!animated_model::drawing_enabled(
                        DisplayContext{rendering()}.draw_state()))
                    return;
                if (resource.status == animation::ResourceStatus::Unavailable) {
                    const auto text = "sonic_display_action_" + resource.unavailable_reason;
                    missing(text.c_str());
                }
                const auto frame_value = frame();
                if (resource.status == animation::ResourceStatus::KnownNull) {
                    submit_body(binding.context, 0, nullptr, frame_value);
                    return;
                }
                const auto &resources =
                    binding.context.players.sonic_animation_assets->resources();
                const auto action_row = resources.actions.find(resource.identity);
                if (action_row == resources.actions.end())
                    missing("sonic_display_action_resource");
                const auto &action = action_row->second;
                if (!action.object.id || !action.motion.id) {
                    submit_body(binding.context,
                                action.object.id ? static_cast<sonic_model::ObjectId>(
                                                       *action.object.id)
                                                 : 0,
                                nullptr, frame_value);
                    return;
                }
                const auto motion_row = resources.motions.find(*action.motion.id);
                if (motion_row == resources.motions.end())
                    missing("sonic_display_motion_resource");
                SonicMotionView motion(motion_row->second, resources);
                submit_body(binding.context,
                            static_cast<sonic_model::ObjectId>(*action.object.id), &motion,
                            frame_value);
            }
            void draw_light_dash_model() override { missing("sonic_display_light_dash"); }
            bool paused() override {
                if (!binding.context.game_mode)
                    missing("sonic_display_game_mode");
                return *binding.context.game_mode == 16 || *binding.context.game_mode == 25;
            }
            // The paused display branch is the same DrawCharacterShadow body.
            void draw_shadow() override { binding.draw_character_shadow(player); }
        };
        Calls calls(*this, p, display_player);
        sonic_model::display(calls, display_task, display_player, primary.position);
    }
    // NOTSA: bind the source playerwk shadow fields at their consumption
    // boundary; the returned record borrows the canonical native owner.
    shadow::ShadowWork shadow_work(PlayerPhysicsState &state) {
        const auto field = [](auto &value, const char *boundary) -> auto & {
            if (!value)
                missing(boundary);
            return *value;
        };
        return {field(state.shadow_angle_x, "sonic_shadow_angle_x"),
                field(state.shadow_angle_z, "sonic_shadow_angle_z"),
                state.shadow_attributes_top,
                field(state.shadow_attributes_bottom, "sonic_shadow_attributes_bottom"),
                field(state.shadow_top_y, "sonic_shadow_top_y"),
                field(state.shadow_bottom_y, "sonic_shadow_bottom_y"),
                field(state.shadow_prior_attributes_top, "sonic_shadow_prior_attributes_top"),
                field(state.shadow_prior_attributes_bottom,
                      "sonic_shadow_prior_attributes_bottom"),
                field(state.shadow_scale, "sonic_shadow_scale")};
    }
    // NOTSA: the shared native DrawCharacterShadow body; both CharacterShadow's
    // service and SonicDisplay's paused branch use it. Sonic has no shadow
    // object of its own, so the common import is borrowed from the Gamma actor
    // content.
    void draw_shadow_blob(const shadow::Body &body, shadow::ShadowWork &work) {
        if (!context.rendering)
            missing("sonic_shadow_rendering");
        if (!context.scene)
            missing("sonic_shadow_scene");
        const native::CharacterShadowDraw draw{
            *context.rendering,
            context.texture_state,
            context.scene->objects,
            context.model_environment,
            context.players.gamma_assets
                ? context.players.gamma_assets->shadow_object
                : std::optional<character_pack::ResourceId>{}};
        native::draw_character_shadow(draw, body, work);
    }
    void draw_character_shadow(const Player &p) {
        auto &state = physics(p);
        auto work = shadow_work(state);
        const auto view = player_initialization::bind_primary_view(object);
        const shadow::Body body{view.position.x, view.position.y, view.position.z,
                                view.rotation[1], view.player_index};
        draw_shadow_blob(body, work);
    }
    // NOTSA: native boundary for CharacterShadow; the source seam is the shared
    // owner's Services. The selection path has no loaded land table.
    void apply_character_shadow(const Player &p) {
        auto &state = physics(p);
        auto work = shadow_work(state);
        const auto view = player_initialization::bind_primary_view(object);
        const shadow::Body body{view.position.x, view.position.y, view.position.z,
                                view.rotation[1], view.player_index};
        struct Product final : shadow::Services {
            Binding &binding;
            const shadow::Body &body;
            shadow::ShadowWork &work;
            Product(Binding &binding, const shadow::Body &body, shadow::ShadowWork &work)
                : binding(binding), body(body), work(work) {}
            // A loaded land table takes the unrecovered walk instead of
            // inventing ground on the selection path.
            shadow::LandCandidates list_land(const NinjaVector &, float) override {
                if (binding.context.land_candidate_count > 0)
                    missing("sonic_shadow_land_list");
                return {};
            }
            fidelity::ExactFloat horizontal_distance(const NinjaVector &) override {
                missing("sonic_shadow_distance");
            }
            shadow::ShadowHit get_zx_shadow(const NinjaVector &,
                                            const shadow::LandCandidate &) override {
                missing("sonic_shadow_water_polygon");
            }
            shadow::ShadowHit polygon_test(const NinjaVector &,
                                           const shadow::LandCandidate &) override {
                missing("sonic_shadow_polygon");
            }
            void splash() override { missing("sonic_shadow_splash"); }
            void ripple(std::uint8_t, const NinjaVector &,
                        const std::array<std::int32_t, 3> &) override {
                missing("sonic_shadow_ripple");
            }
            void draw_shadow() override { binding.draw_shadow_blob(body, work); }
        } services(*this, body, work);
        shadow::update(body, work, services, fp());
    }
    // Source inline after CharacterShadow: clear hit_num, hit_cwp and the low
    // collision flag bits for the frames that skip the collision list.
    void clear_collision_hits() {
        auto work = collision(Site::CommonTail);
        work->other_number = -1;
        work->other.reset();
        work->flags &= kCollisionFlagKeep;
    }
    void enter_collision_list() {
        if (!context.collision_entries)
            missing("sonic_collision_entries");
        const auto view = player_initialization::bind_primary_view(object);
        auto work = collision(Site::CommonTail);
        (void)collision_component::enter_list(
            *context.collision_entries, work, view.status,
            static_cast<std::int16_t>(stage(Site::CommonTail)));
    }
    // SET_COLLI_RANGE stores njScalor(playerwk spd) + player_parameter.height.
    void set_collision_range(const Player &p) {
        auto work = collision(Site::CommonTail);
        auto &arithmetic = fp();
        const auto &velocity = speed(p);
        const auto length = fidelity::ExactFloat::retained(
            arithmetic, fidelity::ExactFloat::vector_length_return(
                            arithmetic, velocity.x, velocity.y, velocity.z));
        const auto range =
            (length + fidelity::ExactFloat(arithmetic,
                                           parameters(p, Site::CommonTail).height))
                .rounded();
        work->range = range;
    }
    // NOTSA: native boundary for RunUnderwaterStuff; the shared product owner
    // is native::run_underwater.
    void run_underwater_tail(const Player &p) {
        if (!captured)
            missing("sonic_underwater_player");
        if (!context.rendering)
            missing("sonic_underwater_rendering");
        const auto view = player_initialization::bind_primary_view(object);
        native::run_underwater(context.players, *context.rendering, object, view,
                               physics(p), captured);
    }
    void initialize_model(Site site) {
        if (!context.model)
            missing("sonic_model_graph");
        auto &model = *context.model;
        const auto p = player_unchecked();
        auto &state = physics(p);
        auto fields = native_fields::player(state);
        auto primary = native_fields::primary(task());
        ModelCalls calls(*this, p, model);
        // The join mode reference is bound before the resource loader runs, as
        // the source reads one live playerwk word; a reentrant loader that swaps
        // the player record must not retarget it (scenario 6).
        auto &join_mode = player_initialization::bind_join_vertex_mode(captured);
        sonic_model::Player view{require(state.animation_tail.join_table, "sonic_join_table"),
                                 join_mode,
                                 require(fields.idle_timer, "sonic_idle_timer"),
                                 require(primary.mode, "sonic_mode")};
        sonic_model::initialize_prefix(model.state(), model.objects(), model.attach(), model.root(),
                                       view, site == Site::InitializeAlternateModel, calls);
        ResourceCalls resources(*this, p, model, join_mode);
        sonic_model::initialize_resources(model.state(), resources);
        // The initialize branch falls through to the same PSetMotion/tail as
        // every other non-initialize mode.
        common_tail_with(Site::CommonTail, join_mode);
    }
    // NOTSA: the shared post-dispatch tail (model links, collision
    // center, display, held task, free-byte shift, CharacterShadow, collision
    // list/range and underwater) in source order. The caller has already run
    // the head PSetMotion.
    void common_tail(Site site) {
        common_tail_with(site, player_initialization::bind_join_vertex_mode(captured));
    }
    void common_tail_with(Site site, std::int16_t &join_mode) {
        if (!context.model)
            missing("sonic_model_graph");
        auto &model = *context.model;
        auto p = require_player(site);
        auto &state = physics(p);
        auto fields = native_fields::player(state);
        CommonCalls common(*this, p, join_mode);
        sonic_model::update_common_model_links(model.objects(), common);
        // Source order after the shared model links: the Metal-only loop latch
        // precedes the collision center and the display call. The latch writes
        // two playerwk words and a shared sound latch that have no native owner,
        // so Metal stops explicitly instead of skipping the branch.
        if (context.alternate_model && *context.alternate_model)
            missing("sonic_metal_loop_tail");
        // FUN_004915f0: the collision center is recovered and runs before display.
        (void)detail::update_collision_center(*this);
        // SonicDisplay is the shared common-tail draw; the source calls it from
        // the exec path and installs the same function as the display callback.
        display();
        // The common tail continues with the held-task update, the free-byte
        // shift, CharacterShadow, the collision list and underwater. The held
        // task is null on the selection path.
        if (fields.held && *fields.held)
            missing("sonic_held_task");
        auto &free_byte = state.free_work_shift_byte;
        free_byte = static_cast<std::uint8_t>(free_byte << 1);
        apply_character_shadow(p);
        // The super-stand and one unidentified action word, plus the six ice
        // modes, clear the hit state instead of entering the list.
        const auto action = word(p, Word::CurrentAnimation, site);
        const auto current_mode = mode(site);
        const bool skip_collision =
            action == kSuperStandAction || action == kUnidentifiedSkipAction ||
            (current_mode >= static_cast<std::uint8_t>(Mode::IceWait) &&
             current_mode <= static_cast<std::uint8_t>(Mode::IceClimb));
        if (skip_collision) {
            clear_collision_hits();
        } else {
            enter_collision_list();
            set_collision_range(p);
        }
        run_underwater_tail(p);
    }
    void character_id(std::uint8_t value) { task().character_id = value; }
    void initialize(Site) {
        if (!context.parameters || !context.events)
            missing("sonic_initialization_inputs");
        player_initialization::NativeAccess access(*context.parameters, *context.events,
                                                   context.auxiliary);
        auto motion = world();
        try {
            player_initialization::initialize(index(), object, motion, scheduler(),
                                              context.players.registry, access, fp(), captured);
            resolved = true;
        } catch (...) {
            resolved = true;
            throw;
        }
    }
    void bind_animation(const Player &p, Site) {
        if (!context.animation_table || !*context.animation_table)
            missing("sonic_animation_table");
        native_fields::animation_table(physics(p).animation_tail) = *context.animation_table;
    }
    TaskCallback callback(Operation op, Site) {
        auto cb = op == Operation::SpinEffect      ? context.spin_effect
                  : op == Operation::ReleaseEffect ? context.release_effect
                                                   : context.release_destructor;
        if (!cb)
            missing(op == Operation::SpinEffect      ? "sonic_spin_effect"
                    : op == Operation::ReleaseEffect ? "sonic_release_effect"
                                                     : "sonic_release_destructor");
        return cb;
    }
    void check_creation(const TaskResult &result, Site) {
        if (!result && result.failure != TaskFailure::SourcePoolExhausted)
            missing("sonic_effect_creation");
    }
    void effect_counter(const TaskHandle &owner, std::int32_t value, Site) {
        if (!owner->primary_work)
            missing("sonic_effect_primary");
        if (owner->primary_state)
            native_fields::primary(*owner->primary_state).counter = value;
        else if (!arena().write(owner->primary_work, 12, &value, 4))
            missing("sonic_effect_counter");
    }
    void effect_primary(const TaskHandle &owner, Site) {
        if (!object || !primary_allocation ||
            !arena().set_reference(owner->auxiliary_work, 0, primary_allocation))
            missing("sonic_effect_primary_reference");
    }
    void effect_player(const TaskHandle &owner, const Player &p, Site) {
        if (!p.record->allocation ||
            !arena().set_reference(owner->auxiliary_work, 4, p.record->allocation))
            missing("sonic_effect_player_reference");
    }
    void effect_speed(const TaskHandle &owner, float value, Site) {
        if (!arena().write(owner->auxiliary_work, 8, &value, 4))
            missing("sonic_effect_saved_speed");
    }
    PlayerCoordinates &coordinates() {
        require_motion(Site::CopyTransform);
        return motion_dependencies()->coordinates;
    }
    void coordinate_result(const CoordinateResult &result, Site) {
        if (!result)
            missing("sonic_coordinate_transform");
    }
    void world_to_player(NinjaVector &vector, Site site) {
        coordinate_result(coordinates().world_to_player(orientation(), vector, fp()), site);
    }
    void task_to_world(NinjaVector &vector, Site site) {
        if (context.convert_to_global) {
            if (!context.convert_to_global(orientation(), vector))
                missing("sonic_coordinate_transform");
            return;
        }
        coordinate_result(coordinates().task_to_world(&orientation(), vector, fp()), site);
    }
    NormalAngles floor_angles(const NinjaVector &normal, Site site) {
        require_motion(site);
        auto result = floor_normal_angles(normal, motion_dependencies()->floor_constants,
                                          motion_dependencies()->inverse, fp());
        if (!result.angles || result.failure != CrtAsinFailure::none)
            missing("sonic_floor_angles");
        return *result.angles;
    }
    std::array<std::int16_t, 2> raw_axes(Site site) {
        require_motion(site);
        if (!motion_dependencies()->surface)
            missing("sonic_raw_axes");
        const auto &axes = motion_dependencies()->surface->raw_axes;
        if (index() >= axes.size())
            missing("sonic_raw_axes_index");
        return require(axes[index()], "sonic_raw_axes");
    }
    std::array<std::int32_t, 2> camera_angles(Site) {
        return require(motion_dependencies()->surface->camera_pitch_yaw, "sonic_camera_angles");
    }
    const CoordinateAxisConstants &axis() {
        if (!motion_dependencies()->axis)
            missing("sonic_coordinate_axis");
        return *motion_dependencies()->axis;
    }
    double surface_angle_units() { return motion_dependencies()->position_constants.angle_units; }
    double surface_positive_factor() {
        return motion_dependencies()->position_constants.positive_factor;
    }
    std::int32_t project_angle(NinjaVector first, NinjaVector second, const NinjaVector &normal,
                               Site) {
        if (!motion_dependencies()->projection)
            missing("sonic_projection_constants");
        auto result = projection_vector_angle(first, second, &normal, axis(),
                                              *motion_dependencies()->projection,
                                              motion_dependencies()->inverse, fp());
        if (!result)
            missing("sonic_projection_angle");
        return *result.angle;
    }
    void reset_ground_direction(const Player &, Site) { missing("sonic_reset_ground_direction"); }
    // NOTSA: the shared ground-physics rotation owners over one live owner view.
    PlayerGroundPhysics physics_owners(const Player &p) {
        if (!context.input_runtime)
            missing("sonic_ground_input_owner");
        if (!context.bootstrap)
            missing("sonic_ground_bootstrap");
        const auto &g = context.bootstrap->gravity;
        return PlayerGroundPhysics{task(),
                                   *world(),
                                   physics(p),
                                   parameters(p, Site::GroundRegular),
                                   coordinates(),
                                   *context.input_runtime,
                                   NinjaVector{g[0], g[1], g[2]},
                                   ForcedInputAngleConversion{}};
    }
    void passive_rotation(const Player &p, Site) {
        auto owners = physics_owners(p);
        if (!ground_rotate_passive(owners, fp()))
            missing("sonic_passive_rotation");
    }
    void blended_rotation(const Player &p, std::int32_t target, Site) {
        auto owners = physics_owners(p);
        if (!ground_rotate_blended(owners, target, fp()))
            missing("sonic_blended_rotation");
    }
    void regular_rotation(const Player &p, std::int32_t target, Site) {
        auto owners = physics_owners(p);
        if (!ground_rotate_regular(owners, target, fp()))
            missing("sonic_regular_rotation");
    }
    void ground_acceleration(const Player &p, PlayerParameters &parameters, Site site) {
        require_motion(site);
        if (context.input_runtime) {
            // Production callback: the shared composition installs the rotation
            // owners (PConvertVector, yaw owners) for this one acceleration call.
            auto owners = physics_owners(p);
            if (!ground_calculate_acceleration(owners, fp()))
                missing("sonic_ground_acceleration");
            return;
        }
        auto motion = world();
        auto &v = physics(p);
        physics::GroundMotion state{orientation(),
                                    motion->motion,
                                    v.motion,
                                    v.dotp,
                                    v.attributes,
                                    motion->target_yaw,
                                    motion->source_field_34,
                                    motion->source_field_38,
                                    motion->friction_scale};
        physics::GroundEnvironment environment{{}, {}, &coordinates(), {}};
        // Alternate owners stop before the ordinary branch consumes gravity.
        if (!(orientation().flags & detail::kDisableControl) &&
            !(v.attributes & (detail::kProjectedInput | detail::kAlternateFloor)))
            environment.gravity = world_gravity(site);
        environment.query_input = [&](fidelity::Context &) {
            std::int32_t angle = 0;
            float magnitude = 0;
            const auto result = get_player_input(
                input_task_view(task()), motion_dependencies()->acceleration.input, fp(), &angle,
                &magnitude, motion_dependencies()->acceleration.forced_angle);
            if (!result || !result.active)
                missing("sonic_ground_input");
            if (*result.active && (result.outputs_written & 3) != 3)
                missing("sonic_ground_input_outputs");
            // Contact is consumed after input, so callback mutations remain visible.
            environment.contact_direction = contact_direction(p, site);
            return physics::GroundInput{angle, magnitude, *result.active};
        };
        physics::calculate_ground_acceleration(state, parameters, environment, fp());
    }
    void air_acceleration(const Player &p, PlayerParameters &parameters, Site site) {
        require_motion(site);
        auto motion = world();
        const auto result = get_player_acceleration_air(
            task(), *motion, physics(p), parameters, motion_dependencies()->air_constants,
            motion_dependencies()->acceleration, motion_dependencies()->air_callees, fp());
        if (!result)
            missing("sonic_air_acceleration");
    }
    void gravity_acceleration(const Player &p, PlayerParameters &parameters, Site site) {
        const auto result = get_gravity(
            orientation(), world()->motion, physics(p).motion, world_gravity(site),
            parameters.weight,
            [&](const PlayerOrientation &orientation, NinjaVector &vector) {
                const auto result = coordinates().world_to_player(orientation, vector, fp());
                return PlayerMotionResult{
                    result ? PlayerMotionFailure::none
                           : PlayerMotionFailure::world_to_player_transform_unavailable};
            },
            fp());
        if (!result)
            missing("sonic_gravity_acceleration");
    }
    void calculate_speed(const Player &p, PlayerParameters &parameters, Site site) {
        require_motion(site);
        auto result = run_player_movement(task(), motion_dependencies()->acceleration.input,
                                          world()->motion, physics(p), parameters, coordinates(),
                                          motion_dependencies()->floor_constants,
                                          motion_dependencies()->inverse, fp());
        if (!result)
            missing("sonic_calculate_speed");
    }
    // NOTSA: PSetPosition over the shared set_player_position and
    // position_player_in_scene owners. The collision work borrows the canonical
    // primary allocation; the CharacterSelect preview has no loaded stage land
    // table, so the empty-landscape path runs the recovered initial/early exit.
    std::uint32_t set_position(const Player &p, PlayerParameters &parameters, Site site) {
        if (!p || !p.physics)
            missing("sonic_set_player_position_owner");
        if (!context.rendering)
            missing("sonic_set_player_position_rendering");
        if (!context.bootstrap)
            missing("sonic_set_player_position_bootstrap");
        PlayerTaskState &task_state = task();
        PlayerPhysicsState &body = physics(p);
        PlayerMotionState &world_state = *world();

        auto component = collision(site);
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

        auto &coordinates = context.rendering->player_coordinates();
        auto &fp = context.rendering->arithmetic();
        NativeScenePositionOwners owners;
        owners.task = &task_state;
        owners.world = &world_state;
        owners.player = &body;
        owners.parameters = &parameters;
        owners.landscape = &landscape;
        owners.coordinates = &coordinates;
        owners.fp = &fp;
        owners.special_surface = &context.bootstrap->special_surface;
        owners.gravity = NinjaVector{context.bootstrap->gravity[0],
                                     context.bootstrap->gravity[1],
                                     context.bootstrap->gravity[2]};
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
                                              PlayerCoordinates *caller_coordinates,
                                              auto &caller_fp) {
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
                return PositionCollisionResult{PlayerPositionFailure::collision_owner_failed,
                                               {}, 0, {}};
            }
            return PositionCollisionResult{PlayerPositionFailure::none, result.outcome, 0, {}};
        };
        PlayerPositionCallees callees;
        callees.ordinary_collision = [&collide](PlayerTaskState &t, PlayerMotionState *m,
                                                PlayerPhysicsState &body_state,
                                                PlayerParameters &params,
                                                PlayerPositionCollisionScene &,
                                                PlayerCoordinates *c, auto &f) {
            return collide(false, t, m, body_state, params, c, f);
        };
        callees.alternate_collision = [&collide](PlayerTaskState &t, PlayerMotionState *m,
                                                 PlayerPhysicsState &body_state,
                                                 PlayerParameters &params,
                                                 PlayerPositionCollisionScene &,
                                                 PlayerCoordinates *c, auto &f) {
            return collide(true, t, m, body_state, params, c, f);
        };

        const PlayerPositionRuntime runtime{
            context.stage ? std::optional<std::int16_t>(*context.stage) : std::nullopt,
            context.act ? std::optional<std::int16_t>(*context.act) : std::nullopt,
            player_inverse_math()};
        const auto result = set_player_position(task_state, &world_state, body, parameters, scene,
                                                player_position_constants(),
                                                player_rotation_constants(), runtime, callees,
                                                &coordinates, fp);
        if (!result)
            missing(seam ? seam : "sonic_set_player_position");
        if (!result.outcome)
            missing("sonic_set_player_position_outcome");
        return static_cast<std::uint32_t>(*result.outcome);
    }
    // NOTSA: PResetAngle over the shared reset-angle owner.
    void reset_angle(const Player &p, Site site) {
        if (!context.rendering)
            missing("sonic_reset_angle_rendering");
        if (!context.bootstrap)
            missing("sonic_reset_angle_bootstrap");
        ResetAngleCallees callees;
        auto *rendering = context.rendering;
        callees.player_to_world = [rendering](const PlayerOrientation *orientation,
                                              NinjaVector &vector, fidelity::Context &fp) {
            return rendering->player_coordinates().task_to_world(orientation, vector, fp);
        };
        callees.world_to_player = [rendering](const PlayerOrientation &orientation,
                                              NinjaVector &vector, fidelity::Context &fp) {
            return rendering->player_coordinates().world_to_player(orientation, vector, fp);
        };
        auto &orientation = task().orientation;
        switch (reset_player_angle(physics(p), parameters(p, site), orientation,
                                   context.bootstrap->gravity_angle_x,
                                   context.bootstrap->gravity_angle_z, callees, fp())) {
        case ResetAngleResult::skipped:
        case ResetAngleResult::reset:
            return;
        case ResetAngleResult::unavailable_speed:
            missing("sonic_reset_angle_speed");
        case ResetAngleResult::unavailable_equipment:
            missing("sonic_reset_angle_equipment");
        case ResetAngleResult::unavailable_transform:
            missing("sonic_reset_angle_transform");
        }
    }
    // NOTSA: PResetAccelerationAir declines while the signed island
    // number is not positive; the reached preview is zero so air acceleration runs.
    std::uint32_t reset_acceleration_air(const Player &p, Site) {
        if (!p)
            missing("sonic_reset_acceleration_air_player");
        const auto island = player_initialization::bind_underwater_player(captured).island_number;
        if (static_cast<std::int16_t>(island) <= 0)
            return 0;
        missing("sonic_reset_acceleration_air_body");
    }
    Site predicate_site(Predicate) { return Site::DispatchMode; }
    Site animation_site(Predicate, unsigned) { return Site::DispatchMode; }
    Site body_site(std::uint8_t) { return Site::DispatchMode; }
    void dispatching(std::uint8_t) {}
    Site character_sound_site(unsigned) { return Site::DispatchMode; }
    TaskHandle reset_task(unsigned index) {
        if (!context.reset_tasks)
            missing("sonic_reset_task_table");
        return (*context.reset_tasks)[index];
    }
    void clear_task_mode(const TaskHandle &owner, unsigned) {
        if (!owner->primary_work)
            missing("sonic_reset_task_primary");
        if (owner->primary_state)
            native_fields::primary(*owner->primary_state).mode = 0;
        else {
            std::uint8_t value = 0;
            if (!arena().write(owner->primary_work, 0, &value, 1))
                missing("sonic_reset_task_store");
        }
    }
};
} // namespace
void run(Context &context) {
    Binding binding(context);
    detail::run(binding);
}
void display(Context &context, const TaskHandle &) {
    Binding binding(context);
    binding.display();
}
Reply action_checks(Context &context) {
    Binding binding(context);
    return detail::action_checks(binding);
}
Reply action_predicate(Context &context, Predicate predicate,
                       std::optional<std::uint32_t> argument) {
    Binding binding(context);
    return detail::predicate(binding, predicate, argument);
}
Reply dispatch(Context &context) {
    Binding binding(context);
    return detail::dispatch(binding);
}
Reply ground_input(Context &context) {
    Binding binding(context);
    return detail::ground_input(binding);
}
Reply copy_local_speed(Context &context) {
    Binding binding(context);
    return detail::copy_local_speed(binding);
}
Reply update_collision_center(Context &context) {
    Binding binding(context);
    return detail::update_collision_center(binding);
}
} // namespace sadx::sonic

namespace sadx::sonic::calls {
void play_sound(Context &, std::uint32_t) { throw Unavailable("sonic_play_sound"); }
void play_attached_sound(Context &, std::uint32_t) {
    throw Unavailable("sonic_play_attached_sound");
}
void stop_sound(Context &, std::uint32_t) { throw Unavailable("sonic_stop_sound"); }
void event_effect(Context &) { throw Unavailable("sonic_event_effect"); }
std::uint32_t upgrade_release(Context &) { throw Unavailable("sonic_upgrade_release"); }
void event_camera(Context &) { throw Unavailable("sonic_event_camera"); }
void drop_held(Context &) { throw Unavailable("sonic_drop_held"); }
void special_jump(Context &) { throw Unavailable("sonic_special_jump"); }
void special_jump_animation(Context &) { throw Unavailable("sonic_special_jump_animation"); }
std::shared_ptr<const PlayerTaskState> find_collision(Context &, std::int32_t) {
    throw Unavailable("sonic_find_collision");
}
void play_voice(Context &) { throw Unavailable("sonic_play_voice"); }
std::uint32_t wall_turn(Context &) { throw Unavailable("sonic_wall_turn"); }
void notify_damage(Context &, std::uint8_t) { throw Unavailable("sonic_notify_damage"); }
std::uint32_t stage_query(Context &) { throw Unavailable("sonic_stage_query"); }
void stage_apply(Context &, std::uint8_t, std::uint32_t) { throw Unavailable("sonic_stage_apply"); }
void idle_animation(Context &) { throw Unavailable("sonic_idle_animation"); }
void bounce(Context &) { throw Unavailable("sonic_bounce"); }
void walk_animation(Context &) { throw Unavailable("sonic_walk_animation"); }
} // namespace sadx::sonic::calls

namespace sadx::sonic_model {
void destroy(TaskScheduler &, const TaskHandle &) {
    throw sonic::Unavailable("sonic_destructor");
}
void display(TaskScheduler &, const TaskHandle &) {
    throw sonic::Unavailable("sonic_display");
}
} // namespace sadx::sonic_model
