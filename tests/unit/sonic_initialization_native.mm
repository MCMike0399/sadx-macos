#include "apps/native_gamma_actor_assets.hpp"
#include "player/character_initialization_effect.hpp"
#include "apps/native_regular_texture_assets.hpp"
#include "apps/native_sonic_animation_assets.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_session.hpp"
#include "runtime/native_sonic_context.hpp"
#include "runtime/native_sonic_fields.hpp"
#include "runtime/native_title_scene.hpp"
#include <cassert>
#include <iostream>

namespace {
using namespace sadx;
TaskWorkHandle leave_arena_space(TaskWorkArena &arena, std::uint32_t remaining) {
    const auto head = arena.free_head();
    assert(head);
    for (const auto &block : arena.blocks()) {
        if (block.offset != *head)
            continue;
        assert(block.physical_next);
        const auto available = *block.physical_next - block.offset;
        const auto filler = arena.allocate(available - remaining - 32);
        assert(filler);
        return filler.work;
    }
    assert(false);
    return {};
}
struct ExhaustionCalls final : sonic_model::InitializationCalls {
    unsigned scenario;
    unsigned motions = 0;
    bool callbacks = false;
    PlayerJoinTable *published = nullptr;
    sonic_model::State state;
    std::vector<unsigned> trace;
    explicit ExhaustionCalls(unsigned scenario) : scenario(scenario) {
        state.joins.rows.push_back({});
    }
    void exhaust(unsigned flags, bool setup) {
        auto arena = std::make_shared<TaskWorkArena>();
        TaskScheduler scheduler;
        assert(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{}));
        const auto filler = leave_arena_space(*arena, scenario == 3 ? 96 : 0);
        const auto before = scheduler.source_graph();
        bool absent = false;
        bool threw = false;
        try {
            if (setup)
                absent = !sonic_model::load_collision_task({1, 2, 3}, 7, scheduler, *arena);
            else
                absent = !sonic_model::create_initialization_task(
                    scheduler, flags, 3,
                    flags == 2 ? sonic_model::initialize_effect : sonic_model::initialize_jiggle);
        } catch (...) {
            threw = true;
        }
        assert(!threw && absent);
        const auto after = scheduler.source_graph();
        assert(after.nodes.empty() && after.free_slots == before.free_slots);
        assert(arena->release(filler));
        const auto reusable = scheduler.create_element(flags, 3, nullptr);
        assert(reusable && reusable.task->primary_work);
        assert(bool(reusable.task->motion_work) == bool(flags & 1));
    }
    void load_textures(std::uint8_t character) override { trace.push_back(10 + character); }
    std::uint8_t metal() override { return 0; }
    void clear_free_word(unsigned index) override { trace.push_back(20 + index); }
    std::uint8_t player_index() override { return 7; }
    void load_collision_task(std::uint8_t index) override {
        assert(index == 7);
        trace.push_back(30);
        if (scenario == 0)
            exhaust(2, true);
    }
    void set_motion() override {
        ++motions;
        trace.push_back(40);
    }
    std::int16_t stage() override { return 0; }
    std::uint16_t act() override { return 0; }
    character_pack::ObjectResource *join_target() override { return nullptr; }
    void publish_join_table(PlayerJoinTable &table) override {
        published = &table;
        trace.push_back(50);
    }
    void join_vertices() override { trace.push_back(60); }
    void create_effect(unsigned flags) override {
        trace.push_back(70 + flags);
        if ((scenario == 1 && flags == 2) || (scenario >= 2 && flags == 3))
            exhaust(flags, false);
    }
    void install_callbacks() override {
        callbacks = true;
        trace.push_back(80);
    }
};
void check_creation_exhaustion() {
    for (unsigned scenario = 0; scenario < 4; ++scenario) {
        ExhaustionCalls calls(scenario);
        sonic_model::initialize_resources(calls.state, calls);
        const std::vector<unsigned> expected{10, 20, 21, 30, 40, 50, 60, 72, 73, 80, 40};
        assert(calls.trace == expected);
        assert(calls.motions == 2 && calls.callbacks && calls.published == &calls.state.joins);
    }
    for (unsigned failure = 0; failure < 3; ++failure) {
        auto arena = std::make_shared<TaskWorkArena>();
        TaskScheduler scheduler;
        if (failure != 0)
            assert(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{}));
        if (failure == 1)
            arena->set_payload_transport({}, [](std::uint32_t, const void *, std::uint32_t) {
                return false;
            });
        if (failure == 2) {
            leave_arena_space(*arena, 96);
            arena->set_payload_transport([](std::uint32_t, void *, std::uint32_t) {
                return false;
            }, {});
        }
        bool threw = false;
        try {
            sonic_model::create_initialization_task(scheduler, 3, 3, nullptr);
        } catch (...) {
            threw = true;
        }
        assert(threw);
    }
    // Distinguish failed rollback from a retired task before checking the helper.
    // This exercises the guard independently of an unavailable payload write.
    for (bool translate : {false, true}) {
        auto arena = std::make_shared<TaskWorkArena>();
        TaskScheduler scheduler;
        assert(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{}));
        leave_arena_space(*arena, 96);
        arena->set_payload_transport([](std::uint32_t, void *, std::uint32_t) {
            return false;
        }, {});
        if (!translate) {
            const auto failed = scheduler.create_element(3, 3, nullptr);
            assert(failed.failure == TaskFailure::DetachedCreationRollbackRejected);
            assert(failed.step == TaskStep::CreationRollback);
            assert(failed.work_failure == TaskWorkFailure::Exhausted);
            assert(failed.task && !failed.task->retired());
        } else {
            bool threw = false;
            try {
                sonic_model::create_initialization_task(scheduler, 3, 3, nullptr);
            } catch (...) {
                threw = true;
            }
            assert(threw);
        }
    }
    // A successfully retired task is insufficient outside primary/motion work.
    for (unsigned flags : {6U, 10U}) {
        auto arena = std::make_shared<TaskWorkArena>();
        TaskScheduler scheduler;
        assert(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{}));
        leave_arena_space(*arena, 96);
        bool threw = false;
        try {
            sonic_model::create_initialization_task(scheduler, flags, 3, nullptr);
        } catch (...) {
            threw = true;
        }
        assert(threw);
    }
    std::cout << "Four rolled-back exhaustion paths retain call/publication order; "
                 "uninitialized, unavailable-write and rollback failures remain failures\n";
}

