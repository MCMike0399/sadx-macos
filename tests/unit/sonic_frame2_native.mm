// Two-tick Sonic exec witness: mode-zero initialization followed by the
// mode-one repeated update. The second tick runs the stand action chain, the
// reached ground or fall body over the shared physics owners, then the shared
// common tail in source order. The airborne scenario adds a third tick with the
// preview's next-action sub-mode 12, reaching the fall action case and the
// MD_SONIC_PLON transition, and a fourth tick that runs the mode-20
// action-update case itself. It is a native callback witness, not a presented
// CharacterSelect frame or a full gameplay claim.
#include "apps/native_gamma_actor_assets.hpp"
#include "apps/native_regular_texture_assets.hpp"
#include "apps/native_sonic_animation_assets.hpp"
#include "runtime/native_display.hpp"
#include "runtime/native_session.hpp"
#include "runtime/native_title_scene.hpp"
#include "runtime/native_sonic_context.hpp"
#include "runtime/native_sonic_fields.hpp"
#include <cassert>
#include <iostream>
#include <string>

namespace sadx::native {
struct SonicCallbackProbe {
    // NOTSA: one fresh session per scenario. The first tick runs mode-zero
    // initialization (which stores MD_SONIC_STND before display); the second
    // tick is the mode-one repeated update.
    static void run(const std::filesystem::path &directory, bool grounded) {
        auto assets = app::load_assets(directory);
        auto pack = std::make_shared<const character_pack::CharacterPack>(
            character_pack::CharacterPack::load(directory / "characters/sonic-selection.actions"));
        frame::ModeState mode;
        Display display(directory / "system", mode);
        Session session(display.output(), pack, display.frame_state(), display.arithmetic(), mode,
                        assets.character_textures, 1, [](std::uint32_t) {});
        session.attach_cleanup(display, assets.audio);
        session.attach_regular_textures(app::load_regular_texture_assets(directory));
        session.load_player_assets(app::load_gamma_actor_assets(directory, *pack));
        session.load_sonic_animation_assets(app::load_sonic_animation_assets(directory, *pack));
        const TitleAssets titles{};
        TitleScene scene(session, display, titles);

        // Neutral input: every pad word and button mask is present but clear.
        static std::array<NativeAnalogInput, 8> normalized{};
        const auto zero = [] { return std::uint32_t{0}; };
        const auto held = [](std::uint8_t) { return std::uint32_t{0}; };
        scene.attach_input({[] {}, [] {}, [](std::int32_t value) { return value; },
                            [](std::int32_t) { return std::int32_t{0}; }, zero, &normalized, zero,
                            zero, zero,
                            [] {
                                return std::array<std::uint32_t, 5>{0x402, 4, 0x402, 0x200, 0x200};
                            },
                            held, held});

        session.logo_.initialize_heap();
        session.logo_.initialize_tasks();
        auto &scheduler = session.logo_.task_scheduler();
        const auto task = scene.create_task(7, 1, TitleScene::exec_selection_sonic);
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::establish_zeroed_motion(scheduler, task);

        auto tick = [&](const char *label) {
            std::string boundary;
            try {
                task->exec(scheduler, task);
            } catch (const sonic::Unavailable &error) {
                boundary = error.what();
            }
            std::cerr << "scenario " << grounded << ' ' << label << " boundary " << boundary
                      << " mode " << static_cast<unsigned>(*task->primary_state->action_at_0) << '\n';
            return boundary;
        };
        const auto first = tick("init");
        const auto player = session.players_.registry.players[0];
        assert(player && player->stage == player_initialization::Stage::Complete);
        assert(task->primary_state->action_at_0 == 1); // MD_SONIC_STND stored by init
        if (grounded)
            task->primary_state->orientation.flags |= 3; // Status_Ground | Status_OnColli
        const auto second = tick("update");
        const auto reached = static_cast<unsigned>(*task->primary_state->action_at_0);
        // The natural frame-two state is airborne, so the stand chain stores
        // MD_SONIC_FALL 12; the fall body runs PResetAngle, the conditional air
        // reset, PGetAccelerationAir, PGetSpeed, PSetPosition and PResetPosition,
        // then the shared common tail reaches the display palette seam.
        // A grounded player keeps MD_SONIC_STND 1; the ground body runs
        // PGetRotation, PGetAcceleration, PGetSpeed, PSetPosition and
        // PResetPosition, then stops at Sonic's idle-animation store.
        if (grounded) {
            assert(second == "sonic_idle_animation");
            assert(reached == 1U);
        } else {
            assert(second == "sonic_display_palette");
            assert(reached == 12U);
            // The fall transition stores request 18. The canonical pack keeps
            // current_animation at zero for it, so the appended fall recipe
            // payload stays a separate asset-import step (reported as a limit).
            const auto fields = sonic::native_fields::player(*player->physics);
            assert(fields.requested_animation == 18);
            // Third tick: the preview's SetInputP next-action bit plus sub-mode
            // 12. Sonic_Act1 case 12 reaches SonicCheckNextAction, whose table
            // entry stores MD_SONIC_PLON 20 and then runs the shared tail.
            task->primary_state->orientation.flags |= 0x1000;
            task->primary_state->secondary_mode_at_1 = 12;
            const auto third = tick("next-action");
            assert(third == "sonic_display_palette");
            assert(*task->primary_state->action_at_0 == 20U); // MD_SONIC_PLON
            assert(fields.requested_animation == 0);
            // Fourth tick: the mode-20 action-update case tests the SuperSonic
            // upgrade, then the held-object status, then re-runs the shared
            // next-action check. The preview has no upgrade and no held status,
            // so the sub-mode 12 store fires again and the mode stays PLON.
            const auto fourth = tick("plon-update");
            assert(fourth == "sonic_display_palette");
            assert(*task->primary_state->action_at_0 == 20U); // MD_SONIC_PLON
            assert(fields.requested_animation == 0);
        }
        assert(first == "sonic_display_palette");
        std::cout << "scenario " << grounded << ": init " << first << " -> update " << second
                  << " mode " << reached << '\n';
    }
};
} // namespace sadx::native

int main(int argc, char **argv) {
    @autoreleasepool {
        assert(argc == 2);
        const std::filesystem::path directory(argv[1]);
        sadx::native::SonicCallbackProbe::run(directory, false);
        sadx::native::SonicCallbackProbe::run(directory, true);
        std::cout << "Two-tick Sonic exec: mode-one stand chain selects fall or ground, the "
                     "reached body and the shared common tail run to the display palette seam\n";
    }
}
