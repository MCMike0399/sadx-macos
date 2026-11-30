#include "player/gamma_laser_mode.hpp"
#include <array>
#include <cstring>

namespace {
struct Memory final : sadx::gamma_laser_mode::Services {
    const std::uint32_t *input;
    std::uint32_t *output;
    explicit Memory(const std::uint32_t *input, std::uint32_t *output)
        : input(input), output(output) {
        for (unsigned slot = 0; slot < 16; ++slot)
            output[slot] = input[2 + slot];
        for (unsigned word = 0; word < 16; ++word)
            output[16 + word] = input[18 + word];
    }
    std::uint32_t read_slot(unsigned slot) override { return output[slot]; }
    void write_slot(unsigned slot, std::uint32_t bits) override { output[slot] = bits; }
    std::array<std::uint32_t, 2> current_input(std::int32_t player) override {
        const auto base = 16 + static_cast<unsigned>(player) * 2;
        return {output[base], output[base + 1]};
    }
    void store_delayed_input(std::int32_t player, std::uint32_t angle_bits,
                             std::uint32_t magnitude_bits) override {
        const auto base = 16 + static_cast<unsigned>(player) * 2;
        output[base] = angle_bits;
        output[base + 1] = magnitude_bits;
    }
};
} // namespace

extern "C" int sadx_native_gamma_laser_mode(const std::uint32_t *input, std::uint32_t *output) {
    std::fill_n(output, 32, 0);
    Memory memory(input, output);
    sadx::gamma_laser_mode::update(memory, static_cast<std::int32_t>(input[0]), input[1] != 0);
    return 1;
}