struct FakeJiggleTrig final : sonic_model::JiggleTrig {
    float cosine(std::int32_t) override { return 1.0f; }
    float sine(std::int32_t) override { return 0.0f; }
};
struct FakeJiggleCalls final : sonic_model::JiggleCalls {
    fidelity::Context arithmetic_context{0x007f};
    FakeJiggleTrig trig_impl;
    sonic_model::JigglePlayer player_state{};
    sonic_model::JiggleSwing swing{};
    unsigned quill_deformed = 0, quill_original = 0, deforms = 0;
    sonic_model::JigglePlayer player(std::uint8_t) override { return player_state; }
    sonic_model::JiggleSwing camera_swing(const NinjaVector &) override { return swing; }
    void deform(const sonic_model::JiggleRotation &) override { ++deforms; }
    void set_quill_model_deformed() override { ++quill_deformed; }
    void set_quill_model_original() override { ++quill_original; }
    sonic_model::JiggleTrig &trig() override { return trig_impl; }
    fidelity::Context &arithmetic() override { return arithmetic_context; }
};
struct FakeEffectCalls final : character_initialization_effect::Calls {
    unsigned objects = 0, motions = 0, morphs = 0, face_updates = 0;
    character_initialization_effect::Handle sibling_object = 0, sibling_value = 0;
    bool present = true;
    character_initialization_effect::EventFace event{};
    character_initialization_effect::FaceTableRow row{};
    const character_initialization_effect::FaceWork *stored_face = nullptr;
    character_initialization_effect::Handle object_slot(unsigned index) override {
        ++objects;
        return 0x40 + index;
    }
    character_initialization_effect::Handle motion_slot(unsigned) override {
        ++motions;
        return 0x90;
    }
    void set_object_sibling(character_initialization_effect::Handle object,
                            character_initialization_effect::Handle sibling) override {
        sibling_object = object;
        sibling_value = sibling;
    }
    bool player_present(unsigned) override { return present; }
    void update_event_face(unsigned) override { ++face_updates; }
    void store_player_face(unsigned,
                           const character_initialization_effect::FaceWork *face) override {
        stored_face = face;
    }
    character_initialization_effect::EventFace event_face(unsigned) override { return event; }
    character_initialization_effect::FaceTableRow
    face_table_row(character_initialization_effect::Handle, std::uint8_t) override {
        return row;
    }
    void apply_face_morph(const character_initialization_effect::FaceWork &,
                          character_initialization_effect::Handle) override {
        ++morphs;
    }
};

