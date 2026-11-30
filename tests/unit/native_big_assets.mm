// Existing imported Big contract and the three mode-zero child callbacks.
#include "apps/native_big_actor_assets.hpp"
#include "engine/task.hpp"
#include "player/big_selection_core.hpp"
#include "player/character_initialization_effect.hpp"
#include "player/player_initialization.hpp"
#include <iostream>

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
std::uint32_t bits(float value) {
    std::uint32_t result;
    std::memcpy(&result, &value, 4);
    return result;
}
// NOTSA: the imported identities drive the real child bodies; no value is invented.
struct BigEffectFake final : sadx::character_initialization_effect::Calls {
    std::array<sadx::character_initialization_effect::Handle, 3> objects{};
    sadx::character_initialization_effect::Handle motion = 0;
    sadx::character_initialization_effect::Handle sibling_object = 0, sibling_value = 0;
    bool present = true;
    unsigned face_updates = 0;
    const sadx::character_initialization_effect::FaceWork *stored_face = nullptr;
    sadx::character_initialization_effect::Handle object_slot(unsigned index) override {
        return objects.at(index - 26);
    }
    sadx::character_initialization_effect::Handle motion_slot(unsigned) override {
        return motion;
    }
    void set_object_sibling(sadx::character_initialization_effect::Handle object,
                            sadx::character_initialization_effect::Handle sibling) override {
        sibling_object = object;
        sibling_value = sibling;
    }
    bool player_present(unsigned) override { return present; }
    void update_event_face(unsigned) override { ++face_updates; }
    void store_player_face(unsigned,
                           const sadx::character_initialization_effect::FaceWork *face) override {
        stored_face = face;
    }
    sadx::character_initialization_effect::EventFace event_face(unsigned) override { return {}; }
    sadx::character_initialization_effect::FaceTableRow
    face_table_row(sadx::character_initialization_effect::Handle, std::uint8_t) override {
        return {};
    }
    void apply_face_morph(const sadx::character_initialization_effect::FaceWork &,
                          sadx::character_initialization_effect::Handle) override {}
};
struct BigChildFake final : sadx::big_selection::ChildCalls {
    struct Trig final : sadx::big_selection::ChildRodTrig {
        sadx::fidelity::Context &fp;
        std::int32_t angle = -1;
        explicit Trig(sadx::fidelity::Context &fp) : fp(fp) {}
        sadx::X87Value cosine(std::int32_t value) override {
            angle = value;
            return fp.from_float(0.5f);
        }
    };
    sadx::fidelity::Context fp{0x27f};
    Trig trig{fp};
    bool present = true;
    float player_speed = 0;
    sadx::character_pack::ResourceId last_object = 0, last_model = 0;
    unsigned stores = 0, deforms = 0;
    std::int32_t deformed_angle = 0;
    bool player_present(std::uint8_t) override { return present; }
    void set_object_model(sadx::character_pack::ResourceId object,
                          sadx::character_pack::ResourceId model) override {
        last_object = object;
        last_model = model;
        ++stores;
    }
    float player_vertical_speed(std::uint8_t) override { return player_speed; }
    sadx::big_selection::ChildRodTrig &rod_trig() override { return trig; }
    sadx::fidelity::Context &arithmetic() override { return fp; }
    void deform_rod(std::int32_t angle) override {
        deformed_angle = angle;
        ++deforms;
    }
};
struct BigHudFake final : sadx::big_selection::HudCalls {
    sadx::big_selection::HudGuardState state{};
    unsigned draws = 0;
    sadx::big_selection::HudGuardState guards() override { return state; }
    void draw_weight_and_life() override { ++draws; }
};
void check_children(sadx::TaskScheduler &scheduler, const sadx::native::BigActorAssets &assets) {
    using namespace sadx;
    // Child A: the shared initialization-effect installer and its mode-zero body.
    {
        const auto created = scheduler.create_element(2, 3, nullptr);
        require(created && created.task, "Big effect child creation");
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).player_index = 0;
        auto calls = std::make_shared<BigEffectFake>();
        calls->objects = {assets.effect_objects[0], assets.effect_objects[1],
                          assets.effect_objects[2]};
        calls->motion = assets.effect_motion;
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = calls;
        task->auxiliary_native_work = work;
        big_selection::child_a_task(scheduler, task);
        require(work->allocation && task->motion_work == work->allocation,
                "Big effect work is the task motion work");
        require(work->face.sibling_object == assets.effect_objects[0] &&
                    work->face.original_object == assets.effect_objects[1] &&
                    work->face.morphed_object == assets.effect_objects[2] &&
                    work->face.motion == assets.effect_motion,
                "Big effect child copies BIG_OBJECTS rows 26/27/28 and BIG_MOTIONS 0");
        require(task->exec == character_initialization_effect::run &&
                    task->destructor == character_initialization_effect::destroy,
                "Big effect child installs the shared callbacks");
        character_initialization_effect::run(scheduler, task);
        require(calls->face_updates == 1 && calls->stored_face == &work->face &&
                    calls->sibling_object == assets.effect_objects[0] &&
                    calls->sibling_value == assets.effect_objects[1],
                "Big effect mode zero stores the face and restores the original object");
        require(player_initialization::bind_primary_view(task).mode == 1,
                "Big effect mode zero advances to idle");
        require(static_cast<bool>(scheduler.free_task(task)), "Big effect free");
    }
    // Child B: mode zero installs the destructor and the common tail stores
    // BIG_MODELS row 1 in BIG_OBJECTS row 27.
    {
        const auto created = scheduler.create_element(3, 3, nullptr);
        require(created && created.task, "Big child B creation");
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).player_index = 0;
        auto calls = std::make_shared<BigChildFake>();
        auto work = std::make_shared<big_selection::ChildSwapWork>();
        work->object = assets.swap_objects[0];
        work->swapped_model = assets.swap_models[1];
        work->original_model = assets.swap_models[0];
        work->calls = calls;
        task->auxiliary_native_work = work;
        big_selection::child_b_task(scheduler, task);
        require(player_initialization::bind_primary_view(task).mode == 1 &&
                    calls->last_object == work->object &&
                    calls->last_model == work->swapped_model && calls->stores == 1,
                "Big child B mode zero installs the swapped model");
        require(task->destructor == big_selection::child_b_destruct,
                "Big child B destructor installed");
        big_selection::child_b_destruct(scheduler, task);
        require(calls->last_model == work->original_model,
                "Big child B destructor restores the original model");
        require(static_cast<bool>(scheduler.free_task(task)), "Big child B free");
    }
    {
        const auto created = scheduler.create_element(3, 3, nullptr);
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).mode = 1;
        auto calls = std::make_shared<BigChildFake>();
        calls->present = false;
        auto work = std::make_shared<big_selection::ChildSwapWork>();
        work->object = assets.swap_objects[0];
        work->swapped_model = assets.swap_models[1];
        work->calls = calls;
        task->auxiliary_native_work = work;
        big_selection::child_b_task(scheduler, task);
        require(player_initialization::bind_primary_view(task).mode == 2 && calls->stores == 0,
                "Big child B marks mode two when the player task is absent");
        require(static_cast<bool>(scheduler.free_task(task)), "Big child B absent free");
    }
    {
        const auto created = scheduler.create_element(3, 3, nullptr);
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).mode = 1;
        auto calls = std::make_shared<BigChildFake>();
        calls->player_speed = 1.0f;
        auto work = std::make_shared<big_selection::ChildSwapWork>();
        work->object = assets.swap_objects[0];
        work->swapped_model = assets.swap_models[1];
        work->original_model = assets.swap_models[0];
        work->calls = calls;
        task->auxiliary_native_work = work;
        big_selection::child_b_task(scheduler, task);
        const auto view = player_initialization::bind_primary_view(task);
        require(view.mode == 1 && view.rotation[2] == 401,
                "Big child B chain stores the truncated rod angle");
        require(calls->trig.angle == 0x9000 && calls->deforms == 1 &&
                    calls->deformed_angle == 401,
                "Big child B chain deforms through the up-swing matrix");
        require(work->motion.vertical_speed == 0.98f && work->motion.swing_angle == 0x9000,
                "Big child B chain clamps and masks its motion work");
        require(calls->last_object == work->object && calls->last_model == work->swapped_model &&
                    calls->stores == 1,
                "Big child B chain still installs the swapped model");
        require(static_cast<bool>(scheduler.free_task(task)), "Big child B chain free");
    }
    // The fishing HUD installs BigHud_DrawWeightAndLife on its first tick. The
    // reached guard prefix suppresses the body (here, HideHud is negative); a
    // clear guard state submits one body call.
    {
        const auto created = scheduler.create_element(2, 6, nullptr);
        require(created && created.task, "Big HUD creation");
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        auto calls = std::make_shared<BigHudFake>();
        calls->state.hide_hud = -1;
        auto work = std::make_shared<big_selection::HudWork>();
        work->calls = calls;
        task->auxiliary_native_work = work;
        big_selection::hud_main(scheduler, task);
        require(player_initialization::bind_primary_view(task).mode == 1 &&
                    task->display == big_selection::hud_draw,
                "Big HUD mode zero installs the draw callback");
        big_selection::hud_main(scheduler, task);
        require(calls->draws == 0, "Big HUD hides its body while HideHud is negative");
        calls->state.hide_hud = 0;
        big_selection::hud_main(scheduler, task);
        require(calls->draws == 1, "Big HUD reaches the body once the guards are clear");
        require(static_cast<bool>(scheduler.free_task(task)), "Big HUD free");
    }
}
} // namespace
int main(int argc, char **argv) {
    @autoreleasepool {
        try {
            using namespace sadx;
            require(argc == 2, "expected imported directory");
            const std::filesystem::path directory(argv[1]);
            const auto pack = character_pack::CharacterPack::load(
                directory / "characters/sonic-selection.actions");
            const auto assets = native::app::load_big_actor_assets(directory, pack);
            require(assets.animation_table && assets.animation_table->records.size() == 105,
                    "all 105 table rows");
            require(assets.declarations.size() == 90 &&
                        assets.declarations[3].status == native::ActorResourceStatus::KnownNull,
                    "90 declarations with source null rows");
            require(assets.declarations[23].status == native::ActorResourceStatus::Loaded &&
                        assets.declarations[23].action.identity == assets.stand.identity &&
                        assets.animation_table->records.at(0).action.identity == assets.stand.identity,
                    "request zero is the imported Stand identity");
            require(assets.recipes[96].resource.status ==
                            native::ActorResourceStatus::Unavailable &&
                        !assets.recipes[96].resource.boundary.empty() &&
                        assets.animation_table->records.at(96).action.status ==
                            animation::ResourceStatus::Unavailable,
                    "constructed row 96 stays explicitly unavailable");
            for (unsigned index = 0; index < 105; ++index) {
                const auto &recipe = assets.recipes[index];
                const auto &row = assets.animation_table->records.at(index);
                require(row.object_count == recipe.object_count &&
                            static_cast<std::int8_t>(row.mode) == recipe.mode &&
                            row.next == recipe.next && bits(row.transition_step) == bits(recipe.transition) &&
                            bits(row.frame_step) == bits(recipe.speed),
                        "recipe rows bind into the animation table");
            }
            require(assets.joins.size() == 17 && assets.joins[0].vertex_pairs != 0 &&
                        assets.join_pairs[0].size() == 12 && assets.joins[16].object == 0,
                    "weld rows and pair arrays bind");
            for (const auto object : assets.direct_ahead_objects) {
                require(object != 0 &&
                            pack.record(object).kind == character_pack::ResourceKind::Object,
                        "direct-ahead object identities bind");
            }
            require(assets.collision_info.size() == 3, "three collision records");
            const auto stand = pack.resolve(assets.stand);
            const auto motion = pack.motion(stand.motion);
            require(motion.part_count == 73 && motion.frame_count == 32 && motion.channels == 3 &&
                        motion.interpolation == 2,
                    "Stand motion identity");
            auto arena = std::make_shared<TaskWorkArena>();
            TaskScheduler scheduler;
            require(static_cast<bool>(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{})),
                    "scheduler pool");
            check_children(scheduler, assets);
            std::cout << "Big assets: 90 declarations, 105 recipes, 17 weld rows; "
                         "effects, child B and HUD bodies\n";
            return 0;
        } catch (const std::exception &error) {
            std::cerr << "native Big assets: " << error.what() << '\n';
            return 1;
        }
    }
}
