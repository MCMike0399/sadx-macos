#include "player/gamma_laser_mode.hpp"

namespace sadx::gamma_laser_mode {
void update(Services &services, std::int32_t player_index, bool mode_three) {
    // The source drops the oldest pair by copying source slot i+2 into slot i.
    // Read every old word first so a store never feeds a later load.
    std::array<std::uint32_t, 16> old{};
    for (unsigned slot = 0; slot < old.size(); ++slot)
        old[slot] = services.read_slot(slot);
    std::array<std::uint32_t, 16> next{};
    for (unsigned slot = 0; slot < 14; ++slot)
        next[slot] = old[slot + 2];
    const auto current = services.current_input(player_index);
    next[14] = current[0];
    next[15] = current[1];
    // The writeback reads the just-shifted pair (old slots 2 and 3), not the pair
    // that was dropped; the shift already overwrote the oldest pair.
    if (mode_three)
        services.store_delayed_input(player_index, old[2], old[3]);
    for (unsigned slot = 0; slot < next.size(); ++slot)
        services.write_slot(slot, next[slot]);
}
} // namespace sadx::gamma_laser_mode
