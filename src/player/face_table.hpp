#pragma once

#include <cstddef>
#include <cstdint>

namespace sadx::face_table {
// NOTSA: one source FACETBL row {nbFrame, faceNo}.
struct Row {
    std::uint8_t frames = 0;
    std::uint8_t next_face = 0;
};
// NOTSA: a borrowed source sequence; zero is the source null table pointer.
struct Sequence {
    const Row *data = nullptr;
    std::size_t count = 0;
    const Row *begin() const { return data; }
    const Row *end() const { return data + count; }
};
// NOTSA: the shared source face table. Each sequence includes its terminating
// zero row, so a walk stops on frames == 0 exactly as the original does.
Sequence sequence(std::uint16_t index);
std::uint16_t table_count();
} // namespace sadx::face_table