void check_jiggle_and_effect_bodies() {
    auto arena = std::make_shared<TaskWorkArena>();
    TaskScheduler scheduler;
    assert(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{}));

    // SonicInitializationEffect: allocate the 32-byte block, copy the four
    // face-work identities, install the shared executor and the destructor.
    {
        const auto created = scheduler.create_element(2, 3, nullptr);
        assert(created && created.task);
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        auto calls = std::make_shared<FakeEffectCalls>();
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = calls;
        task->auxiliary_native_work = work;
        sonic_model::initialize_effect(scheduler, task);
        assert(work->allocation && task->motion_work == work->allocation);
        assert(calls->objects == 3 && calls->motions == 1);
        assert(work->face.sibling_object == 0x6d && work->face.original_object == 0x6e &&
               work->face.morphed_object == 0x6f && work->face.motion == 0x90);
        assert(task->exec == character_initialization_effect::run);
        assert(task->destructor == character_initialization_effect::destroy);
        work->face.table = 7;
        character_initialization_effect::destroy(scheduler, task);
        assert(calls->sibling_object == 0x6d && calls->sibling_value == 0x6e);
        assert(work->face.table == 0);
        assert(scheduler.free_task(task));
    }

    // CharacterInitializationEffectExecutor: an absent player frees the task;
    // the reached Sonic-original object, and the event and table faced morphs
    // advance by source mode.
    {
        const auto created = scheduler.create_element(2, 3, nullptr);
        assert(created && created.task);
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).player_index = 0;
        auto calls = std::make_shared<FakeEffectCalls>();
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = calls;
        work->face.sibling_object = 0x45;
        work->face.original_object = 0x46;
        work->face.morphed_object = 0x47;
        task->auxiliary_native_work = work;

        calls->present = false;
        character_initialization_effect::run(scheduler, task);
        assert(calls->face_updates == 0 && calls->sibling_object == 0 &&
               task->exec != character_initialization_effect::run);
    }
    {
        const auto created = scheduler.create_element(2, 3, nullptr);
        assert(created && created.task);
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).player_index = 0;
        auto calls = std::make_shared<FakeEffectCalls>();
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = calls;
        work->face.sibling_object = 0x45;
        work->face.original_object = 0x46;
        work->face.morphed_object = 0x47;
        task->auxiliary_native_work = work;

        // Mode zero stores playerwk.pfp and links the original object; an idle
        // event face leaves mode one linked to the original object with no morph.
        character_initialization_effect::run(scheduler, task);
        assert(calls->face_updates == 1 && calls->stored_face == &work->face);
        assert(calls->sibling_object == 0x45 && calls->sibling_value == 0x46);
        assert(player_initialization::bind_primary_view(task).mode == 1);
        assert(calls->morphs == 0);
        character_initialization_effect::run(scheduler, task);
        assert(calls->sibling_object == 0x45 && calls->sibling_value == 0x46);
        assert(player_initialization::bind_primary_view(task).mode == 1);
        assert(calls->morphs == 0);

        // A face table starts at mode two, advances one quarter per tick and
        // returns to mode two with the next row after the fourth advance.
        player_initialization::bind_primary_view(task).mode = 0;
        work->face.table = 0x100;
        calls->row = {4, 2};
        character_initialization_effect::run(scheduler, task);
        auto view = player_initialization::bind_primary_view(task);
        assert(view.mode == 3 && work->face.frame == 0.25f);
        assert(work->face.last_face == 0 && work->face.face == 2);
        assert(calls->morphs == 1 && calls->sibling_value == 0x47);
        for (unsigned tick = 0; tick < 3; ++tick)
            character_initialization_effect::run(scheduler, task);
        const auto advanced = player_initialization::bind_primary_view(task);
        assert(calls->morphs == 4 && work->face.frame == 1.0f);
        assert(advanced.mode == 2 && work->face.table_point == 1);

        // An event-requested face renders at frame / frame_count in mode four.
        view.mode = 1;
        calls->event = {1, 3, 5, 2};
        character_initialization_effect::run(scheduler, task);
        const auto morphed = player_initialization::bind_primary_view(task);
        assert(morphed.mode == 4 && calls->morphs == 5);
        assert(work->face.last_face == 1 && work->face.face == 3);
        assert(work->face.frame == 0.4f && calls->sibling_value == 0x47);

        work->face.table = 3;
        calls->event = {};
        view.mode = 1;
        character_initialization_effect::run(scheduler, task);
        assert(player_initialization::bind_primary_view(task).mode == 2);
        assert(scheduler.free_task(task));
    }

    // Sonic_Jiggle_Main: mode zero installs the destructor, mode one advances the
    // spring core and deforms, mode two frees, and the destructor restores the model.
    {
        const auto created = scheduler.create_element(3, 3, nullptr);
        assert(created && created.task);
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        auto calls = std::make_shared<FakeJiggleCalls>();
        auto work = std::make_shared<sonic_model::JiggleTaskWork>();
        work->allocation = task->motion_work;
        work->calls = calls;
        task->auxiliary_native_work = work;

        sonic_model::initialize_jiggle(scheduler, task);
        assert(player_initialization::bind_primary_view(task).mode == 1);
        assert(task->destructor == sonic_model::destroy_jiggle);
        assert(calls->quill_deformed == 1);
        assert(calls->deforms == 0);

        work->state.roll_motion = 0.5f;
        work->state.swing_motion = 0.5f;
        work->state.roll_phase = 0x3000;
        work->state.swing_yaw_phase = 0x2000;
        work->state.swing_pitch_phase = 0x1000;
        calls->player_state = {true, 0.0f, NinjaVector{1.0f, 2.0f, 3.0f}};
        sonic_model::initialize_jiggle(scheduler, task);
        const auto view = player_initialization::bind_primary_view(task);
        // Damped 0.5 -> 0.49; cosine 1, sine 0. Rotations are _ftol of the
        // amplitude-scaled angles with no clamped heading crossing.
        assert(view.rotation[0] == 0);
        assert(view.rotation[1] == 802);
        assert(view.rotation[2] == 401);
        assert(calls->deforms == 1 && calls->quill_deformed == 2);
        assert(work->state.roll_phase == 0x4000 && work->state.swing_yaw_phase == 0x3000);
        assert(work->state.swing_pitch_phase == 0x1000);

        sonic_model::destroy_jiggle(scheduler, task);
        assert(calls->quill_original == 1);

        player_initialization::bind_primary_view(task).mode = 2;
        sonic_model::initialize_jiggle(scheduler, task);
        assert(calls->quill_deformed == 3);
    }
    std::cout << "Sonic initialization effect and jiggle children run their recovered bodies\n";
}
} // namespace

