#include "runtime/native_title_scene.hpp"
#include "runtime/native_session.hpp"
#include "runtime/native_display.hpp"
#include "cpu/crt_rand.hpp"
#include "player/char_bubble.hpp"
#include "player/player_initialization.hpp"
#include "player/player_physics.hpp"
#include "runtime/native_event_actions_context.hpp"
#include "runtime/native_sonic_context.hpp"
#include "game/sound_effects.hpp"

namespace sadx::native {
// NOTSA: adapts the source preview to the actual scheduler, primary/motion owners
// and imported texture declarations. It owns no actor pose or player motion.
struct TitleScene::PreviewServices final : selection_preview::Calls {
    explicit PreviewServices(TitleScene &owner) : scene(owner) {
        for (std::size_t character = 0; character < lists.size(); ++character) {
            const auto &archives = scene.session_.character_resources_.assets()[character];
            auto &textures = scene.session_.character_resources_.lists()[character];
            if (archives.size() != textures.size())
                throw flow::UnrecoveredGameFlowCall("native_character_texture_declarations");
            for (std::size_t index = 0; index < archives.size(); ++index)
                lists[character].push_back({archives[index].archive, &textures[index]});
            list_views[character] = &lists[character];
        }
    }
    TitleScene &scene;
    std::array<std::vector<regular_textures::Binding>, 9> lists;
    std::array<const std::vector<regular_textures::Binding> *, 9> list_views{};
    const CharacterSelectionAssets &assets() {
        if (!scene.session_.character_selection_assets_)
            throw flow::UnrecoveredGameFlowCall("native_character_selection_assets");
        return *scene.session_.character_selection_assets_;
    }
    selection_preview::Assets declarations() {
        return {assets().characters, assets().positions, assets().sonic_aim_y};
    }
    selection_preview::View view() {
        return {scene.display_.frame_state().horizontal_scale,
                scene.session_.bootstrap_.menu.player_character, scene.display_.saved_fov()};
    }
    selection_preview::TextureView textures() {
        return {list_views, scene.session_.character_resources_.loaded()};
    }
    TaskScheduler &scheduler() { return scene.session_.logo_.task_scheduler(); }
    TaskHandle create_preview_task(std::uint32_t flags, std::int32_t level) override {
        return scene.create_task(flags, level, exec_preview);
    }
    std::shared_ptr<selection_preview::Work> allocate_work(const TaskHandle &task) override {
        return scene.allocate_menu_work<selection_preview::Work>(task, 56);
    }
    void install_callbacks(const TaskHandle &task) override {
        scene.register_callback(display_preview);
        scene.register_callback(delete_preview);
        task->display = display_preview;
        task->destructor = delete_preview;
    }
    void select_palette(std::int32_t value) override {
        if (!scene.session_.lighting_)
            throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
        lighting::TimeServices time{
            [this] {
                const auto *sequence = scene.session_.bootstrap_.current_sequence;
                return lighting::sequence_time(sequence ? &sequence->time : nullptr,
                                               scene.session_.logo_.demo_event());
            },
            []() -> std::int32_t {
                throw flow::UnrecoveredGameFlowCall("native_hotel_lighting_state");
            }};
        scene.display_.set_lighting_palette(value, *scene.session_.lighting_,
                                            {scene.session_.stage_, scene.session_.act_}, time);
    }
    TaskHandle create_camera(std::uint32_t flags, std::int32_t level) override {
        const auto task = scene.create_task(flags, level, exec_selection_camera);
        if (task)
            player_initialization::establish_zeroed_primary(scheduler(), task);
        return task;
    }
    selection_preview::Pose camera_pose(const TaskHandle &task) override {
        const auto primary = player_initialization::bind_primary_view(task);
        return {primary.position, primary.rotation};
    }
    TaskHandle create_actor(selection_preview::ActorKind kind, std::uint32_t flags,
                            std::int32_t level) override {
        TaskCallback callback = nullptr;
        switch (kind) {
        case selection_preview::ActorKind::Sonic:
            callback = exec_selection_sonic;
            break;
        case selection_preview::ActorKind::Miles:
            callback = exec_selection_miles;
            break;
        case selection_preview::ActorKind::Knuckles:
            callback = exec_selection_knuckles;
            break;
        case selection_preview::ActorKind::Amy:
            callback = exec_selection_amy;
            break;
        case selection_preview::ActorKind::Big:
            callback = exec_selection_big;
            break;
        case selection_preview::ActorKind::Gamma:
            callback = exec_selection_gamma;
            break;
        case selection_preview::ActorKind::QuestionMark:
            callback = exec_selection_question;
            break;
        }
        if (!callback)
            throw flow::UnrecoveredGameFlowCall("native_character_preview_actor_kind");
        const auto task = scene.create_task(flags, level, callback);
        if (task) {
            player_initialization::establish_zeroed_primary(scheduler(), task);
            player_initialization::establish_zeroed_motion(scheduler(), task);
        }
        return task;
    }
    selection_preview::Actor actor(const TaskHandle &task) override {
        const auto primary = player_initialization::bind_primary_view(task);
        const auto motion = player_initialization::bind_existing_motion(task);
        return {{primary.position, primary.rotation}, primary.id, primary.player_index,
                primary.character, motion->target_yaw};
    }
    void load_character_textures(std::uint16_t character) override {
        selection_preview::load_textures(character, textures(), *this);
    }
    void load_named_texture(std::string_view name, regular_textures::List &list) override {
        if (!scene.session_.regular_resources_.state())
            throw flow::UnrecoveredGameFlowCall("native_regular_texture_declarations");
        auto services = scene.session_.regular_texture_services();
        regular_textures::load_archive(name, &list, *scene.session_.regular_resources_.state(), services);
    }
    void load_individual_texture(regular_textures::List &list) override { scene.load_texture(list); }
    void release_texture(regular_textures::List &list) override { scene.display_.release_texture_list(list); }
    void release_actor_textures(std::uint16_t character) override {
        selection_preview::release_textures(character, textures(), *this);
    }
    void destroy_task(const TaskHandle &task) override {
        if (!scheduler().destroy_task(task))
            throw flow::UnrecoveredGameFlowCall("native_character_preview_task_destruction");
    }
    void set_perspective(std::int32_t angle) override {
        scene.display_.set_perspective(angle, scene.session_.flow_.pause_state);
    }
    void update_actor_actions(selection_preview::Work &work) override {
        const auto arena = scheduler().work_arena();
        if (!arena)
            throw event_actions::Error(event_actions::Boundary::Primary);
        const auto fields = event_primary_fields();
        const auto bindings = preview_texture_bindings(assets(), scene.session_.character_resources_);
        EventActionsContext context{*arena, scene.session_.event_actions_,
            scene.session_.players_.registry, *scene.session_.character_pack_, fields};
        PreviewActionCalls actions(context, assets(), bindings);
        selection_preview::update_actions(work, scene.session_.preview_actions_,
                                          scene.session_.bootstrap_.menu.player_character, actions);
    }
};
void TitleScene::create_character_preview() {
    PreviewServices services(*this);
    selection_preview::create(preview_, services.declarations(), services.view(), services,
                               display_.arithmetic());
}
void TitleScene::remove_character_preview() {
    PreviewServices services(*this);
    selection_preview::remove(preview_, services);
}
void TitleScene::exec_preview(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_preview);
    PreviewServices services(scene);
    selection_preview::update(task, scene.preview_, services.declarations(), services.view(), services);
}
void TitleScene::display_preview(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, display_preview);
    PreviewServices services(scene);
    selection_preview::draw(task, services.view(), services);
}
void TitleScene::delete_preview(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, delete_preview);
    PreviewServices services(scene);
    selection_preview::destroy(task, services.declarations(), services);
}
void TitleScene::exec_selection_camera(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_selection_camera);
    const auto primary = player_initialization::bind_primary_view(task);
    scene.display_.update_selection_camera({primary.rotation, primary.position});
}
// These are the source task callback boundaries, reached by the real scheduler.
// No actor update or render result is fabricated while its implementation is missing.
void TitleScene::exec_selection_sonic(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_selection_sonic);
    scene.register_callback(display_selection_sonic);
    scene.register_callback(initialize_player_auxiliary);
    sonic::Context context{scene.session_.players_, scheduler, task, scene.display_.arithmetic()};
    context.random_seed = &scene.session_.bootstrap_.random_seed;
    context.model_matrices = &scene.session_.model_matrices_;
    context.matrix_primitives = &scene.display_.matrix_primitives();
    context.rendering = &scene.display_;
    context.game_mode = &scene.session_.bootstrap_.game_mode;
    context.display = display_selection_sonic;
    context.stage = &scene.session_.stage_;
    context.collision_entries = &scene.session_.collision_entries_;
    sonic::bind_editor_state(context,
        {scene.session_.editor_status_, scene.session_.mission_editor_status_});
    context.alternate_model = &scene.session_.soft_reset_.metal_sonic;
    context.convert_to_global = [&scene](const PlayerOrientation &orientation, NinjaVector &vector) {
        return scene.display_.convert_player_to_global(orientation, vector);
    };
    context.events = &scene.session_.bootstrap_.event_work;
    context.auxiliary = initialize_player_auxiliary;
    // The imported parameter table contains all player rows.
    if (scene.session_.players_.gamma_assets)
        context.parameters = &scene.session_.players_.gamma_assets->parameters;
    // NOTSA: one borrowed GetAnalog/gravity view and the source pad/mask owners
    // the stand chain and shared ground physics read. Locals outlive sonic::run.
    PlayerInputRuntime input_runtime;
    input_runtime.stage = scene.session_.stage_;
    input_runtime.act = scene.session_.act_;
    input_runtime.current_character = scene.session_.bootstrap_.player_number;
    if (scene.input_.normalized_input) {
        for (std::size_t slot = 0; slot < input_runtime.normalized.size(); ++slot) {
            const auto &source = (*scene.input_.normalized_input)[slot];
            input_runtime.normalized[slot] = NormalizedPlayerInput{source.angle, source.magnitude};
        }
    }
    {
        const auto &players = scene.session_.players_.registry.players;
        for (std::size_t slot = 0;
             slot < input_runtime.no_control_timer.size() && slot < players.size(); ++slot) {
            const auto &player = players[slot];
            if (player && player->physics) {
                if (const auto timer = player_no_control_timer(*player->physics))
                    input_runtime.no_control_timer[slot] = static_cast<std::uint16_t>(*timer);
            }
        }
    }
    context.input_runtime = &input_runtime;
    context.bootstrap = &scene.session_.bootstrap_;
    GameLogicEnginePads engine_pads;
    GameControllerButtonMasks button_masks;
    if (scene.input_.pad_held && scene.input_.pad_pressed) {
        for (std::size_t slot = 0; slot < engine_pads.records.size(); ++slot) {
            engine_pads.records[slot].write_u32(
                GameLogicController::held_offset,
                scene.input_.pad_held(static_cast<std::uint8_t>(slot)));
            engine_pads.records[slot].write_u32(
                GameLogicController::pressed_offset,
                scene.input_.pad_pressed(static_cast<std::uint8_t>(slot)));
        }
        context.pads = &engine_pads;
    }
    if (scene.input_.button_masks) {
        button_masks = ::sadx::button_masks_from(scene.input_.button_masks());
        context.button_masks = &button_masks;
    }
    sonic::bind_event_work(context);
    const auto &assets = scene.session_.players_.sonic_animation_assets;
    if (!assets) {
        sonic::run(context);
        return;
    }
    context.animation_table = &assets->table();
    context.model = assets->model();
    context.act = &scene.session_.act_;
    context.scene = &scene.session_.character_scene_;
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    context.character_textures = texture_views.catalog(scene.session_.character_resources_.loaded());
    context.texture_state = scene.session_.regular_resources_.state();
    context.texture_services = &texture_services;
    animation::Runtime animation{scheduler.work_arena().get(), assets->resources(),
                                 &scene.session_.character_scene_.objects};
    context.animation = &animation;
    if (scene.session_.lighting_ && scene.session_.character_pack_) {
        const ModelDrawEnvironment environment{*scene.session_.character_pack_,
            scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
            *scene.session_.lighting_};
        context.model_environment = &environment;
        context.display_palette = [&scene](std::int32_t value) {
            PreviewServices(scene).select_palette(value);
        };
        sonic::run(context);
        return;
    }
    sonic::run(context);
}
// NOTSA: native boundary for SonicDisplay; the caller owns the source invocation.
void TitleScene::display_selection_sonic(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, display_selection_sonic);
    sonic::Context context{scene.session_.players_, scheduler, task, scene.display_.arithmetic()};
    context.random_seed = &scene.session_.bootstrap_.random_seed;
    context.model_matrices = &scene.session_.model_matrices_;
    context.matrix_primitives = &scene.display_.matrix_primitives();
    context.rendering = &scene.display_;
    context.game_mode = &scene.session_.bootstrap_.game_mode;
    context.display = display_selection_sonic;
    const auto &assets = scene.session_.players_.sonic_animation_assets;
    if (!assets)
        throw flow::UnrecoveredGameFlowCall("native_sonic_display_assets");
    auto *model = assets->model();
    context.model = model;
    context.scene = &scene.session_.character_scene_;
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    context.character_textures = texture_views.catalog(scene.session_.character_resources_.loaded());
    context.texture_state = scene.session_.regular_resources_.state();
    context.texture_services = &texture_services;
    if (!scene.session_.lighting_ || !scene.session_.character_pack_)
        throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
    const ModelDrawEnvironment environment{*scene.session_.character_pack_,
        scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
        *scene.session_.lighting_};
    context.model_environment = &environment;
    context.display_palette = [&scene](std::int32_t value) {
        PreviewServices(scene).select_palette(value);
    };
    sonic::display(context, task);
}
void TitleScene::exec_selection_miles(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_selection_miles);
    scene.register_callback(display_selection_miles);
    scene.register_callback(destroy_selection_miles);
    scene.register_callback(initialize_player_auxiliary);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    miles_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_miles, destroy_selection_miles, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services,
        scene.session_.character_scene_};
    context.model_matrices = &scene.session_.model_matrices_;
    context.frame_mode = &scene.session_.frame_mode();
    context.collision_entries = &scene.session_.collision_entries_;
    context.held_buttons = scene.input_.pad_held;
    context.jump_buttons = scene.input_.jump_mask;
    context.attack_buttons = scene.input_.action_mask;
    context.grab_buttons = scene.input_.grab_mask;
    // NOTSA: one borrowed GetAnalog view over the same session input, stage and
    // player-number owners for the shared ground leaf.
    PlayerInputRuntime miles_input_runtime;
    miles_input_runtime.stage = scene.session_.stage_;
    miles_input_runtime.act = scene.session_.act_;
    miles_input_runtime.current_character = scene.session_.bootstrap_.player_number;
    if (scene.input_.normalized_input) {
        for (std::size_t slot = 0; slot < miles_input_runtime.normalized.size(); ++slot) {
            const auto &source = (*scene.input_.normalized_input)[slot];
            miles_input_runtime.normalized[slot] =
                NormalizedPlayerInput{source.angle, source.magnitude};
        }
    }
    const auto &miles_players = scene.session_.players_.registry.players;
    for (std::size_t slot = 0;
         slot < miles_input_runtime.no_control_timer.size() && slot < miles_players.size();
         ++slot) {
        const auto &player = miles_players[slot];
        if (player && player->physics) {
            if (const auto timer = player_no_control_timer(*player->physics))
                miles_input_runtime.no_control_timer[slot] =
                    static_cast<std::uint16_t>(*timer);
        }
    }
    context.input_runtime = &miles_input_runtime;
    context.display_palette = [&scene](std::int32_t value) {
        PreviewServices(scene).select_palette(value);
    };
    if (scene.session_.lighting_ && scene.session_.character_pack_) {
        const ModelDrawEnvironment environment{*scene.session_.character_pack_,
            scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
            *scene.session_.lighting_};
        context.model_environment = &environment;
        miles_selection::run(context, task);
        return;
    }
    miles_selection::run(context, task);
}
// NOTSA: native boundary for MilesDisplay; the caller owns the source invocation.
void TitleScene::display_selection_miles(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, display_selection_miles);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    miles_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_miles, destroy_selection_miles, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services,
        scene.session_.character_scene_};
    context.model_matrices = &scene.session_.model_matrices_;
    context.frame_mode = &scene.session_.frame_mode();
    context.collision_entries = &scene.session_.collision_entries_;
    context.held_buttons = scene.input_.pad_held;
    context.attack_buttons = scene.input_.action_mask;
    context.grab_buttons = scene.input_.grab_mask;
    context.display_palette = [&scene](std::int32_t value) {
        PreviewServices(scene).select_palette(value);
    };
    if (!scene.session_.lighting_ || !scene.session_.character_pack_)
        throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
    const ModelDrawEnvironment environment{*scene.session_.character_pack_,
        scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
        *scene.session_.lighting_};
    context.model_environment = &environment;
    miles_selection::display(context, task);
}
void TitleScene::destroy_selection_miles(TaskScheduler &, const TaskHandle &) {
    throw flow::UnrecoveredGameFlowCall("native_miles_destruct");
}
void TitleScene::exec_selection_knuckles(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_selection_knuckles);
    scene.register_callback(display_selection_knuckles);
    scene.register_callback(destroy_selection_knuckles);
    scene.register_callback(initialize_player_auxiliary);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    knuckles_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_knuckles, destroy_selection_knuckles, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services,
        scene.session_.character_scene_};
    context.model_matrices = &scene.session_.model_matrices_;
    context.collision_entries = &scene.session_.collision_entries_;
    const editor::View editor_state{scene.session_.editor_status_,
                                    scene.session_.mission_editor_status_};
    context.editor_state = &editor_state;
    context.held_buttons = scene.input_.pad_held;
    context.jump_buttons = scene.input_.jump_mask;
    context.attack_buttons = scene.input_.action_mask;
    context.grab_buttons = scene.input_.grab_mask;
    // NOTSA: one borrowed GetAnalog view over the same session input, stage and
    // player-number owners for the shared ground and fall leaves.
    PlayerInputRuntime input_runtime;
    input_runtime.stage = scene.session_.stage_;
    input_runtime.act = scene.session_.act_;
    input_runtime.current_character = scene.session_.bootstrap_.player_number;
    if (scene.input_.normalized_input) {
        for (std::size_t slot = 0; slot < input_runtime.normalized.size(); ++slot) {
            const auto &source = (*scene.input_.normalized_input)[slot];
            input_runtime.normalized[slot] = NormalizedPlayerInput{source.angle, source.magnitude};
        }
    }
    const auto &players = scene.session_.players_.registry.players;
    for (std::size_t slot = 0;
         slot < input_runtime.no_control_timer.size() && slot < players.size(); ++slot) {
        const auto &player = players[slot];
        if (player && player->physics) {
            if (const auto timer = player_no_control_timer(*player->physics))
                input_runtime.no_control_timer[slot] = static_cast<std::uint16_t>(*timer);
        }
    }
    context.input_runtime = &input_runtime;
    if (scene.session_.lighting_ && scene.session_.character_pack_) {
        const ModelDrawEnvironment environment{*scene.session_.character_pack_,
            scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
            *scene.session_.lighting_};
        context.model_environment = &environment;
        context.display_palette = [&scene](std::int32_t value) {
            PreviewServices(scene).select_palette(value);
        };
        knuckles_selection::run(context, task);
        return;
    }
    knuckles_selection::run(context, task);
}
// NOTSA: native boundary for KnucklesDisplay; the caller owns the source invocation.
void TitleScene::display_selection_knuckles(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, display_selection_knuckles);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    knuckles_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_knuckles, destroy_selection_knuckles, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services,
        scene.session_.character_scene_};
    context.model_matrices = &scene.session_.model_matrices_;
    context.collision_entries = &scene.session_.collision_entries_;
    const editor::View editor_state{scene.session_.editor_status_,
                                    scene.session_.mission_editor_status_};
    context.editor_state = &editor_state;
    context.held_buttons = scene.input_.pad_held;
    context.attack_buttons = scene.input_.action_mask;
    if (!scene.session_.lighting_ || !scene.session_.character_pack_)
        throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
    const ModelDrawEnvironment environment{*scene.session_.character_pack_,
        scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
        *scene.session_.lighting_};
    context.model_environment = &environment;
    context.display_palette = [&scene](std::int32_t value) {
        PreviewServices(scene).select_palette(value);
    };
    knuckles_selection::display(context, task);
}
void TitleScene::destroy_selection_knuckles(TaskScheduler &, const TaskHandle &) {
    throw flow::UnrecoveredGameFlowCall("native_knuckles_destruct");
}
void TitleScene::exec_selection_amy(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_selection_amy);
    scene.register_callback(display_selection_amy);
    scene.register_callback(destroy_selection_amy);
    scene.register_callback(initialize_player_auxiliary);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    amy_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_amy, destroy_selection_amy, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services,
        scene.session_.character_scene_};
    context.model_matrices = &scene.session_.model_matrices_;
    context.collision_entries = &scene.session_.collision_entries_;
    const editor::View editor_state{scene.session_.editor_status_,
                                    scene.session_.mission_editor_status_};
    context.editor_state = &editor_state;
    context.held_buttons = scene.input_.pad_held;
    context.jump_buttons = scene.input_.jump_mask;
    context.attack_buttons = scene.input_.action_mask;
    context.grab_buttons = scene.input_.grab_mask;
    // NOTSA: one borrowed GetAnalog view over the same session input, stage and
    // player-number owners for the shared ground and fall leaves.
    PlayerInputRuntime amy_input_runtime;
    amy_input_runtime.stage = scene.session_.stage_;
    amy_input_runtime.act = scene.session_.act_;
    amy_input_runtime.current_character = scene.session_.bootstrap_.player_number;
    if (scene.input_.normalized_input) {
        for (std::size_t slot = 0; slot < amy_input_runtime.normalized.size(); ++slot) {
            const auto &source = (*scene.input_.normalized_input)[slot];
            amy_input_runtime.normalized[slot] = NormalizedPlayerInput{source.angle, source.magnitude};
        }
    }
    const auto &amy_players = scene.session_.players_.registry.players;
    for (std::size_t slot = 0;
         slot < amy_input_runtime.no_control_timer.size() && slot < amy_players.size(); ++slot) {
        const auto &player = amy_players[slot];
        if (player && player->physics) {
            if (const auto timer = player_no_control_timer(*player->physics))
                amy_input_runtime.no_control_timer[slot] = static_cast<std::uint16_t>(*timer);
        }
    }
    context.input_runtime = &amy_input_runtime;
    if (scene.session_.lighting_ && scene.session_.character_pack_) {
        const ModelDrawEnvironment environment{*scene.session_.character_pack_,
            scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
            *scene.session_.lighting_};
        context.model_environment = &environment;
        context.display_palette = [&scene](std::int32_t value) {
            PreviewServices(scene).select_palette(value);
        };
        amy_selection::run(context, task);
        return;
    }
    amy_selection::run(context, task);
}
// NOTSA: native boundary for AmyDisplay; the caller owns the source invocation.
void TitleScene::display_selection_amy(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, display_selection_amy);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    amy_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_amy, destroy_selection_amy, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services,
        scene.session_.character_scene_};
    context.model_matrices = &scene.session_.model_matrices_;
    context.collision_entries = &scene.session_.collision_entries_;
    const editor::View editor_state{scene.session_.editor_status_,
                                    scene.session_.mission_editor_status_};
    context.editor_state = &editor_state;
    if (!scene.session_.lighting_ || !scene.session_.character_pack_)
        throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
    const ModelDrawEnvironment environment{*scene.session_.character_pack_,
        scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
        *scene.session_.lighting_};
    context.model_environment = &environment;
    context.display_palette = [&scene](std::int32_t value) {
        PreviewServices(scene).select_palette(value);
    };
    amy_selection::display(context, task);
}
void TitleScene::destroy_selection_amy(TaskScheduler &, const TaskHandle &) {
    throw flow::UnrecoveredGameFlowCall("native_amy_destruct");
}
void TitleScene::exec_selection_big(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_selection_big);
    scene.register_callback(display_selection_big);
    scene.register_callback(destroy_selection_big);
    scene.register_callback(initialize_player_auxiliary);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    big_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_big, destroy_selection_big, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services,
        scene.session_.character_scene_};
    context.model_matrices = &scene.session_.model_matrices_;
    context.collision_entries = &scene.session_.collision_entries_;
    context.held_buttons = scene.input_.pad_held;
    context.jump_buttons = scene.input_.jump_mask;
    context.attack_buttons = scene.input_.action_mask;
    context.grab_buttons = scene.input_.grab_mask;
    // NOTSA: one borrowed GetAnalog view over the same session input, stage and
    // player-number owners for the shared air-acceleration and speed leaves.
    PlayerInputRuntime input_runtime;
    input_runtime.stage = scene.session_.stage_;
    input_runtime.act = scene.session_.act_;
    input_runtime.current_character = scene.session_.bootstrap_.player_number;
    if (scene.input_.normalized_input) {
        for (std::size_t slot = 0; slot < input_runtime.normalized.size(); ++slot) {
            const auto &source = (*scene.input_.normalized_input)[slot];
            input_runtime.normalized[slot] = NormalizedPlayerInput{source.angle, source.magnitude};
        }
    }
    const auto &players = scene.session_.players_.registry.players;
    for (std::size_t slot = 0;
         slot < input_runtime.no_control_timer.size() && slot < players.size(); ++slot) {
        const auto &player = players[slot];
        if (player && player->physics) {
            if (const auto timer = player_no_control_timer(*player->physics))
                input_runtime.no_control_timer[slot] = static_cast<std::uint16_t>(*timer);
        }
    }
    context.input_runtime = &input_runtime;
    if (scene.session_.lighting_ && scene.session_.character_pack_) {
        const ModelDrawEnvironment environment{*scene.session_.character_pack_,
            scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
            *scene.session_.lighting_};
        context.model_environment = &environment;
        context.display_palette = [&scene](std::int32_t value) {
            PreviewServices(scene).select_palette(value);
        };
        big_selection::run(context, task);
        return;
    }
    big_selection::run(context, task);
}
// NOTSA: native boundary for BigDisplay; the source display callback and the
// exec common tail share the recovered core body.
void TitleScene::display_selection_big(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, display_selection_big);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    big_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_big, destroy_selection_big, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services,
        scene.session_.character_scene_};
    context.model_matrices = &scene.session_.model_matrices_;
    context.collision_entries = &scene.session_.collision_entries_;
    if (!scene.session_.lighting_ || !scene.session_.character_pack_)
        throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
    const ModelDrawEnvironment environment{*scene.session_.character_pack_,
        scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
        *scene.session_.lighting_};
    context.model_environment = &environment;
    context.display_palette = [&scene](std::int32_t value) {
        PreviewServices(scene).select_palette(value);
    };
    big_selection::display(context, task);
}
void TitleScene::destroy_selection_big(TaskScheduler &, const TaskHandle &) {
    throw flow::UnrecoveredGameFlowCall("native_big_destruct");
}
void TitleScene::exec_selection_gamma(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_selection_gamma);
    scene.register_callback(display_selection_gamma);
    scene.register_callback(destroy_selection_gamma);
    scene.register_callback(initialize_player_auxiliary);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                         scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    gamma_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_gamma, destroy_selection_gamma, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services, scene.session_.sprites_,
        scene.session_.character_scene_};
    context.collision_entries = &scene.session_.collision_entries_;
    const editor::View editor_state{scene.session_.editor_status_,
                                    scene.session_.mission_editor_status_};
    context.editor_state = &editor_state;
    context.normalized_input = scene.input_.normalized_input;
    // NOTSA: one borrowed GetAnalog view over the same session input, stage and
    // player-number owners; the normalized analog array is referenced, not copied
    // into a second input owner.
    PlayerInputRuntime input_runtime;
    input_runtime.stage = scene.session_.stage_;
    input_runtime.act = scene.session_.act_;
    input_runtime.current_character = scene.session_.bootstrap_.player_number;
    if (scene.input_.normalized_input) {
        for (std::size_t slot = 0; slot < input_runtime.normalized.size(); ++slot) {
            const auto &source = (*scene.input_.normalized_input)[slot];
            input_runtime.normalized[slot] = NormalizedPlayerInput{source.angle, source.magnitude};
        }
    }
    const auto &players = scene.session_.players_.registry.players;
    for (std::size_t slot = 0;
         slot < input_runtime.no_control_timer.size() && slot < players.size(); ++slot) {
        const auto &player = players[slot];
        if (player && player->physics) {
            if (const auto timer = player_no_control_timer(*player->physics))
                input_runtime.no_control_timer[slot] = static_cast<std::uint16_t>(*timer);
        }
    }
    context.input_runtime = &input_runtime;
    context.controller = [&scene](std::uint8_t slot) {
        if (slot >= 8 || !scene.input_.action_mask || !scene.input_.pad_held || !scene.input_.pad_pressed)
            throw flow::UnrecoveredGameFlowCall("native_gamma_target_effects_controller_slot");
        return gamma_selection::Context::ControllerSample{scene.input_.action_mask(),
                                                          scene.input_.pad_held(slot),
                                                          scene.input_.pad_pressed(slot)};
    };
    context.play_effect = [&scene](std::int32_t tone) {
        auto queue = scene.session_.sound_queue();
        sound_effects::play_one_shot(tone, nullptr, 0, 0, queue);
    };
    context.model_matrices = &scene.session_.model_matrices_;
    // The source common tail calls E102Display inside this invocation.
    if (!scene.session_.lighting_)
        throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
    const ModelDrawEnvironment environment{*scene.session_.character_pack_,
        scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
        *scene.session_.lighting_};
    context.model_environment = &environment;
    context.display_palette = [&scene](std::int32_t value) {
        PreviewServices(scene).select_palette(value);
    };
    // NOTSA: the executed logic ticks advance the event action timer.
    context.logic_increment = [&scene] {
        return scene.session_.frame_mode().logic_increment;
    };
    gamma_selection::run(context, task);
}
// NOTSA: native boundary for E102Display; source seam declared in the Gamma core.
void TitleScene::display_selection_gamma(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, display_selection_gamma);
    CharacterTextureViews texture_views(scene.session_.character_resources_.assets(),
                                        scene.session_.character_resources_.lists());
    auto texture_services = scene.session_.regular_texture_services();
    gamma_selection::Context context{scene.session_.players_, scheduler,
        scene.session_.bootstrap_, scene.display_, task,
        scene.session_.stage_, scene.session_.act_,
        display_selection_gamma, destroy_selection_gamma, initialize_player_auxiliary,
        texture_views.catalog(scene.session_.character_resources_.loaded()),
        scene.session_.regular_resources_.state(), &texture_services, scene.session_.sprites_,
        scene.session_.character_scene_};
    // The display borrows the same session InstanceMatrices the exec/weld path uses, so
    // CalcMMMatrix writes and GetMMMatrix reads stay one canonical owner.
    context.model_matrices = &scene.session_.model_matrices_;
    context.collision_entries = &scene.session_.collision_entries_;
    if (!scene.session_.lighting_)
        throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
    const ModelDrawEnvironment environment{*scene.session_.character_pack_,
        scene.session_.character_scene_, scene.session_.bootstrap_.material_callback,
        *scene.session_.lighting_};
    context.model_environment = &environment;
    context.display_palette = [&scene](std::int32_t value) {
        PreviewServices(scene).select_palette(value);
    };
    context.logic_increment = [&scene] {
        return scene.session_.frame_mode().logic_increment;
    };
    gamma_selection::display(context, task);
}
// NOTSA: native boundary for E102Destruct; source seam declared in the Gamma core.
void TitleScene::destroy_selection_gamma(TaskScheduler &, const TaskHandle &) {
    throw flow::UnrecoveredGameFlowCall("native_gamma_E102Destruct");
}
// NOTSA: adapts the recovered CharBubble task to the live player registry, the
// shared CRT seed owner, the frame timing owner, the display blend state and
// the renderer callbacks. Missing fixture facts stop at their source owner.
struct TitleScene::PlayerAuxiliaryServices final : char_bubble::Services {
    explicit PlayerAuxiliaryServices(TitleScene &owner) : scene(owner) {}
    TitleScene &scene;

