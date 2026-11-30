#include "player/player_physics_constants.hpp"
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
std::vector<std::uint8_t> read(const char *path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
std::uint32_t word(const std::vector<std::uint8_t> &bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
std::uint32_t bits(float value) {
    std::uint32_t result;
    std::memcpy(&result, &value, 4);
    return result;
}
} // namespace

int main(int argc, char **argv) {
    require(argc == 5, "initializer, attribute, broadphase and parameter assets required");
    const auto initializer = read(argv[1]);
    require(initializer.size() == 52, "initializer asset size");
    const auto &native_initializer = player_contact_initializer_constants();
    for (std::size_t index = 0; index < native_initializer.bits.size(); ++index)
        require(native_initializer.bits[index] == word(initializer, index * 4),
                "initializer constant differs from the pinned source bytes");

    const auto attributes = read(argv[2]);
    require(attributes.size() == 40, "attribute asset size");
    const auto &native_attributes = player_contact_attribute_constants();
    require(bits(native_attributes.half) == word(attributes, 0), "half factor");
    require(bits(native_attributes.ordinary_weight_factor) == word(attributes, 4),
            "ordinary weight factor");
    require(bits(native_attributes.air_y_factor) == word(attributes, 8), "air y factor");
    require(bits(native_attributes.run_factor) == word(attributes, 12), "run factor");
    require(bits(native_attributes.alternate_weight_factor) == word(attributes, 16),
            "alternate weight factor");
    for (std::size_t index = 0; index < native_attributes.friction.size(); ++index)
        require(bits(native_attributes.friction[index]) == word(attributes, 20 + index * 4),
                "friction priority store differs");

    const auto scene = read(argv[3]);
    require(scene.size() == 12, "scene asset size");
    const auto &native_broadphase = player_scene_broadphase_constants();
    require(bits(native_broadphase.land_padding) == word(scene, 0), "land padding");
    require(bits(native_broadphase.node_distance_scale) == word(scene, 4),
            "node distance scale");

    const auto rows = read(argv[4]);
    require(rows.size() == 8 * 132, "all eight parameter rows required");
    const auto &native_defaults = player_contact_parameter_defaults();
    for (std::size_t row = 0; row < 8; ++row) {
        const auto offset = row * 132;
        require(native_defaults[row].weight && bits(*native_defaults[row].weight) == word(rows, offset + 120),
                "default weight differs from the source row");
        require(native_defaults[row].air_resist_y &&
                    bits(*native_defaults[row].air_resist_y) == word(rows, offset + 88),
                "default air resistance differs from the source row");
        require(native_defaults[row].run_accel &&
                    bits(*native_defaults[row].run_accel) == word(rows, offset + 60),
                "default run acceleration differs from the source row");
    }
    for (std::size_t row = 8; row < native_defaults.size(); ++row)
        require(!native_defaults[row].weight, "unobserved default rows stay absent");
    std::cout << "Contact constants match the pinned source bytes.\n";
}
