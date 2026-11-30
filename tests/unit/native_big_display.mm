// BigDisplay's recovered body through the real imported Stand action and the
// canonical display pipeline. The CharacterSelect frontier does not reach this
// callback until Sonic passes, so this unit drives the actual exec path.
#include "apps/native_big_actor_assets.hpp"
#include "apps/native_gamma_actor_assets.hpp"
#include "apps/native_lighting_assets.hpp"
#include "apps/native_regular_texture_assets.hpp"
#include "engine/collision_component.hpp"
#include "player/event_actions.hpp"
#include "player/player_initialization.hpp"
#include "runtime/model_draw_environment.hpp"
#include "runtime/native_event_actions_context.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_player_system.hpp"
#include "runtime/native_regular_resources.hpp"
#include <cassert>
#include <iostream>

namespace {
void unrecovered(sadx::TaskScheduler &, const sadx::TaskHandle &) {
    throw std::runtime_error("unexpected actor callback");
}
} // namespace

int main(int argc, char **argv) {
    using namespace sadx;
    assert(argc == 2);
    const std::filesystem::path directory(argv[1]);
    const auto pack =
        character_pack::CharacterPack::load(directory / "characters/sonic-selection.actions");
    native::PlayerSystem players;
    players.gamma_assets = std::make_unique<native::GammaActorAssets>(
        native::app::load_gamma_actor_assets(directory, pack));
    auto big_assets = native::app::load_big_actor_assets(directory, pack);
    players.big_motion_assets = std::make_unique<native::BigMotionAssets>(pack, big_assets);
    players.big_assets = std::make_unique<native::BigActorAssets>(std::move(big_assets));
    character_pack::SceneState scene(pack);
    native::bind_big_resources(players, scene, *players.big_assets);
    TaskScheduler scheduler;
    auto arena = std::make_shared<TaskWorkArena>();
    assert(scheduler.initialize_source_pool(arena, {}));
    const auto task = scheduler.create_element(7, 3, nullptr).task;
    assert(task);
    player_initialization::establish_zeroed_primary(scheduler, task);
    player_initialization::establish_zeroed_motion(scheduler, task);
    auto pose = player_initialization::bind_primary_view(task);
    pose.id = 2;
    pose.player_index = 5;
    pose.status = 0;
    pose.position = {13, 27, -9};
    pose.rotation = {0, 0, 0};
    std::int32_t card = 0;
    std::uint32_t timer = 0, movie = 0;
    std::int16_t rings = 0;
    std::uint16_t game_mode = 0;
    bootstrap::State bootstrap({card, timer, rings, movie, game_mode});
    bootstrap.frames = 17;
    frame::ModeState timing;
    native::Display display(directory / "system", timing);
    auto texture_assets = native::app::load_assets(directory).character_textures;
    std::array<std::vector<regular_textures::List>, 9> lists;
    for (unsigned character = 0; character < lists.size(); ++character) {
        lists[character].resize(texture_assets[character].size());
        for (unsigned i = 0; i < lists[character].size(); ++i)
            lists[character][i].entries.resize(texture_assets[character][i].texture_count);
    }
    std::array<std::int8_t, 9> loaded{};
    native::CharacterTextureViews views(texture_assets, lists);
    std::uint8_t resync = 0;
    const std::int32_t language = 1;
    regular_textures::List *common = nullptr;
    std::array<regular_textures::List *, 32> regular{};
    const regular_textures::Localizations localizations{};
    regular_textures::State texture_state{resync, language, common, regular, localizations, {}, {}};
    regular_textures::Services services{
        [&](std::string_view name) {
            return regular_textures::ArchiveResult{1, display.output().load_pvm_archive(name)};
        },
        [&](regular_textures::List &list) {
            return display.output().load_individual_textures(list);
        },
        [](std::string_view message) { throw std::runtime_error(std::string(message)); }};
    native::RegularResources regular_resources;
    std::uint8_t regular_resync = 0;
    regular_resources.attach(native::app::load_regular_texture_assets(directory), regular_resync,
                             language);
    regular_textures::load_regular(0, regular_resources.catalog(), *regular_resources.state(),
                                   services);
    common = regular_resources.state()->common;
    assert(common);
    lighting::State lighting(native::app::load_lighting_assets(directory));
    native::ModelDrawEnvironment environment{pack, scene, bootstrap.material_callback, lighting};
    collision_component::EntryState collision_entries;
    const std::int16_t stage = 0, act = 0;
    big_selection::Context context{players,
                                   scheduler,
                                   bootstrap,
                                   display,
                                   task,
                                   stage,
                                   act,
                                   unrecovered,
                                   unrecovered,
                                   unrecovered,
                                   views.catalog(loaded),
                                   &texture_state,
                                   &services,
                                   scene};
    model_matrices::State matrices;
    context.model_matrices = &matrices;
    context.collision_entries = &collision_entries;
    context.model_environment = &environment;
    std::vector<std::int32_t> palettes;
    context.display_palette = [&](std::int32_t value) { palettes.push_back(value); };
    big_selection::run(context, task);
    assert(palettes.size() == 2 && palettes[0] == 2 && palettes[1] == 0);
    const auto &commands = display.output().frame().commands;
    std::size_t draws = 0, vertices = 0;
    for (const auto &command : commands) {
        if (const auto *draw = std::get_if<graphics::Draw>(&command)) {
            ++draws;
            vertices += draw->vertices.size();
        }
    }
    std::cout << "Big display draws: " << draws << ", vertices: " << vertices << std::endl;
    assert(draws > 0 && vertices > 0);
    const auto player = players.registry.players[5];
    assert(player && player->stage == player_initialization::Stage::Complete);

    // The frame-1334 preview enters MD_BIG_PLON from the fall update. The source
    // BigTheCat jump table entry 0x49143c[14] is the shared common tail at
    // 0x491256, so mode 14 must run the common tail with no ground-sequence
    // body of its own. Initialise a real event allocation so the mode-14
    // action update's next-action check can run.
    event_actions::State event_state;
    const auto event_fields = native::event_primary_fields();
    native::EventActionsContext events(*arena, event_state, players.registry, pack, event_fields);
    event_actions::initialize(events.core, task->primary_work);
    pose.mode = 14;
    big_selection::run(context, task);
    assert(palettes.size() == 4 && palettes[2] == 2 && palettes[3] == 0);
    std::size_t plon_draws = 0, plon_vertices = 0;
    for (const auto &command : display.output().frame().commands) {
        if (const auto *draw = std::get_if<graphics::Draw>(&command)) {
            ++plon_draws;
            plon_vertices += draw->vertices.size();
        }
    }
    assert(plon_draws > draws && plon_vertices > vertices);
    std::cout << "Big PLON dispatch ran the shared common tail\n";
    return 0;
}