namespace sadx::native {
struct SonicCallbackProbe {
    static void run(Session &session, TitleScene &scene, Display &display,
                    const std::filesystem::path &directory, unsigned scenario) {
        auto assets = app::load_sonic_animation_assets(directory, *session.character_pack_);
        session.load_sonic_animation_assets(std::move(assets));
        auto *model = session.players_.sonic_animation_assets->model();
        assert(model && &model->objects() == &session.character_scene_.objects);
        assert(model->state().metal_joins.rows.size() == 8);
        session.soft_reset_.metal_sonic = scenario == 1 ? 128 : 0;
        if (scenario == 2)
            model->objects().object(model->root()).sibling = 0;
        session.logo_.initialize_heap();
        session.logo_.initialize_tasks();
        auto &scheduler = session.logo_.task_scheduler();
        const auto task = scene.create_task(7, 1, TitleScene::exec_selection_sonic);
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::establish_zeroed_motion(scheduler, task);
        const auto primary = task->primary_work;
        const auto motion = task->motion_work;
        CharacterTextureViews texture_views(session.character_resources_.assets(),
                                            session.character_resources_.lists());
        auto services = session.regular_texture_services();
        auto catalog = texture_views.catalog(session.character_resources_.loaded());
        if (scenario == 3) {
            regular_textures::load_character(0, catalog, *session.regular_resources_.state(),
                                             services);
            session.character_resources_.loaded()[0] = 37;
        }
        const auto loaded = session.character_resources_.loaded();
        std::vector<std::pair<texture_lifetime::Memory *, std::uint16_t>> retained_textures;
        for (const auto &list : session.character_resources_.lists()[0])
            for (auto *memory : list.entries)
                if (memory)
                    retained_textures.emplace_back(memory, memory->references);
        bool lower_seen = false;
        player_initialization::PlayerHandle captured_record;
        std::shared_ptr<PlayerPhysicsState> captured_physics;
        TaskWorkHandle captured_allocation;
        const auto load_archive = services.load_archive;
        services.load_archive = [&](std::string_view name) {
            if (!lower_seen) {
                lower_seen = true;
                captured_record = session.players_.registry.players[0];
                assert(captured_record);
                captured_physics = captured_record->physics;
                captured_allocation = captured_record->allocation;
                const std::uint32_t sentinels[2] = {0x12345678, 0x89abcdef};
                assert(scheduler.work_arena()->write(captured_allocation, 148, sentinels, 8));
                player_initialization::bind_primary_view(task).player_index = 3;
                if (scenario == 4 || scenario == 6)
                    session.soft_reset_.metal_sonic = 128;
                if (scenario == 5)
                    throw sonic::Unavailable("controlled_missing_texture_archive");
                if (scenario == 7)
                    player_initialization::bind_primary_view(task).status |= 256;
                if (scenario == 6) {
                    captured_record->physics =
                        std::make_shared<PlayerPhysicsState>(*captured_physics);
                    captured_record->physics->animation_tail.join_table = nullptr;
                    const auto replacement = scheduler.work_arena()->allocate(512);
                    assert(replacement);
                    captured_record->allocation = replacement.work;
                    const std::uint32_t other[2] = {0x24681357, 0xfdb97531};
                    assert(scheduler.work_arena()->write(replacement.work, 148, other, 8));
                }
            } else if ((scenario == 4 || scenario == 6) &&
                       name == session.character_resources_.assets()[8][0].archive) {
                session.soft_reset_.metal_sonic = 0;
            }
            return load_archive(name);
        };
        std::string boundary;
        try {
            if (scenario < 4) {
                task->exec(scheduler, task);
            } else {
                // The same native entry with a reentrant real lower texture loader.
                sonic::Context context{session.players_, scheduler, task, display.arithmetic()};
                context.stage = &session.stage_;
                context.act = &session.act_;
                context.scene = &session.character_scene_;
                context.alternate_model = &session.soft_reset_.metal_sonic;
                context.convert_to_global = [&display](const PlayerOrientation &orientation,
                                                       NinjaVector &vector) {
                    return display.convert_player_to_global(orientation, vector);
                };
                context.parameters = &session.players_.gamma_assets->parameters;
                context.events = &session.bootstrap_.event_work;
                context.auxiliary = TitleScene::initialize_player_auxiliary;
                context.display = TitleScene::display_selection_sonic;
                context.model = model;
                context.animation_table = &session.players_.sonic_animation_assets->table();
                animation::Runtime animation{scheduler.work_arena().get(),
                                             session.players_.sonic_animation_assets->resources(),
                                             &session.character_scene_.objects};
                context.animation = &animation;
                context.character_textures = catalog;
                context.texture_state = session.regular_resources_.state();
                context.texture_services = &services;
                sonic::bind_event_work(context);
                sonic::bind_editor_state(context,
                                         {session.editor_status_, session.mission_editor_status_});
                sonic::run(context);
            }
        } catch (const sonic::Unavailable &error) {
            boundary = error.what();
        }
        std::cerr << "scenario " << scenario << " boundary " << boundary << "\n";
        const auto player = session.players_.registry.players[0];
        if (scenario == 5) {
            assert(boundary == "controlled_missing_texture_archive");
            assert(lower_seen && player == captured_record && player->physics == captured_physics);
            assert(session.character_resources_.loaded() == loaded);
            std::uint32_t prefix[2]{};
            assert(scheduler.work_arena()->read(captured_allocation, 148, prefix, 8));
            assert(prefix[0] == 0x12345678 && prefix[1] == 0x89abcdef);
            assert(scheduler.list_head(2) &&
                   scheduler.list_head(2)->exec == TitleScene::initialize_player_auxiliary);
            assert(!player->physics->animation_tail.buffer_at_148.value());
            return;
        }
        assert(boundary == (scenario == 4 || scenario == 6
                                   ? "sonic_join_vertices_model_matrices"
                                   : scenario == 1 ? "sonic_metal_loop_tail"
                                   : scenario == 7 ? "sonic_display_rendering"
                                                   : "sonic_display_palette"));
        auto physics = captured_physics ? captured_physics : player->physics;
        assert(player && player->stage == player_initialization::Stage::Complete);
        assert(task->primary_work == primary && task->motion_work == motion);
        assert(session.players_.current.primary == primary && !session.players_.current.player);
        assert(physics->animation_tail.table_at_140 ==
               session.players_.sonic_animation_assets->table());
        assert(player_initialization::bind_primary_view(task).mode == 1);
        assert(session.character_resources_.loaded()[0] == loaded[0] + 1);
        assert(session.character_resources_.loaded()[8] ==
               loaded[8] + (scenario == 1 || scenario == 4 || scenario == 6));
        std::uint32_t words[2] = {1, 2};
        assert(scheduler.work_arena()->read(
            (captured_allocation ? captured_allocation : player->allocation), 148, words, 8));
        assert(words[0] == 0 && words[1] == 0);
        auto direct = scheduler.list_head(2);
        assert(direct && direct->exec == sonic_model::collision_task);
        assert(direct->motion_work && direct->motion_work->requested_size() == 136);
        const auto work =
            std::static_pointer_cast<sonic_model::CollisionTaskWork>(direct->auxiliary_native_work);
        assert(work && work->allocation == direct->motion_work);
        assert(work->objects == model->state().direct_ahead);
        assert(player_initialization::bind_primary_view(direct).player_index ==
               (scenario >= 4 ? 3 : 0));
        if (model && scenario < 4) {
            // SonicDirectAhead 0x494001..0x494027 copies the first sensor's
            // yaw and pitch words into the imported aura transform root.
            auto &sensor = session.character_scene_.objects.object(work->objects[0]).rotation;
            auto &aura =
                session.character_scene_.objects.object(model->action_model()).rotation;
            const auto prior_sensor = sensor;
            const auto prior_aura = aura;
            sensor[1] = 0x1234;
            sensor[2] = -0x2345;
            sonic_model::collision_task(scheduler, direct);
            assert(aura[1] == 0x1234 && aura[2] == -0x2345 && aura[0] == prior_aura[0]);
            assert(work->state.saved_angles[0] == sensor);
            sensor = prior_sensor;
            aura = prior_aura;
            work->state.saved_angles[0] = prior_sensor;
        }
        for (auto slot : {0U, 8U}) {
            if (slot == 8 && scenario != 1 && scenario != 4 && scenario != 6)
                continue;
            for (unsigned index = 0; index < session.character_resources_.lists()[slot].size();
                 ++index) {
                const auto &list = session.character_resources_.lists()[slot][index];
                assert(!list.entries.empty());
                for (auto *memory : list.entries)
                    assert(memory && memory->references && memory->global_index >= 0 &&
                           memory->surface);
                const auto &asset = session.character_resources_.assets()[slot][index];
                const auto again = display.output().load_pvm_archive(asset.archive);
                assert(again == list.entries);
                texture_lifetime::List retained{again, false, {}, {}};
                display.release_texture_list(retained);
            }
        }
        if (scenario == 3) {
            assert(!lower_seen);
            for (const auto &[memory, references] : retained_textures)
                assert(memory->references == references);
        }
        if (scenario >= 4) {
            assert(lower_seen && player == captured_record);
            assert(physics->animation_tail.join_table == &model->state().joins);
            if (scenario == 6) {
                assert(player->physics != physics);
                assert(player->allocation != captured_allocation);
                std::uint32_t other[2]{};
                assert(scheduler.work_arena()->read(player->allocation, 148, other, 8));
                assert(other[0] == 0x24681357 && other[1] == 0xfdb97531);
                assert(player->physics->animation_tail.join_table &&
                       !*player->physics->animation_tail.join_table);
            }
        }
        assert(physics->animation_tail.buffer_at_148 && *physics->animation_tail.buffer_at_148);
        for (const auto callback :
             {sonic_model::collision_task, sonic_model::initialize_effect,
              sonic_model::initialize_jiggle, sonic_model::destroy}) {
            bool stopped = false;
            try {
                callback(scheduler, task);
            } catch (const sonic::Unavailable &) {
                stopped = true;
            }
            assert(stopped);
        }
        if (scenario != 2) {
            assert(task->display == TitleScene::display_selection_sonic &&
                   task->destructor == sonic_model::destroy);
        }
        std::cout << "callback " << scenario << " " << boundary << " loaded "
                  << int(session.character_resources_.loaded()[0]) << " "
                  << int(session.character_resources_.loaded()[8]) << "\n";
    }
};
} // namespace sadx::native

int main(int argc, char **argv) {
    @autoreleasepool {
        assert(argc == 2);
        check_creation_exhaustion();
        check_jiggle_and_effect_bodies();
        using namespace sadx;
        const std::filesystem::path directory(argv[1]);
        auto assets = native::app::load_assets(directory);
        auto pack = std::make_shared<const character_pack::CharacterPack>(
            character_pack::CharacterPack::load(directory / "characters/sonic-selection.actions"));
        for (unsigned scenario = 0; scenario < 8; ++scenario) {
            frame::ModeState mode;
            native::Display display(directory / "system", mode);
            native::Session session(display.output(), pack, display.frame_state(),
                                    display.arithmetic(), mode, assets.character_textures, 1,
                                    [](std::uint32_t) {});
            session.attach_cleanup(display, assets.audio);
            session.attach_regular_textures(native::app::load_regular_texture_assets(directory));
            session.load_player_assets(native::app::load_gamma_actor_assets(directory, *pack));
            const native::TitleAssets titles{};
            native::TitleScene scene(session, display, titles);
            native::SonicCallbackProbe::run(session, scene, display, directory, scenario);
        }
    }
}
