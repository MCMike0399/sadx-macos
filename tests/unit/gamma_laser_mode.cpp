#include "player/gamma_laser_mode.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

namespace {
void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}
struct Memory final : sadx::gamma_laser_mode::Services {
    std::array<std::uint32_t, 16> slots{};
    std::array<std::array<std::uint32_t, 2>, 8> inputs{};
    unsigned writes = 0;
    std::uint32_t read_slot(unsigned slot) override { return slots[slot]; }
    void write_slot(unsigned slot, std::uint32_t bits) override {
        slots[slot] = bits;
        ++writes;
    }
    std::array<std::uint32_t, 2> current_input(std::int32_t player) override {
        return inputs[static_cast<unsigned>(player)];
    }
    void store_delayed_input(std::int32_t player, std::uint32_t angle,
                             std::uint32_t magnitude) override {
        inputs[static_cast<unsigned>(player)] = {angle, magnitude};
    }
};
} // namespace

int main() {
    {
        Memory memory;
        for (unsigned slot = 0; slot < 16; ++slot) memory.slots[slot] = 100 + slot;
        memory.inputs[3] = {0x0a, 0x0b};
        memory.inputs[5] = {0x55, 0x66};
        sadx::gamma_laser_mode::update(memory, 3, false);
        for (unsigned slot = 0; slot < 14; ++slot)
            require(memory.slots[slot] == 102 + slot, "history shifts down one pair");
        require(memory.slots[14] == 0x0a && memory.slots[15] == 0x0b,
                "current input appends as the newest pair");
        require(memory.inputs[3] == std::array<std::uint32_t, 2>{0x0a, 0x0b},
                "mode zero leaves the shared input untouched");
        require(memory.inputs[5] == std::array<std::uint32_t, 2>{0x55, 0x66},
                "other player slots stay untouched");
        require(memory.writes == 16, "every history slot is written exactly once");
    }
    {
        Memory memory;
        for (unsigned slot = 0; slot < 16; ++slot) memory.slots[slot] = 200 + slot;
        memory.inputs[6] = {0x11, 0x22};
        sadx::gamma_laser_mode::update(memory, 6, true);
        require(memory.slots[0] == 202 && memory.slots[13] == 215,
                "mode three still shifts the whole history");
        require(memory.slots[14] == 0x11 && memory.slots[15] == 0x22,
                "mode three still appends the current pair");
        require(memory.inputs[6] == std::array<std::uint32_t, 2>{202, 203},
                "mode three copies the shifted pair, not the dropped oldest pair");
    }
    std::printf("gamma_laser_mode: ok\n");
    return 0;
}
