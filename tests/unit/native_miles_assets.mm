// Imported Miles contract plus its real scheduled display invocation. No actor pose is supplied.
#include "apps/native_gamma_actor_assets.hpp"
#include "apps/native_lighting_assets.hpp"
#include "apps/native_miles_actor_assets.hpp"
#include "apps/native_regular_texture_assets.hpp"
#include "game/game_mode.hpp"
#include "runtime/miles_motion.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_session.hpp"
#include "runtime/native_title_scene.hpp"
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
} // namespace
namespace sadx::native {
// NOTSA: the observed draw submit and the source boundary each scenario stops at.
struct MilesProbeResult {
    std::string boundary;
    std::size_t draws = 0, vertices = 0;
};
// NOTSA: observe the real private Miles callback reaching its named seam. The
// fade scenario sets the task timer bit so the fade-driven rows 16/17 run with
// the imported Stand body; the normal scenario runs the idle tails and the fade
// tail counter.
struct MilesCallbackProbe {
    static MilesProbeResult run(Session &session, TitleScene &scene, bool fade) {
        session.logo_.initialize_heap();
        session.logo_.initialize_tasks();
        auto &scheduler = session.logo_.task_scheduler();
        const auto task = scene.create_task(7, 1, TitleScene::exec_selection_miles);
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::establish_zeroed_motion(scheduler, task);
        // The source selection preview schedules Miles as player slot 1.
        player_initialization::bind_primary_view(task).player_index = 1;
        if (fade)
            player_initialization::bind_task_timer_high(task) |= 0x0400;
        const auto count = [&scene]() {
            std::pair<std::size_t, std::size_t> totals{0, 0};
            for (const auto &command : scene.display_.output().frame().commands)
                if (const auto *draw = std::get_if<graphics::Draw>(&command)) {
                    ++totals.first;
                    totals.second += draw->vertices.size();
                }
            return totals;
        };
        const auto before = count();
        std::string boundary;
        try {
            task->exec(scheduler, task);
        } catch (const flow::UnrecoveredGameFlowCall &error) {
            boundary = error.what();
        }
        const auto after = count();
        MilesProbeResult result;
        result.boundary = boundary;
        result.draws = after.first - before.first;
        result.vertices = after.second - before.second;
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
            const auto assets = native::app::load_miles_actor_assets(directory, pack);
            require(assets.animation_table && assets.animation_table->records.size() == 136,
                    "all 136 table rows");
            require(assets.declarations.size() == 114, "114 action declarations");
            require(assets.declarations[79].status == native::ActorResourceStatus::Loaded &&
                        assets.declarations[79].action.identity == assets.stand.identity &&
                        assets.animation_table->records.at(0).action.identity ==
                            assets.stand.identity,
                    "request zero is the imported Stand identity");
            require(assets.declarations[84].status == native::ActorResourceStatus::KnownNull,
                    "source null declaration");
            require(assets.recipes[89].resource.status ==
                            native::ActorResourceStatus::Unavailable &&
                        !assets.recipes[89].resource.boundary.empty() &&
                        assets.animation_table->records.at(89).action.status ==
                            animation::ResourceStatus::Unavailable,
                    "constructed row 89 stays explicitly unavailable");
            // MilesCheckNextAction sub-mode 49 stores PROP mode and request 0x29
            // (recipe 41). Tails_Jiggle_Main resolves that request's action
            // object against MILES_OBJECTS rows 0/1, so drive the same owner set
            // set_motion uses with the frame-1334 request value and prove it
            // binds the second source row instead of stopping on an unavailable
            // recipe.
            const auto &reached = assets.animation_table->records.at(41);
            require(reached.action.status == animation::ResourceStatus::Loaded &&
                        reached.action.identity != 0,
                    "the reached prop request loads its animation action");
            const native::MilesMotionAssets motion_assets(pack, assets);
            const auto action = motion_assets.resources().actions.find(reached.action.identity);
            require(action != motion_assets.resources().actions.end() &&
                        action->second.object.id &&
                        *action->second.object.id == assets.jiggle_source_objects[1],
                    "request 0x29 resolves to the second jiggle source object");
            require(assets.animation_table->records.at(49).action.status ==
                            animation::ResourceStatus::Unavailable &&
                        assets.animation_table->records.at(49).action.identity == 0,
                    "unreached prop rows stay explicit unavailable boundaries");
            for (unsigned index = 0; index < 136; ++index) {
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
            for (const auto object : assets.tail_objects)
                require(object != 0 &&
                            pack.record(object).kind == character_pack::ResourceKind::Object,
                        "tail object identities bind");
            for (const auto object : assets.sibling_objects)
                require(object != 0 &&
                            pack.record(object).kind == character_pack::ResourceKind::Object,
                        "sibling object identities bind");
            for (const auto model : assets.tail_models)
                require(model != 0 &&
                            pack.record(model).kind == character_pack::ResourceKind::Model,
                        "tail model identities bind");
            require(assets.morph_models.size() == 7, "seven morph models");
            for (const auto model : assets.morph_models)
                require(model != 0 &&
                            pack.record(model).kind == character_pack::ResourceKind::Model,
                        "morph model identities bind");
            for (const auto *objects : {&assets.fade_objects, &assets.fade_branch_objects})
                for (const auto object : *objects)
                    require(object != 0 &&
                                pack.record(object).kind == character_pack::ResourceKind::Object,
                            "fade object identities bind");
            require(assets.fade_objects[0] != assets.fade_branch_objects[0],
                    "the fade tail and fade-driven object rows are distinct");
            for (const auto *objects : {&assets.direct_ahead_objects,
                                        &assets.direct_ahead_objects_b})
                for (const auto object : *objects)
                    require(object != 0 &&
                                pack.record(object).kind ==
                                    character_pack::ResourceKind::Object,
                            "auxiliary sensor object identities bind");
            require(assets.direct_ahead_objects[0] != assets.direct_ahead_objects_b[0],
                    "the two auxiliary sensor trees are distinct");
            for (const auto object : assets.effect_objects)
                require(object != 0 &&
                            pack.record(object).kind == character_pack::ResourceKind::Object,
                        "initialization effect object identities bind");
            require(assets.effect_motion != 0 &&
                        pack.record(assets.effect_motion).kind ==
                            character_pack::ResourceKind::Motion &&
                        pack.motion(assets.effect_motion).channels == 48,
                    "initialization effect shape motion binds");
            for (const auto object : assets.jiggle_objects)
                require(object != 0 &&
                            pack.record(object).kind == character_pack::ResourceKind::Object,
                        "jiggle object identities bind");
            for (const auto model : assets.jiggle_models)
                require(model != 0 &&
                            pack.record(model).kind == character_pack::ResourceKind::Model,
                        "jiggle model identities bind");
            for (const auto object : assets.jiggle_source_objects)
                require(object != 0 &&
                            pack.record(object).kind == character_pack::ResourceKind::Object,
                        "jiggle source object identities bind");
            require(assets.jiggle_models[0] != assets.jiggle_models[2] &&
                        assets.jiggle_models[1] != assets.jiggle_models[2],
                    "the deformed tail model is a separate identity");
            require(assets.collision_info.size() == 5, "five collision records");
            const auto stand = pack.resolve(assets.stand);
            const auto motion = pack.motion(stand.motion);
            require(motion.part_count == assets.recipes[0].object_count &&
                        motion.frame_count == 16 && motion.channels == 3 &&
                        motion.interpolation == 2,
                    "Stand motion identity");
            const auto render_assets = native::app::load_assets(directory);
            auto shared_pack = std::make_shared<const character_pack::CharacterPack>(pack);
            // Each scenario runs on a fresh mutable session so the normal path's
            // tail morph cannot change the fade path's draw counts.
            const auto scenario = [&](bool fade) {
                frame::ModeState mode;
                native::Display display(directory / "system", mode);
                native::Session session(display.output(), shared_pack, display.frame_state(),
                                        display.arithmetic(), mode,
                                        render_assets.character_textures, 1, [](std::uint32_t) {});
                audio::AudioConfiguration configuration{false, false, 0, 0, 0};
                session.attach_cleanup(display, configuration);
                session.load_player_assets(native::app::load_gamma_actor_assets(directory, pack));
                session.attach_lighting(native::app::load_lighting_assets(directory));
                session.attach_regular_textures(
                    native::app::load_regular_texture_assets(directory));
                session.load_miles_assets(native::app::load_miles_actor_assets(directory, pack));
                const native::TitleAssets titles{};
                native::TitleScene scene(session, display, titles);
                return native::MilesCallbackProbe::run(session, scene, fade);
            };
            const auto normal = scenario(false);
            const auto fade = scenario(true);
            require(normal.boundary.empty(),
                    "normal path runs the recovered morph tail to completion");
            require(fade.boundary.empty(),
                    "fade path runs the recovered fade control to completion");
            require(normal.draws == 102 && normal.vertices == 10557,
                    "idle body plus two tail draws");
            require(fade.draws == 102 && fade.vertices == 10557,
                    "fade body plus two fade-driven draws");
            std::cout << "Miles display (normal): " << normal.draws << " draws, "
                      << normal.vertices << " vertices, stop '" << normal.boundary << "'\n";
            std::cout << "Miles display (fade): " << fade.draws << " draws, " << fade.vertices
                      << " vertices, stop '" << fade.boundary << "'\n";
            std::cout << "Miles assets: 114 declarations, 136 recipes, 30 weld rows; "
                         "display submit reached\n";
            return 0;
        } catch (const std::exception &error) {
            std::cerr << "native Miles assets: " << error.what() << '\n';
            return 1;
        }
    }
}
