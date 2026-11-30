#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace sadx::char_bubble {
// The source character-bubble table: five 216-byte groups, each holding three
// 72-byte variant rows. Only the fields the bubble task consumes are typed:
// the group's character id at +0x00 and each variant's roll threshold at
// +0x34. The remaining source bytes stay unrecovered rather than guessed.
struct Table {
    struct Group {
        std::uint32_t character = 0;
        std::array<float, 3> roll_threshold{};
    };
    std::array<Group, 5> groups{};

    std::uint32_t character(std::size_t group) const {
        return groups.at(group).character;
    }
    float roll_threshold(std::size_t group, std::uint8_t variant) const {
        return groups.at(group).roll_threshold.at(variant);
    }
};

// Decodes the imported 0x438-byte table asset (five 216-byte groups, three
// 72-byte variants, threshold float at +0x34). Returns false on a wrong size.
bool decode_table(const std::uint8_t *data, std::size_t size, Table &table);

// The checked-in rendering of the pinned table; a unit test proves every value
// equals the imported asset bytes.
const Table &character_bubble_table();
} // namespace sadx::char_bubble