    std::uint16_t character_id() override {
        auto &registry = scene.session_.players_.registry;
        if (!registry.primary.empty() && registry.primary[0])
            return registry.primary[0]->character_id;
        return scene.session_.bootstrap_.player_number;
    }
    std::optional<char_bubble::Player> player(std::int32_t index) override {
        auto &registry = scene.session_.players_.registry;
        if (index < 0 || static_cast<std::size_t>(index) >= registry.primary.size())
            return std::nullopt;
        if (!registry.primary[static_cast<std::size_t>(index)])
            return std::nullopt;
        char_bubble::Player player;
        player.index = static_cast<std::uint8_t>(index);
        return player;
    }
    std::uint8_t secondary_mode(char_bubble::Player player) override {
        auto &registry = scene.session_.players_.registry;
        const auto &task = registry.primary[player.index];
        if (!task)
            throw char_bubble::Error(char_bubble::Boundary::SecondaryMode);
        const auto mode = player_initialization::secondary_mode(*task);
        if (!mode)
            throw char_bubble::Error(char_bubble::Boundary::SecondaryMode);
        return *mode;
    }
    std::uint32_t shadow_attributes_top(char_bubble::Player player) override {
        auto &registry = scene.session_.players_.registry;
        const auto &record = registry.players[player.index];
        if (!record || !record->physics ||
            !record->physics->shadow_prior_attributes_top)
            throw char_bubble::Error(char_bubble::Boundary::Spawn);
        return *record->physics->shadow_prior_attributes_top;
    }
    float animation_frame(char_bubble::Player player) override {
        auto &registry = scene.session_.players_.registry;
        const auto &record = registry.players[player.index];
        if (!record || !record->physics)
            throw char_bubble::Error(char_bubble::Boundary::AnimationFrame);
        const auto frame = sadx::animation_frame(*record->physics);
        if (!frame)
            throw char_bubble::Error(char_bubble::Boundary::AnimationFrame);
        return *frame;
    }
    std::uint32_t random() override {
        return crt_rand_seed_6443bf(scene.session_.bootstrap_.random_seed);
    }
    std::int32_t pending_logic_ticks() override {
        return scene.session_.timing_.pending_logic_ticks;
    }
    std::uint32_t truncate_index(float encoded) override {
        auto &arithmetic = scene.display_.arithmetic();
        return crt_ftol_low32(arithmetic.from_float(encoded), arithmetic);
    }
    void set_blend(std::uint32_t target, std::uint32_t mode) override {
        scene.set_blend(target, mode);
    }
    void draw_sprite(const char_bubble::Sprite &, unsigned,
                     std::uint32_t) override {
        throw char_bubble::Error(char_bubble::Boundary::Sprite);
    }
};
namespace {
const char *char_bubble_message(char_bubble::Boundary boundary) {
    switch (boundary) {
    case char_bubble::Boundary::Task:
        return "native_char_bubble_task";
    case char_bubble::Boundary::Callbacks:
        return "native_char_bubble_callbacks";
    case char_bubble::Boundary::PrimaryWork:
        return "native_char_bubble_primary_work";
    case char_bubble::Boundary::Arena:
        return "native_char_bubble_arena";
    case char_bubble::Boundary::PlayerIndex:
        return "native_char_bubble_player_index";
    case char_bubble::Boundary::Registry:
        return "native_char_bubble_registry";
    case char_bubble::Boundary::Selection:
        return "native_char_bubble_selection";
    case char_bubble::Boundary::NullRow:
        return "native_char_bubble_null_row";
    case char_bubble::Boundary::SecondaryMode:
        return "native_char_bubble_secondary_mode";
    case char_bubble::Boundary::CharacterTable:
        return "native_char_bubble_character_table";
    case char_bubble::Boundary::RandomPrimed:
    case char_bubble::Boundary::RandomIdle:
        return "native_char_bubble_random";
    case char_bubble::Boundary::Spawn:
        return "native_char_bubble_spawn";
    case char_bubble::Boundary::AnimationFrame:
        return "native_char_bubble_animation_frame";
    case char_bubble::Boundary::Work:
        return "native_char_bubble_work";
    case char_bubble::Boundary::ListHead:
    case char_bubble::Boundary::NodePrevious:
    case char_bubble::Boundary::NodeNext:
    case char_bubble::Boundary::NodeRelease:
        return "native_char_bubble_list";
    case char_bubble::Boundary::Chain:
        return "native_char_bubble_chain_update";
    case char_bubble::Boundary::Sprite:
        return "native_char_bubble_sprite";
    case char_bubble::Boundary::Blend:
        return "native_char_bubble_blend";
    }
    return "native_char_bubble_unknown";
}
} // namespace
void TitleScene::initialize_player_auxiliary(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, initialize_player_auxiliary);
    scene.register_callback(exec_player_auxiliary);
    scene.register_callback(display_player_auxiliary);
    scene.register_callback(destroy_player_auxiliary);
    PlayerAuxiliaryServices services(scene);
    try {
        char_bubble::initialize(scheduler, task, &char_bubble::character_bubble_table(),
                                services,
                                {exec_player_auxiliary, display_player_auxiliary,
                                 destroy_player_auxiliary});
    } catch (const char_bubble::Error &error) {
        throw flow::UnrecoveredGameFlowCall(char_bubble_message(error.boundary));
    }
}
void TitleScene::exec_player_auxiliary(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_player_auxiliary);
    PlayerAuxiliaryServices services(scene);
    try {
        char_bubble::update(scheduler, task, services);
    } catch (const char_bubble::Error &error) {
        throw flow::UnrecoveredGameFlowCall(char_bubble_message(error.boundary));
    }
}
void TitleScene::display_player_auxiliary(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, display_player_auxiliary);
    PlayerAuxiliaryServices services(scene);
    try {
        char_bubble::display(scheduler, task, services);
    } catch (const char_bubble::Error &error) {
        throw flow::UnrecoveredGameFlowCall(char_bubble_message(error.boundary));
    }
}
void TitleScene::destroy_player_auxiliary(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, destroy_player_auxiliary);
    (void)scene;
    try {
        char_bubble::destroy(scheduler, task);
    } catch (const char_bubble::Error &error) {
        throw flow::UnrecoveredGameFlowCall(char_bubble_message(error.boundary));
    }
}
void TitleScene::exec_selection_question(TaskScheduler &scheduler, const TaskHandle &task) {
    auto &scene = callback_scene(scheduler, exec_selection_question);
    if (!scene.session_.character_selection_assets_)
        throw flow::UnrecoveredGameFlowCall("native_character_selection_assets");
    const auto primary = player_initialization::bind_primary_view(task);
    const auto &assets = *scene.session_.character_selection_assets_;
    if (!scene.session_.lighting_)
        throw flow::UnrecoveredGameFlowCall("native_stage_lighting_tables");
    const ModelDrawEnvironment environment{
        *scene.session_.character_pack_, scene.session_.character_scene_,
        scene.session_.bootstrap_.material_callback, *scene.session_.lighting_};
    scene.display_.draw_selection_question({primary.rotation, primary.position},
        scene.session_.secondary_loop_count_, {assets.question_object, assets.question_menu_texture},
        environment,
        [&scene](std::uint32_t texture) {
            scene.select_menu_texture(static_cast<file_select_display::MenuTexture>(texture));
        });
}
} // namespace sadx::native
