#include "player/gamma_selection_core.hpp"
#include "player/gamma_selection_modes.hpp"

namespace sadx::gamma_selection {
namespace {
// GammaProcessAction's entry/damage prefix and stand-chain masks.
constexpr std::uint16_t kHurtReactionStatus = 0x800; // Status_HoldObject hurt reaction
constexpr std::uint16_t kHeldObjectStatus = 0x800;   // Status_HoldObject selection bit
constexpr std::uint16_t kStatusHighBit = 0x8000;
constexpr std::uint16_t kStatusHighClear = 0x7fff;
constexpr std::uint16_t kHurtClear = 0xfffb;
constexpr std::uint16_t kDamageHighByteKeep = 0xc6ff;
constexpr std::uint16_t kItemHighBit = 0x8000; // Powerups_Invincibility
constexpr std::uint16_t kItemLowBitsClear = 0xfffc;
constexpr std::uint16_t kCandyStartAnimation = 0x57;
constexpr std::uint16_t kWalkAnimation = 1;
constexpr std::uint16_t kSlideAnimation = 0x14;
constexpr std::uint16_t kWaterRunAnimation = 0x2c;
// The packed mode/argument word passed to the Chao stage action owner.
constexpr std::uint32_t kStageActionArgument = 0x005a3a01;
constexpr std::int16_t kChaoGardenFirstStage = 39, kChaoGardenLastStage = 42;
} // namespace

bool is_level_chao_garden(Context &context) {
    // The actual byte body returns one for stage 0x27, 0x28, 0x29 or 0x2a.
    const auto current = stage(context);
    return current >= kChaoGardenFirstStage && current <= kChaoGardenLastStage;
}

// The recovered prefix and mode-one chain. The Chao branch, the checker transition
// bodies and the other mode handlers stay named seams; the first one reached stops.
void process_action(Context &context, Primary task, const TaskWorkHandle &motion,
                    const Player &player) {
    if (is_level_chao_garden(context))
        chao_setup(context, motion, player, task.player_index);
    if (player && (player_flags(context, player) & kItemHighBit) != 0) {
        task.status = static_cast<std::uint16_t>(task.status | kStatusHighBit);
        wait_timer(context) = 0;
    } else if (auto &wait = wait_timer(context); wait != 0) {
        task.status = static_cast<std::uint16_t>(task.status & kHurtClear);
        wait = static_cast<std::uint16_t>(wait - 1);
    } else if (static_cast<Mode>(task.mode) != Mode::Edit) {
        if (!check_damage(context, task, motion, player)) {
            task.status = static_cast<std::uint16_t>(task.status & kStatusHighClear);
        } else {
            task.status = static_cast<std::uint16_t>(task.status | kStatusHighBit);
            if ((task.status & kHurtReactionStatus) != 0)
                hurt_reaction(context, task, motion, player);
            task.status = static_cast<std::uint16_t>(task.status & kDamageHighByteKeep);
            auto &item = player_flags(context, player);
            if ((item & 3) == 0)
                scatter_rings(context, task.player_index);
            else
                item = static_cast<std::uint16_t>(item & kItemLowBitsClear);
        }
    }
    switch (static_cast<Mode>(task.mode)) {
    case Mode::Stand:
        // Source order: the four transition checkers, then the Chao-stage
        // pickup/action pair, then GetAnalog and the analog/speed walk gate.
        if (check_next_action(context, task, motion, player) ||
            check_fall(context, task, motion, player) ||
            check_jump(context, task, player) || check_grab(context, task, player))
            return;
        if (stage_pickup(context, task, motion, player)) {
            task.mode = static_cast<std::uint8_t>(Mode::CandyStart);
            requested_animation(context, player) = kCandyStartAnimation;
        } else if (stage_action(context, task, motion, player, kStageActionArgument)) {
            return;
        }
        // GetAnalog first: an active stick selects walk. Otherwise the shared
        // contact/speed slide gate runs, then the water-run attribute store.
        if (analog_input(context, task)) {
            task.mode = static_cast<std::uint8_t>(Mode::Walk);
            requested_animation(context, player) = kWalkAnimation;
            return;
        }
        if (slide_gate(context, player)) {
            task.mode = static_cast<std::uint8_t>(Mode::Slide);
            requested_animation(context, player) = kSlideAnimation;
            return;
        }
        if (!has_water_run_attribute(context, player))
            return;
        if (requested_animation(context, player) == kWaterRunAnimation)
            return;
        task.mode = static_cast<std::uint8_t>(Mode::WaterRun);
        requested_animation(context, player) = kWaterRunAnimation;
        cancel_water_run_effect(context, player);
        return;
    case Mode::Initialize:
    case Mode::Edit:
        // Mode zero decodes as index -1 and mode 0x3c as 59, both out of the
        // source jump table, so the dispatch returns without a store.
        break;
    case Mode::Plon:
        // Source case 14 tests the held-object bit before the next-action gate.
        // The preview's status is clear, so only the shared next-action check
        // runs; the case discards its result and returns.
        if ((task.status & kHeldObjectStatus) != 0)
            unrecovered_mode(context, task.mode);
        (void)check_next_action(context, task, motion, player);
        break;
    default:
        unrecovered_mode(context, task.mode);
    }
}
} // namespace sadx::gamma_selection
