#include "math/ninja_sine_table.hpp"
#include "player/gamma_ground_tail.hpp"
#include <iostream>
#include <stdexcept>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Fixture {
    X87Context fp{0x7f};
    NinjaMath math{ninja_sine_table(), fp};
    GammaGroundTailCallees callees{[this](std::int32_t angle) { return math.cos_extended(angle); }};
    PlayerPhysicsState player;
    Fixture() {
        player.floor_normal = NinjaVector{0, 0, 0};
        player.requested_animation_at_124 = 0;
        player.idle_timer_at_e = 0;
    }
    GammaGroundTailResult run(NinjaVector gravity, NinjaVector floor, std::uint32_t attributes,
                              std::uint16_t request, std::uint16_t idle) {
        player.floor_normal = floor;
        player.attributes = attributes;
        player.requested_animation_at_124 = request;
        player.idle_timer_at_e = idle;
        return run_gamma_ground_tail(gravity, player, callees, fp);
    }
};
} // namespace

int main() {
    const NinjaVector gravity{0, -1, 0};
    // Reached preview: zero floor normal, no attributes, idle zero -> second
    // cosine gate passes and only the idle timer advances.
    {
        Fixture f;
        require(f.run(gravity, {0, 0, 0}, 0, 0, 0) == GammaGroundTailResult::advanced,
                "empty floor normal advances the idle timer");
        require(*f.player.idle_timer_at_e == 1 && *f.player.requested_animation_at_124 == 0,
                "reached idle store");
    }
    // Aligned floor reaches the first branch and advances below the clamp.
    {
        Fixture f;
        require(f.run(gravity, {0, 1, 0}, 0, 0, 0x708) == GammaGroundTailResult::advanced,
                "stand request below the clamp advances");
        require(*f.player.idle_timer_at_e == 0x709, "idle increments at the clamp boundary");
    }
    // A non-stand request clears the request and advances.
    {
        Fixture f;
        require(f.run(gravity, {0, 1, 0}, 0, 5, 0) == GammaGroundTailResult::advanced,
                "non-stand request advances");
        require(*f.player.requested_animation_at_124 == 0 && *f.player.idle_timer_at_e == 1,
                "request cleared, idle advanced");
    }
    // Above the clamp the stand action is requested and the seam is reported.
    {
        Fixture f;
        require(f.run(gravity, {0, 1, 0}, 0, 0, 0x709) == GammaGroundTailResult::stand_action,
                "stand action after the clamp");
        require(*f.player.idle_timer_at_e == 0 && *f.player.requested_animation_at_124 == 0x49,
                "stand animation request stores");
    }
    // Floor attribute short-circuits the second branch to the idle timer.
    {
        Fixture f;
        require(f.run(gravity, {0, 0, 0}, 0x4000, 0, 3) == GammaGroundTailResult::advanced,
                "floor attribute advances");
        require(*f.player.idle_timer_at_e == 4, "floor attribute idle store");
    }
    // A slope between the two cosine gates reaches the aim-vector seam.
    {
        Fixture f;
        require(f.run(gravity, {0, 0.8F, 0}, 0, 0, 0) == GammaGroundTailResult::slope_aim,
                "slope aim seam is reported");
        require(*f.player.idle_timer_at_e == 0, "aim seam leaves the idle timer untouched");
    }
    std::cout << "Gamma ground tail: six reached branches match the source order.\n";
}
