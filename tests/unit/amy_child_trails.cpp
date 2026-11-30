// Amy child trail cores: ChildTaskB spring/angle and ChildTaskC point steering.
#include "player/amy_child_trails.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
std::uint32_t bits(float value) {
    std::uint32_t result;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}
struct FixedTrig final : amy_trails::ChildBTrig {
    float value = 1.0f;
    std::int32_t last = 0;
    float cosine(std::int32_t angle) override {
        last = angle;
        return value;
    }
};

void child_b_clamps_decays_and_advances_the_phase() {
    amy_trails::ChildBState state;
    FixedTrig trig;
    X87Context fp{0x37f};
    const auto result = amy_trails::advance_child_b(state, {3.0f, 4.0f, 0.0f}, trig, fp);
    // |spd| is 5, so the spring follows 2*5 = 10, capped at 6, then decays by 0.99.
    const float expected_strength = 6.0f * 0.99f;
    require(bits(result.strength) == bits(expected_strength), "clamped and damped spring");
    // trunc(5.94 * 512) + 0x800 overflows the 0x800 clamp, so the phase advances by the bias.
    require(result.phase == 0x800, "phase advances by the bias only");
    require(trig.last == 0x800, "cosine consumes the new phase");
    const auto expected_angle =
        static_cast<std::int32_t>((static_cast<double>(expected_strength) * 0.2f) * 4096.0);
    require(result.angle == expected_angle, "angle uses strength times 0.2 and 4096");
    require(result.angle != 0, "nonzero angle");
}

void child_b_zero_speed_keeps_the_bias() {
    amy_trails::ChildBState state;
    FixedTrig trig;
    X87Context fp{0x37f};
    const auto result = amy_trails::advance_child_b(state, {0.0f, 0.0f, 0.0f}, trig, fp);
    require(bits(result.strength) == bits(0.0f), "zero spring");
    require(result.phase == 0x800, "bias only");
    require(result.angle == 0, "zero angle");
}

void child_b_dead_zone_snaps_small_strength_to_zero() {
    amy_trails::ChildBState state;
    state.strength = 0.1f;
    FixedTrig trig;
    X87Context fp{0x37f};
    const auto result = amy_trails::advance_child_b(state, {0.0f, 0.0f, 0.0f}, trig, fp);
    require(bits(result.strength) == bits(0.0f), "dead-zone snap");
    require(result.angle == 0, "dead-zone angle");
}

void child_b_regions_match_the_source_cutoffs() {
    X87Context fp{0x37f};
    require(amy_trails::child_b_region(0.0f, 0.2f, 0.0f, fp) ==
                amy_trails::ChildBRegion::full_angle,
            "y at the cutoff takes the full angle");
    require(amy_trails::child_b_region(0.0f, 1.0f, 0.0f, fp) ==
                amy_trails::ChildBRegion::full_angle,
            "high points take the full angle");
    require(amy_trails::child_b_region(0.0f, 0.19f, 0.0f, fp) ==
                amy_trails::ChildBRegion::none,
            "points above the lower cutoff and below the upper cutoff stay");
    require(amy_trails::child_b_region(0.0f, -3.3f, 0.0f, fp) ==
                amy_trails::ChildBRegion::none,
            "shallow low points stay");
    require(amy_trails::child_b_region(0.0f, -3.3f, 2.0f, fp) ==
                amy_trails::ChildBRegion::half_angle,
            "deep low points take the half angle");
    require(amy_trails::child_b_region(0.0f, -3.3f, -2.0f, fp) ==
                amy_trails::ChildBRegion::half_angle,
            "the depth test uses the absolute z");
    require(amy_trails::child_b_region(0.0f, -3.2f, 2.0f, fp) ==
                amy_trails::ChildBRegion::none,
            "the lower cutoff is strict");
    require(amy_trails::child_b_region(0.0f, -4.0f, 1.7f, fp) ==
                amy_trails::ChildBRegion::none,
            "the depth cutoff is strict");
    const auto full = amy_trails::child_b_pivot(amy_trails::ChildBRegion::full_angle);
    require(full.x == 1.0f && full.y == 3.0f, "full-angle pivot");
    const auto half = amy_trails::child_b_pivot(amy_trails::ChildBRegion::half_angle);
    require(half.x == 0.3f && half.y == 1.2f, "half-angle pivot");
}

amy_trails::ChildCPointInputs far_reference_inputs() {
    amy_trails::ChildCPointInputs inputs;
    inputs.source = {0.0f, 0.0f, 0.0f};
    inputs.speed = {0.0f, 0.0f, 0.0f};
    for (auto &reference : inputs.references)
        reference = {1000.0f, 1000.0f, 1000.0f};
    return inputs;
}

void child_c_far_references_steer_the_height_only() {
    X87Context fp{0x37f};
    const auto result =
        amy_trails::advance_child_c_point({0.0f, 0.0f, 0.0f}, far_reference_inputs(), fp);
    // The height is clamped to 0.376, normalised to +Y and scaled by 1.31, so the
    // destination is 0.2 * (1.31 - 0.47).
    require(std::fabs(result.x) < 1.0e-6f, "x stays at the origin");
    require(std::fabs(result.z) < 1.0e-6f, "z stays at the origin");
    require(std::fabs(result.y - 0.168f) < 1.0e-5f, "y moves a fifth toward 0.84");
}

void child_c_a_near_reference_bends_the_direction() {
    X87Context fp{0x37f};
    auto inputs = far_reference_inputs();
    inputs.references[0] = {0.5f, -0.094f, 0.0f};
    const auto result =
        amy_trails::advance_child_c_point({0.0f, 0.0f, 0.0f}, inputs, fp);
    require(result.x < -0.05f, "the match pulls x negative");
    require(result.y > 0.05f && result.y < 0.168f, "the match lowers the height step");
}

void child_c_a_reference_outside_the_radius_is_ignored() {
    X87Context fp{0x37f};
    auto inputs = far_reference_inputs();
    inputs.references[0] = {2.0f, 0.0f, 0.0f};
    const auto result =
        amy_trails::advance_child_c_point({0.0f, 0.0f, 0.0f}, inputs, fp);
    const auto expected =
        amy_trails::advance_child_c_point({0.0f, 0.0f, 0.0f}, far_reference_inputs(), fp);
    require(bits(result.x) == bits(expected.x) && bits(result.y) == bits(expected.y) &&
                bits(result.z) == bits(expected.z),
            "a reference at distance squared four is outside the 1.75 radius");
}

void child_c_the_dead_zone_keeps_the_destination() {
    X87Context fp{0x37f};
    const NinjaVector destination{0.0f, 0.839f, 0.0f};
    const auto result =
        amy_trails::advance_child_c_point(destination, far_reference_inputs(), fp);
    require(bits(result.x) == bits(destination.x) && bits(result.y) == bits(destination.y) &&
                bits(result.z) == bits(destination.z),
            "a delta below 0.001 leaves the destination unchanged");
}
} // namespace

int main() {
    try {
        child_b_clamps_decays_and_advances_the_phase();
        child_b_zero_speed_keeps_the_bias();
        child_b_dead_zone_snaps_small_strength_to_zero();
        child_b_regions_match_the_source_cutoffs();
        child_c_far_references_steer_the_height_only();
        child_c_a_near_reference_bends_the_direction();
        child_c_a_reference_outside_the_radius_is_ignored();
        child_c_the_dead_zone_keeps_the_destination();
        std::cout << "Amy child trail cores passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Amy child trail cores failed: " << error.what() << '\n';
        return 1;
    }
}
