// player/big_selection_core: BigChildTaskB mode one's rod chain.
// 0x48c798..0x48c9ba clamps the rod's spd.y against the player's spd.y, applies
// a 0.2 dead zone with 0.98 damping, masks the ±0x8000 swing flag to 0x200
// steps for njCos, stores the truncated rod angle to taskwk ang.z, then copies
// BIG_MODELS row 0 into row 1 rotating each vertex around the Y = 4 pivot.
#include "engine/ninja_matrix.hpp"
#include "math/ninja_sine_table.hpp"
#include "player/big_selection_core.hpp"

#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

std::uint32_t bits(float value) {
    std::uint32_t word;
    std::memcpy(&word, &value, sizeof(word));
    return word;
}

bool vertex_equal(const std::vector<std::uint32_t> &first, std::size_t index,
                  const std::vector<std::uint32_t> &second) {
    return first[index * 3] == second[index * 3] &&
           first[index * 3 + 1] == second[index * 3 + 1] &&
           first[index * 3 + 2] == second[index * 3 + 2];
}

// NOTSA: the source njCos callee. The chain only needs the register result;
// these cases force a constant cosine to keep the rod-angle truncation exact.
struct ConstantTrig final : sadx::big_selection::ChildRodTrig {
    sadx::fidelity::Context &fp;
    float value;
    std::int32_t angle = -1;
    ConstantTrig(sadx::fidelity::Context &fp, float value) : fp(fp), value(value) {}
    sadx::X87Value cosine(std::int32_t input) override {
        angle = input;
        return fp.from_float(value);
    }
};

} // namespace

int main() {
    try {
        sadx::X87Context fp(0x27f);

        // Case A: zero rod speed against a positive player speed takes the up
        // clamp (0x8000), masks to 0x9000, then decays 1.0 to 0.98.
        {
            sadx::big_selection::ChildRodMotion motion{};
            ConstantTrig trig(fp, 0.5f);
            const auto result =
                sadx::big_selection::advance_rod_swing(motion, 1.0f, trig, fp);
            require(trig.angle == 0x9000, "up swing angle is 0x9000");
            require(result.swing_angle == 0x9000, "up swing stored");
            require(result.vertical_speed == 0.98f, "damped up speed");
            require(result.rod_angle == 401, "up rod angle truncates to 401");
        }
        // Case B: zero rod speed against a negative player speed takes the down
        // clamp (0), masks to 0x1000, then decays -1.0 to -0.98.
        {
            sadx::big_selection::ChildRodMotion motion{};
            ConstantTrig trig(fp, 0.5f);
            const auto result =
                sadx::big_selection::advance_rod_swing(motion, -1.0f, trig, fp);
            require(trig.angle == 0x1000, "down swing angle is 0x1000");
            require(result.swing_angle == 0x1000, "down swing stored");
            require(result.vertical_speed == -0.98f, "damped down speed");
            require(result.rod_angle == -401, "down rod angle truncates to -401");
        }
        // Case C: a speed inside the dead zone snaps to zero and the angle
        // still advances its flag to 0x1000.
        {
            sadx::big_selection::ChildRodMotion motion{};
            motion.vertical_speed = 0.1f;
            ConstantTrig trig(fp, 0.5f);
            const auto result =
                sadx::big_selection::advance_rod_swing(motion, 0.1f, trig, fp);
            require(trig.angle == 0x1000, "dead-zone angle is 0x1000");
            require(result.vertical_speed == 0.0f, "dead-zone speed is zero");
            require(result.rod_angle == 0, "dead-zone rod angle is zero");
        }
        // Case D: the 0.2 boundary lies outside the dead zone, so it decays.
        {
            sadx::big_selection::ChildRodMotion motion{};
            motion.vertical_speed = 0.2f;
            ConstantTrig trig(fp, 0.5f);
            const auto result =
                sadx::big_selection::advance_rod_swing(motion, 0.2f, trig, fp);
            require(result.vertical_speed == 0.2f * 0.98f, "0.2 boundary decays");
        }

        // The inline deformation. Vertices select a matrix by their Z region:
        // below -8 the full rotation, above 8 its negation, below -4 (and not
        // below -8) the half rotation, above 4 (and not above 8) its negation,
        // and the closed [-4, 4] interval is skipped.
        sadx::NinjaMatrix unit{};
        unit[0] = unit[5] = unit[10] = unit[15] = 1.0f;
        sadx::NinjaMatrixStack stack({unit, unit, unit, unit}, 1, 0);
        sadx::NinjaMatrixPrimitives matrices(sadx::ninja_sine_table(), unit, stack);

        std::vector<std::uint32_t> source{
            bits(0.0f), bits(1.0f), bits(-10.0f), // full
            bits(0.0f), bits(1.0f), bits(10.0f),  // negative full
            bits(0.0f), bits(1.0f), bits(-8.0f),  // half boundary
            bits(0.0f), bits(1.0f), bits(8.0f),   // negative half boundary
            bits(0.0f), bits(1.0f), bits(-4.0f),  // skipped boundary
            bits(0.0f), bits(1.0f), bits(0.0f)};  // skipped
        const auto original = source;
        auto destination = source;
        const sadx::big_selection::ChildRodGeometry geometry{
            source.data(), 6, destination.data(), 6};
        const auto failure = sadx::big_selection::deform_rod_vertices(
            geometry, 0x4000, matrices, fp);
        require(failure == sadx::big_selection::ChildRodFailure::none,
                "rod deformation ran");
        require(source == original, "source points unchanged");
        require(stack.depth() == 1, "matrix stack untouched");
        require(!vertex_equal(destination, 0, source), "full region deformed");
        require(!vertex_equal(destination, 1, source), "negative full deformed");
        require(!vertex_equal(destination, 2, source), "half boundary deformed");
        require(!vertex_equal(destination, 3, source), "negative half boundary deformed");
        require(vertex_equal(destination, 4, source), "lower skip boundary untouched");
        require(vertex_equal(destination, 5, source), "interior point untouched");
        destination = source;
        require(destination == original, "restore exact");

        const sadx::big_selection::ChildRodGeometry short_destination{
            source.data(), 6, destination.data(), 5};
        const auto refused = sadx::big_selection::deform_rod_vertices(
            short_destination, 0x4000, matrices, fp);
        require(refused == sadx::big_selection::ChildRodFailure::geometry,
                "short destination refused");

        std::cout << "Big child B rod chain: clamp flags, dead zone, angle mask, "
                     "four Z regions, restore and geometry refusal\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
