#include "cpu/fidelity_float.hpp"
#include "player/face_morph.hpp"

#include <cstdint>
#include <cstring>
#include <vector>

namespace {
constexpr unsigned kComponents = 3;
constexpr unsigned kMaxVertices = 64;

float float_at(std::uint32_t word) {
    float value;
    std::memcpy(&value, &word, sizeof(value));
    return value;
}
enum Input : unsigned {
    Amount = 0,
    Count,
    ControlWord,
    OldPoints,
    InputWords = OldPoints,
};
enum Output : unsigned {
    Points = 0,
};
} // namespace

extern "C" int sadx_native_big_morph_vertices(const std::uint32_t *input, std::uint32_t *output) {
    try {
        using namespace sadx;
        const auto count = input[Count];
        if (count > kMaxVertices)
            return 0;
        const auto words = static_cast<std::size_t>(count) * kComponents;
        fidelity::Context arithmetic(static_cast<std::uint16_t>(input[ControlWord]));
        std::vector<std::uint32_t> old_points(words);
        std::vector<std::uint32_t> new_points(words);
        std::vector<std::uint32_t> out_points(words);
        std::memcpy(old_points.data(), input + OldPoints, words * sizeof(std::uint32_t));
        std::memcpy(new_points.data(), input + OldPoints + words, words * sizeof(std::uint32_t));
        face_morph::big_morph_vertices(old_points.data(), new_points.data(), out_points.data(),
                                       float_at(input[Amount]), count, arithmetic);
        std::memcpy(output + Points, out_points.data(), words * sizeof(std::uint32_t));
        output[words] = arithmetic.exception_flags() & 0x3fU;
        output[words + 1] = 1;
        return 1;
    } catch (...) {
        return 0;
    }
}
