// player/sonic_model: Sonic_Jiggle_Main's three-pass quill deformation.
// The source reads the original model's contiguous point/normal block and writes
// the deformed model; the reused pass-three cursors continue into the normals.
#include "engine/ninja_matrix.hpp"
#include "math/ninja_sine_table.hpp"
#include "player/sonic_model.hpp"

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

} // namespace

int main() {
    try {
        sadx::NinjaMatrix unit{};
        unit[0] = unit[5] = unit[10] = unit[15] = 1.0f;
        sadx::NinjaMatrixStack stack({unit, unit, unit, unit}, 1, 0);
        sadx::NinjaMatrixPrimitives matrices(sadx::ninja_sine_table(), unit, stack);
        sadx::X87Context fp(0x27f);

        std::vector<std::uint32_t> source_points{
            bits(-3.0f), bits(0.0f), bits(0.0f),
            bits(-1.5f), bits(0.0f), bits(0.0f),
            bits(-0.9f), bits(0.0f), bits(0.0f),
            bits(0.0f),  bits(0.0f), bits(0.0f)};
        std::vector<std::uint32_t> source_normals{
            bits(-0.8f), bits(0.0f), bits(0.0f),
            bits(-0.7f), bits(0.0f), bits(0.0f),
            bits(0.5f),  bits(0.0f), bits(0.0f),
            bits(0.0f),  bits(0.0f), bits(0.0f)};
        const auto original_points = source_points;
        const auto original_normals = source_normals;
        auto destination_points = source_points;
        auto destination_normals = source_normals;

        sadx::sonic_model::JiggleGeometry source{
            source_points.data(), 4, source_normals.data(), 4};
        sadx::sonic_model::JiggleGeometry destination{
            destination_points.data(), 4, destination_normals.data(), 4};
        const sadx::sonic_model::JiggleRotation rotation{0, 0x4000, 0};

        // Bypass: the destination starts as the undeformed copy.
        require(words_equal(destination_points, source_points), "point bypass copy");
        require(words_equal(destination_normals, source_normals), "normal bypass copy");

        const auto result =
            sadx::sonic_model::deform_quill_vertices(rotation, source, destination, matrices, fp);
        require(result.failure == sadx::sonic_model::JiggleDeformFailure::none, "deform ran");

        // The source block is read-only to the deformation.
        require(words_equal(source_points, original_points), "source points unchanged");
        require(words_equal(source_normals, original_normals), "source normals unchanged");

        // Pass two (limit -1.2) writes the far vertices; the near ones stay put.
        require(destination_points[0] != source_points[0] ||
                    destination_points[1] != source_points[1] ||
                    destination_points[2] != source_points[2],
                "far point deformed");
        require(destination_points[3] != source_points[3] ||
                    destination_points[4] != source_points[4] ||
                    destination_points[5] != source_points[5],
                "second point deformed");
        require(destination_points[6] == source_points[6] &&
                    destination_points[7] == source_points[7] &&
                    destination_points[8] == source_points[8],
                "near point untouched");
        require(destination_points[9] == source_points[9] &&
                    destination_points[10] == source_points[10] &&
                    destination_points[11] == source_points[11],
                "positive point untouched");

        // Pass three continues into the normals with the -0.6 limit.
        require(destination_normals[0] != source_normals[0] ||
                    destination_normals[1] != source_normals[1] ||
                    destination_normals[2] != source_normals[2],
                "first normal deformed");
        require(destination_normals[3] != source_normals[3] ||
                    destination_normals[4] != source_normals[4] ||
                    destination_normals[5] != source_normals[5],
                "second normal deformed");
        require(destination_normals[6] == source_normals[6] &&
                    destination_normals[7] == source_normals[7] &&
                    destination_normals[8] == source_normals[8],
                "positive normal untouched");
        require(stack.depth() == 1, "matrix stack restored");

        // Restore the undeformed model, exactly as Sonic_Jiggle_Delete does.
        destination_points = source_points;
        destination_normals = source_normals;
        require(words_equal(destination_points, source_points), "restored points");
        require(words_equal(destination_normals, source_normals), "restored normals");

        std::cout << "Sonic jiggle quill deformation: model 8 source unchanged, "
                     "model 9 points and normals changed, restore exact\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
