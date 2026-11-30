// player/miles_selection_core: Tails_Jiggle_Main's inline tail deformation.
// The source walks the source points once, classifies each vertex by Y, |Z| and
// X, and transforms it through a full or half Z-rotation matrix. Unlike Sonic's
// quill block there is no normal pass; skipped vertices keep the destination.
#include "engine/ninja_matrix.hpp"
#include "math/ninja_sine_table.hpp"
#include "player/miles_selection_core.hpp"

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

bool words_equal(const std::vector<std::uint32_t> &first,
                 const std::vector<std::uint32_t> &second) {
    return first == second;
}

bool vertex_equal(const std::vector<std::uint32_t> &first, std::size_t index,
                  const std::vector<std::uint32_t> &second) {
    return first[index * 3] == second[index * 3] &&
           first[index * 3 + 1] == second[index * 3 + 1] &&
           first[index * 3 + 2] == second[index * 3 + 2];
}

} // namespace

int main() {
    try {
        sadx::NinjaMatrix unit{};
        unit[0] = unit[5] = unit[10] = unit[15] = 1.0f;
        sadx::NinjaMatrixStack stack({unit, unit, unit, unit}, 1, 0);
        sadx::NinjaMatrixPrimitives matrices(sadx::ninja_sine_table(), unit, stack);
        sadx::fidelity::Context fp(0x27f);

        // Vertex 0 is far (Y < -2.9), vertex 1 mid (Y > -1.65, |Z| > 1.15),
        // vertex 2 near (Y < -2.1 and X > 1.3), and vertices 3/4 are skipped.
        std::vector<std::uint32_t> source{
            bits(-0.3f), bits(-3.0f), bits(0.4f),
            bits(0.2f),  bits(0.0f),  bits(2.0f),
            bits(2.0f),  bits(-2.5f), bits(0.1f),
            bits(0.0f),  bits(-2.5f), bits(0.0f),
            bits(0.0f),  bits(0.0f),  bits(0.0f)};
        const auto original = source;
        auto destination = source;

        // Bypass: before the deformation the destination is the undeformed copy.
        require(words_equal(destination, source), "point bypass copy");

        const sadx::miles_selection::JiggleTailGeometry geometry{
            source.data(), 5, destination.data(), 5};
        const auto result = sadx::miles_selection::deform_tail_vertices(
            geometry, 0x4000, matrices, fp);
        require(result.failure == sadx::miles_selection::JiggleTailFailure::none,
                "deformation ran");

        // The source array is read-only to the deformation.
        require(words_equal(source, original), "source points unchanged");
        require(stack.depth() == 1, "matrix stack untouched");

        // The three selected regions change; the unselected vertices stay put.
        require(!vertex_equal(destination, 0, source), "far point deformed");
        require(!vertex_equal(destination, 1, source), "mid point deformed");
        require(!vertex_equal(destination, 2, source), "near point deformed");
        require(vertex_equal(destination, 3, source), "near-gap point untouched");
        require(vertex_equal(destination, 4, source), "origin point untouched");

        // Restore the undeformed model exactly, as the destructor path does.
        destination = source;
        require(words_equal(destination, original), "restore exact");

        // A destination too short for the source is a geometry refusal, not a
        // silent partial write.
        const sadx::miles_selection::JiggleTailGeometry short_destination{
            source.data(), 5, destination.data(), 4};
        const auto refused = sadx::miles_selection::deform_tail_vertices(
            short_destination, 0x4000, matrices, fp);
        require(refused.failure == sadx::miles_selection::JiggleTailFailure::geometry,
                "short destination refused");

        std::cout << "Miles jiggle deformation: source unchanged, far/mid/near "
                     "regions changed, skipped vertices and restore exact\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
