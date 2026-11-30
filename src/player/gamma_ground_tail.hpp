#pragma once
#include "cpu/fidelity_float.hpp"
#include "math/ninja_math.hpp"
#include "player/player_physics.hpp"
#include <cstdint>
#include <functional>

namespace sadx {
// NOTSA: GammaMain mode-one tail over the shared player physics owner. The
// reached preview path compares the gravity/floor-normal inner product against
// two cosine thresholds and advances the idle timer and stand animation.
struct GammaGroundTailCallees {
    // Source njCos over the shared sine owner.
    std::function<X87Value(std::int32_t)> cosine;
};
enum class GammaGroundTailResult {
    advanced,     // idle timer advanced or cleared, no further callee
    stand_action, // the source stand action must run
    slope_aim,    // the source slope-alignment aim vector must run
};
GammaGroundTailResult run_gamma_ground_tail(const NinjaVector &gravity, PlayerPhysicsState &,
                                            const GammaGroundTailCallees &, fidelity::Context &);
} // namespace sadx
