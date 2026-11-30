#include "player/gamma_ground_tail.hpp"

namespace sadx {
namespace {
// Source njCos thresholds, the stand request set, the idle clamp and the floor
// attribute. Named so the tail reads as intent, not packed source words.
constexpr std::int32_t kFirstGate = 0x11c7;
constexpr std::int32_t kSecondGate = 0x2000;
constexpr std::uint16_t kStandAnimation = 0x49;
constexpr std::uint16_t kIdleClamp = 0x708;
constexpr std::uint32_t kFloorAttribute = 0x4000;
constexpr std::array<std::uint16_t, 6> kStandRequests{0, 0x2a, 0x2b, 0x49, 0x4a, 0x4b};
bool is_stand_request(std::uint16_t request) {
    for (const auto value : kStandRequests)
        if (value == request)
            return true;
    return false;
}
} // namespace

// FUNCTION: SONIC 0x47f760 FUN_0047f760
GammaGroundTailResult run_gamma_ground_tail(const NinjaVector &gravity, PlayerPhysicsState &player,
                                            const GammaGroundTailCallees &callees,
                                            fidelity::Context &fp) {
    if (!player.floor_normal || !player.requested_animation_at_124 || !player.idle_timer_at_e)
        return GammaGroundTailResult::advanced;
    const auto dot = fidelity::ExactFloat::retained(
        fp, inner_product_extended(gravity, *player.floor_normal, fp));
    const float stored = (-dot).rounded();
    if (fidelity::ExactFloat::retained(fp, callees.cosine(kFirstGate)).compare(stored) ==
        X87Comparison::less) {
        if (!is_stand_request(*player.requested_animation_at_124)) {
            ++*player.idle_timer_at_e;
            *player.requested_animation_at_124 = 0;
            return GammaGroundTailResult::advanced;
        }
        if (*player.idle_timer_at_e <= kIdleClamp) {
            ++*player.idle_timer_at_e;
            return GammaGroundTailResult::advanced;
        }
        *player.idle_timer_at_e = 0;
        *player.requested_animation_at_124 = kStandAnimation;
        return GammaGroundTailResult::stand_action;
    }
    if (player.attributes & kFloorAttribute) {
        ++*player.idle_timer_at_e;
        return GammaGroundTailResult::advanced;
    }
    if (fidelity::ExactFloat::retained(fp, callees.cosine(kSecondGate)).compare(stored) !=
        X87Comparison::less) {
        ++*player.idle_timer_at_e;
        return GammaGroundTailResult::advanced;
    }
    return GammaGroundTailResult::slope_aim;
}
} // namespace sadx
