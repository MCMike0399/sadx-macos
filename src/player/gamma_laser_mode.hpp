#pragma once
#include <array>
#include <cstdint>

namespace sadx::gamma_laser_mode {
// NOTSA: ordered access to the E102WK 16-word input history (0x1f4..0x230) and
// the shared NormalizedAnalogs owner. Two-word samples are old angle/magnitude.
struct Services {
    virtual ~Services() = default;
    virtual std::uint32_t read_slot(unsigned slot) = 0;
    virtual void write_slot(unsigned slot, std::uint32_t bits) = 0;
    virtual std::array<std::uint32_t, 2> current_input(std::int32_t player) = 0;
    virtual void store_delayed_input(std::int32_t player, std::uint32_t angle_bits,
                                     std::uint32_t magnitude_bits) = 0;
};
// Shifts the eight-sample history down one pair, appends the current normalized
// analog pair, and in laser mode three copies the shifted pair back to the
// shared input so the aim follows a delayed sample.
// FUNCTION: SONIC 0x4c3780 GammaUpdateLaserMode
void update(Services &, std::int32_t player_index, bool mode_three);
} // namespace sadx::gamma_laser_mode
