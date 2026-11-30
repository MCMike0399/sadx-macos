// Imported Knuckles contract plus the real display submit through the private pack.
#include "apps/native_gamma_actor_assets.hpp"
#include "apps/native_lighting_assets.hpp"
#include "apps/native_regular_texture_assets.hpp"
#include "apps/native_knuckles_actor_assets.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_session.hpp"
#include "runtime/native_title_scene.hpp"
#include <iostream>
#include <set>
#include <vector>

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
void require(bool condition, const std::string &message) {
    if (!condition)
        throw std::runtime_error(message);
}
std::uint32_t bits(float value) {
    std::uint32_t result;
    std::memcpy(&result, &value, 4);
    return result;
}
} // namespace
namespace sadx::native {
// NOTSA: observe the real private Knuckles callback reaching its display submit.
struct KnucklesCallbackProbe {
    struct Result {
        std::string exec_stop, display_stop;
        std::size_t exec_commands = 0, display_commands = 0;
    };
    static Result run(Session &session, TitleScene &scene, Display &display) {
        session.logo_.initialize_heap();
        session.logo_.initialize_tasks();
        auto &scheduler = session.logo_.task_scheduler();
        const auto task = scene.create_task(7, 1, TitleScene::exec_selection_knuckles);
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::establish_zeroed_motion(scheduler, task);
        Result result;
        result.exec_stop = "none";
        try {
            task->exec(scheduler, task);
        } catch (const flow::UnrecoveredGameFlowCall &error) {
            result.exec_stop = error.what();
        }
        result.exec_commands = display.output().frame().commands.size();
        result.display_stop = "none";
        try {
            task->display(scheduler, task);
        } catch (const flow::UnrecoveredGameFlowCall &error) {
            result.display_stop = error.what();
        }
        result.display_commands = display.output().frame().commands.size();
        return result;
    }
};
} // namespace sadx::native
int main(int argc, char **argv) {
    @autoreleasepool {
        try {
            using namespace sadx;
            require(argc == 2, "expected imported directory");
            const std::filesystem::path directory(argv[1]);
            const auto pack = character_pack::CharacterPack::load(
                directory / "characters/sonic-selection.actions");
            const auto assets = native::app::load_knuckles_actor_assets(directory, pack);
            require(assets.animation_table && assets.animation_table->records.size() == 115,
                    "all 115 table rows");
            require(assets.declarations.size() == 90, "90 action declarations");
            require(assets.declarations[82].status == native::ActorResourceStatus::Loaded &&
                        assets.declarations[82].action.identity == assets.stand.identity &&
                        assets.animation_table->records.at(0).action.identity ==
                            assets.stand.identity,
                    "request zero is the imported Stand identity");
            require(assets.declarations[8].status == native::ActorResourceStatus::KnownNull,
                    "source null declaration");
            require(assets.recipes[36].resource.status ==
                            native::ActorResourceStatus::Unavailable &&
                        !assets.recipes[36].resource.boundary.empty() &&
                        assets.animation_table->records.at(36).action.status ==
                            animation::ResourceStatus::Unavailable,
                    "constructed row 36 stays explicitly unavailable");
            for (unsigned index = 0; index < 115; ++index) {
                const auto &recipe = assets.recipes[index];
                const auto &row = assets.animation_table->records.at(index);
                require(row.object_count == recipe.object_count &&
                            static_cast<std::int8_t>(row.mode) == recipe.mode &&
                            row.next == recipe.next &&
                            bits(row.transition_step) == bits(recipe.transition) &&
                            bits(row.frame_step) == bits(recipe.speed),
                        "recipe rows bind into the animation table");
            }
            require(assets.joins.size() == 30 && assets.joins[0].vertex_pairs != 0 &&
                        assets.join_pairs[0].size() == 8 && assets.joins[29].object == 0,
                    "weld rows and pair arrays bind");
            require(assets.equipment_objects.size() == 16 && assets.equipment_objects[0] != 0 &&
                        assets.equipment_objects[15] != 0 && assets.equipment_models.size() == 23 &&
                        assets.equipment_models[0] != 0 && assets.equipment_models[22] != 0,
                    "equipment object and model rows bind");
            require(assets.effect_objects.size() == 3 && assets.effect_objects[0] != 0 &&
                        assets.effect_objects[1] != 0 && assets.effect_objects[2] != 0 &&
                        assets.effect_motion != 0,
                    "initialization-effect object and motion rows bind");
            const auto effect_motion = pack.motion(assets.effect_motion);
            require(effect_motion.part_count == 2, "effect motion carries two shape parts");
            require(assets.collision_info.size() == 5, "five collision records");
            // The upgrade tail swaps KNUCKLES_OBJECTS rows 58..73 before the
            // display submit; prove those rows are part of the drawn action tree.
            character_pack::SceneState knuckles_scene(pack);
            const auto stand_action = pack.resolve(assets.stand);
            require(stand_action.object != 0, "Stand action object identity");
            std::vector<character_pack::ResourceId> pending{stand_action.object};
            std::set<character_pack::ResourceId> reachable;
            while (!pending.empty()) {
                const auto id = pending.back();
                pending.pop_back();
                if (!id || !reachable.insert(id).second)
                    continue;
                const auto &object = knuckles_scene.objects.object(id);
                if (object.child)
                    pending.push_back(object.child);
                if (object.sibling)
                    pending.push_back(object.sibling);
            }
            // The source Stand action carries the first eight equipment rows
            // (the right-hand chain). The other eight rows are the separate
            // left-hand chain and are outside this action tree in the original.
            for (std::size_t index = 0; index < 8; ++index)
                require(reachable.count(assets.equipment_objects[index]) == 1,
                        "the Stand action tree carries equipment rows 58..65");
            for (std::size_t index = 8; index < 16; ++index)
                require(reachable.count(assets.equipment_objects[index]) == 0,
                        "the separate hand chain stays outside the Stand action tree");
            const auto stand = pack.resolve(assets.stand);
            const auto motion = pack.motion(stand.motion);
            require(motion.part_count == assets.recipes[0].object_count &&
                        motion.frame_count == 32 && motion.channels == 3 &&
                        motion.interpolation == 2,
                    "Stand motion identity");
            const auto render_assets = native::app::load_assets(directory);
            auto shared_pack = std::make_shared<const character_pack::CharacterPack>(pack);
            frame::ModeState mode;
            native::Display display(directory / "system", mode);
            native::Session session(display.output(), shared_pack, display.frame_state(),
                                    display.arithmetic(), mode, render_assets.character_textures,
                                    1, [](std::uint32_t) {});
            audio::AudioConfiguration configuration{false, false, 0, 0, 0};
            session.attach_cleanup(display, configuration);
            session.attach_regular_textures(native::app::load_regular_texture_assets(directory));
            session.attach_lighting(native::app::load_lighting_assets(directory));
            session.load_player_assets(native::app::load_gamma_actor_assets(directory, pack));
            session.load_knuckles_assets(
                native::app::load_knuckles_actor_assets(directory, pack));
            const native::TitleAssets titles{};
            native::TitleScene scene(session, display, titles);
            const auto result = native::KnucklesCallbackProbe::run(session, scene, display);
            require(result.exec_stop == "none",
                    std::string("Knuckles exec stopped at: ") + result.exec_stop);
            require(result.display_stop == "none",
                    std::string("KnucklesDisplay stopped at: ") + result.display_stop);
            require(result.exec_commands > 0,
                    "the common-tail KnucklesDisplay submits body draw commands");
            require(result.display_commands > result.exec_commands,
                    "the task display callback submits another body frame");
            std::cout << "Knuckles assets: 90 declarations, 115 recipes, 30 weld rows, "
                         "16 equipment objects, 23 equipment models; KnucklesDisplay submits "
                      << result.exec_commands << " + "
                      << (result.display_commands - result.exec_commands)
                      << " body commands\n";
            return 0;
        } catch (const std::exception &error) {
            std::cerr << "native Knuckles assets: " << error.what() << '\n';
            return 1;
        }
    }
}
