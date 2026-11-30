// Existing imported Amy contract and the three mode-zero child callbacks.
#include "apps/native_amy_actor_assets.hpp"
#include "engine/task.hpp"
#include "player/amy_selection_core.hpp"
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
struct AmyEffectFake final : sadx::character_initialization_effect::Calls {
    std::array<sadx::character_initialization_effect::Handle, 3> objects{};
    sadx::character_initialization_effect::Handle motion = 0;
    sadx::character_initialization_effect::Handle sibling_object = 0, sibling_value = 0;
    bool present = true;
    unsigned face_updates = 0;
    const sadx::character_initialization_effect::FaceWork *stored_face = nullptr;
    sadx::character_initialization_effect::Handle object_slot(unsigned index) override {
        return objects.at(index - 30);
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
struct AmyChildFake final : sadx::amy_selection::ChildCalls {
    bool present = true;
    bool match = true;
    std::uint16_t requested = 0;
    sadx::character_pack::ResourceId root = 0;
    sadx::character_pack::ResourceId last_object = 0, last_model = 0;
    unsigned stores = 0;
    sadx::NinjaVector speed{};
    float cosine_value = 1.0f;
    sadx::X87Context fp{0x37f};
    unsigned deform_b_calls = 0, trail_c_calls = 0;
    sadx::character_pack::ResourceId last_source = 0, last_destination = 0;
    std::int32_t last_angle = 0;
    sadx::amy_selection::ChildPlayer player(std::uint8_t) override {
        return {present, requested};
    }
    sadx::character_pack::ResourceId action_object(std::uint16_t) override {
        return match ? root : root + 1;
    }
    sadx::character_pack::ResourceId root_object() override { return root; }
    void set_object_model(sadx::character_pack::ResourceId object,
                          sadx::character_pack::ResourceId model) override {
        last_object = object;
        last_model = model;
        ++stores;
    }
    sadx::NinjaVector motion_speed(std::uint8_t) override { return speed; }
    float cosine(std::int32_t) override { return cosine_value; }
    sadx::fidelity::Context &arithmetic() override { return fp; }
    void deform_trail_b(std::uint8_t, sadx::character_pack::ResourceId source,
                        sadx::character_pack::ResourceId destination,
                        std::int32_t angle) override {
        ++deform_b_calls;
        last_source = source;
        last_destination = destination;
        last_angle = angle;
    }
    void update_trail_c(std::uint8_t, sadx::character_pack::ResourceId source,
                        sadx::character_pack::ResourceId destination) override {
        ++trail_c_calls;
        last_source = source;
        last_destination = destination;
    }
};
void check_children(sadx::TaskScheduler &scheduler, const sadx::native::AmyActorAssets &assets) {
    using namespace sadx;
    // Child A: the shared initialization-effect installer and its mode-zero body.
    {
        const auto created = scheduler.create_element(2, 3, nullptr);
        require(created && created.task, "effect child creation");
        const auto task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).player_index = 0;
        auto calls = std::make_shared<AmyEffectFake>();
        calls->objects = {assets.effect_objects[0], assets.effect_objects[1],
                          assets.effect_objects[2]};
        calls->motion = assets.effect_motion;
        auto work = std::make_shared<character_initialization_effect::TaskWork>();
        work->calls = calls;
        task->auxiliary_native_work = work;
        amy_selection::child_a_task(scheduler, task);
        require(work->allocation && task->motion_work == work->allocation,
                "effect work is the task motion work");
        require(work->face.sibling_object == assets.effect_objects[0] &&
                    work->face.original_object == assets.effect_objects[1] &&
                    work->face.morphed_object == assets.effect_objects[2] &&
                    work->face.motion == assets.effect_motion,
                "effect child copies AMY_OBJECTS rows 30/31/32 and AMY_MOTIONS 0");
        require(task->exec == character_initialization_effect::run &&
                    task->destructor == character_initialization_effect::destroy,
                "effect child installs the shared callbacks");
        character_initialization_effect::run(scheduler, task);
        require(calls->face_updates == 1 && calls->stored_face == &work->face &&
                    calls->sibling_object == assets.effect_objects[0] &&
                    calls->sibling_value == assets.effect_objects[1],
                "effect mode zero stores the face and restores the original object");
        require(player_initialization::bind_primary_view(task).mode == 1,
                "effect mode zero advances to idle");
        calls->sibling_object = 0;
        calls->sibling_value = 0;
        character_initialization_effect::destroy(scheduler, task);
        require(calls->sibling_object == assets.effect_objects[0] &&
                    calls->sibling_value == assets.effect_objects[1],
                "effect destructor restores the original object");
        require(static_cast<bool>(scheduler.free_task(task)), "effect free");
    }
    auto check_swap = [&](unsigned object_row, unsigned swapped, unsigned original,
                          void (*callback)(TaskScheduler &, const TaskHandle &),
                          void (*destructor)(TaskScheduler &, const TaskHandle &),
                          bool child_b) {
        require(assets.action_objects[0] == assets.root_object,
                "request zero Stand is bound to the root object");
        {
            const auto created = scheduler.create_element(3, 3, nullptr);
            require(created && created.task, "swap child creation");
            const auto task = created.task;
            player_initialization::establish_zeroed_primary(scheduler, task);
            player_initialization::bind_primary_view(task).player_index = 0;
            auto calls = std::make_shared<AmyChildFake>();
            calls->root = assets.root_object;
            auto work = std::make_shared<amy_selection::ChildSwapWork>();
            work->object = assets.swap_objects[object_row];
            work->swapped_model = assets.swap_models[swapped];
            work->original_model = assets.swap_models[original];
            work->calls = calls;
            task->auxiliary_native_work = work;
            callback(scheduler, task);
            require(player_initialization::bind_primary_view(task).mode == 1 &&
                        calls->last_object == work->object &&
                        calls->last_model == work->swapped_model && calls->stores == 1,
                    "swap mode zero installs the swapped model");
            require(task->destructor == destructor, "swap destructor installed");
            destructor(scheduler, task);
            require(calls->last_object == work->object &&
                        calls->last_model == work->original_model,
                    "swap destructor restores the original model");
            require(static_cast<bool>(scheduler.free_task(task)), "swap free");
        }
        {
            const auto created = scheduler.create_element(3, 3, nullptr);
            const auto task = created.task;
            player_initialization::establish_zeroed_primary(scheduler, task);
            auto calls = std::make_shared<AmyChildFake>();
            calls->root = assets.root_object;
            calls->match = false;
            auto work = std::make_shared<amy_selection::ChildSwapWork>();
            work->object = assets.swap_objects[object_row];
            work->swapped_model = assets.swap_models[swapped];
            work->original_model = assets.swap_models[original];
            work->calls = calls;
            task->auxiliary_native_work = work;
            callback(scheduler, task);
            require(player_initialization::bind_primary_view(task).mode == 0 &&
                        calls->stores == 0,
                    "swap returns while the action is not bound to the root object");
            require(static_cast<bool>(scheduler.free_task(task)), "swap gate free");
        }
        {
            const auto created = scheduler.create_element(3, 3, nullptr);
            const auto task = created.task;
            player_initialization::establish_zeroed_primary(scheduler, task);
            auto calls = std::make_shared<AmyChildFake>();
            calls->present = false;
            auto work = std::make_shared<amy_selection::ChildSwapWork>();
            work->calls = calls;
            task->auxiliary_native_work = work;
            callback(scheduler, task);
            require(task->exec != callback,
                    "swap requests deferred deletion for an absent player");
        }
        {
            const auto created = scheduler.create_element(3, 3, nullptr);
            const auto task = created.task;
            player_initialization::establish_zeroed_primary(scheduler, task);
            player_initialization::bind_primary_view(task).mode = 1;
            auto calls = std::make_shared<AmyChildFake>();
            calls->root = assets.root_object;
            auto work = std::make_shared<amy_selection::ChildSwapWork>();
            work->object = assets.swap_objects[object_row];
            work->swapped_model = assets.swap_models[swapped];
            work->original_model = assets.swap_models[original];
            work->calls = calls;
            task->auxiliary_native_work = work;
            callback(scheduler, task);
            if (child_b) {
                require(calls->deform_b_calls == 1 && calls->trail_c_calls == 0,
                        "child B mode one deforms its trail mesh");
                require(calls->last_source == work->original_model &&
                            calls->last_destination == work->swapped_model &&
                            calls->last_angle == 0,
                        "child B transforms the original row into the swapped row");
            } else {
                require(calls->trail_c_calls == 1 && calls->deform_b_calls == 0,
                        "child C mode one updates its trail mesh");
                require(calls->last_source == work->original_model &&
                            calls->last_destination == work->swapped_model,
                        "child C steers the original row into the swapped row");
            }
            require(calls->last_object == work->object &&
                        calls->last_model == work->swapped_model && calls->stores == 1,
                    "mode one republishes the swapped model");
            require(static_cast<bool>(scheduler.free_task(task)), "swap trail free");
        }
    };
    check_swap(0, 1, 0, amy_selection::child_b_task, amy_selection::child_b_destruct, true);
    check_swap(1, 3, 2, amy_selection::child_c_task, amy_selection::child_c_destruct, false);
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
            const auto assets = native::app::load_amy_actor_assets(directory, pack);
            require(assets.animation_table && assets.animation_table->records.size() == 102,
                    "all 102 table rows");
            require(assets.declarations.size() == 80, "80 action declarations");
            require(assets.declarations[69].status == native::ActorResourceStatus::Loaded &&
                        assets.declarations[69].action.identity == assets.stand.identity &&
                        assets.animation_table->records.at(0).action.identity ==
                            assets.stand.identity,
                    "request zero is the imported Stand identity");
            require(assets.recipes[76].resource.status ==
                            native::ActorResourceStatus::Unavailable &&
                        !assets.recipes[76].resource.boundary.empty() &&
                        assets.animation_table->records.at(76).action.status ==
                            animation::ResourceStatus::Unavailable,
                    "constructed row 76 stays explicitly unavailable");
            for (unsigned index = 0; index < 102; ++index) {
                const auto &recipe = assets.recipes[index];
                const auto &row = assets.animation_table->records.at(index);
                require(row.object_count == recipe.object_count &&
                            static_cast<std::int8_t>(row.mode) == recipe.mode &&
                            row.next == recipe.next &&
                            bits(row.transition_step) == bits(recipe.transition) &&
                            bits(row.frame_step) == bits(recipe.speed),
                        "recipe rows bind into the animation table");
            }
            require(assets.joins.size() == 18 && assets.joins[0].vertex_pairs != 0 &&
                        assets.join_pairs[0].size() == 8 && assets.joins[17].object == 0,
                    "weld rows and pair arrays bind");
            for (const auto object : assets.tail_objects) {
                require(object != 0 &&
                            pack.record(object).kind == character_pack::ResourceKind::Object,
                        "tail object identities bind");
            }
            for (const auto object : assets.direct_ahead_objects) {
                require(object != 0 &&
                            pack.record(object).kind == character_pack::ResourceKind::Object,
                        "direct-ahead object identities bind");
            }
            require(assets.collision_info.size() == 3, "three collision records");
            const auto stand = pack.resolve(assets.stand);
            const auto motion = pack.motion(stand.motion);
            require(motion.part_count == assets.recipes[0].object_count && motion.channels == 3 &&
                        motion.interpolation == 2,
                    "Stand motion identity");
            auto arena = std::make_shared<TaskWorkArena>();
            TaskScheduler scheduler;
            require(static_cast<bool>(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{})),
                    "scheduler pool");
            check_children(scheduler, assets);
            std::cout << "Amy assets: 80 declarations, 102 recipes, 18 weld rows; "
                         "effects and child B/C bodies\n";
            return 0;
        } catch (const std::exception &error) {
            std::cerr << "native Amy assets: " << error.what() << '\n';
            return 1;
        }
    }
}
