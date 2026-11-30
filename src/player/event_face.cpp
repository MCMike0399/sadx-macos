#include "player/event_face.hpp"
#include "cpu/crt_rand.hpp"
#include "player/face_table.hpp"

namespace sadx::event_face {
namespace {
// NOTSA: the packed cursor splits into a sequence/string identity and a cursor.
constexpr unsigned kIdentityBits = 16;
constexpr std::uint32_t kIdentityMask = 0xffff;
// The source maps lowercase letters to indices 26..51.
constexpr std::int32_t kLowerFaceBase = 26;
constexpr std::int32_t kInvalidFace = -1;
// The source picks the neutral or the alternate table for face index zero:
// rand() / 32768 < 0.75 keeps the neutral sequence.
constexpr float kRandomScale = 1.0f / 32768.0f;
constexpr float kRandomThreshold = 0.75f;

Cursor advanced(const Cursor &cursor) {
    return make_cursor(cursor_identity(cursor),
                       static_cast<std::uint16_t>(cursor_offset(cursor) + 1));
}
// NOTSA: the source reads the row the table cursor names; an absent or past-end
// cursor reads as the zero row that terminates every source sequence.
face_table::Row row(const Cursor &cursor) {
    const auto sequence_index = cursor_identity(cursor);
    if (sequence_index == 0)
        return {};
    const auto rows = face_table::sequence(static_cast<std::uint16_t>(sequence_index - 1));
    const auto index = cursor_offset(cursor);
    if (index >= rows.count)
        return {};
    return rows.data[index];
}
} // namespace

std::uint16_t cursor_identity(Cursor cursor) {
    return static_cast<std::uint16_t>(cursor.value & kIdentityMask);
}
std::uint16_t cursor_offset(Cursor cursor) {
    return static_cast<std::uint16_t>(cursor.value >> kIdentityBits);
}
Cursor make_cursor(std::uint16_t identity, std::uint16_t offset) {
    return {static_cast<std::uint32_t>(identity) |
            (static_cast<std::uint32_t>(offset) << kIdentityBits)};
}

std::uint32_t PinnedServices::random() {
    return seed_ ? crt_rand_seed_6443bf(*seed_) : 0;
}

std::int32_t read_face_index(Work &face, Services &services) {
    if (cursor_identity(face.name) == 0) {
        face.name = {};
        return 0;
    }
    char value = 0;
    if (!services.read_name(face.name, value)) {
        face.name = {};
        return 0;
    }
    if (value == 0) {
        face.name = {};
        return 0;
    }
    if (value >= 'A' && value <= 'Z')
        return value - 'A';
    if (value >= 'a' && value <= 'z')
        return value - 'a' + kLowerFaceBase;
    // The source only rejects the character '0'; every other unknown character
    // maps to the neutral face index zero.
    if (value == '0')
        return kInvalidFace;
    return 0;
}

void select_face_table(Work &face, std::int32_t index, Services &services) {
    if (index < 0) {
        face.name = {};
        face.table = {};
        face.frame_count = 0;
        return;
    }
    auto selected = static_cast<std::uint16_t>(index);
    const auto rows = face_table::sequence(selected);
    const bool empty = rows.count == 0 || rows.data[0].frames == 0;
    if (selected == 0 || empty) {
        const auto value = static_cast<float>(services.random()) * kRandomScale;
        selected = value < kRandomThreshold ? 0 : 1;
    }
    // Sequence identities are one-based so a zero cursor is the source null.
    face.table = make_cursor(static_cast<std::uint16_t>(selected + 1), 0);
}

void update(Work &face, Services &services) {
    // The source returns before touching the frame while no row is playing.
    if (face.frame_count == 0)
        return;
    ++face.frame;
    if (face.frame < face.frame_count)
        return;
    face.last_face = face.face;
    face.frame = 0;
    // A null table pointer or a zero first row reloads the table from the
    // face-name request before the next row is consumed.
    if (cursor_identity(face.table) == 0 || row(face.table).frames == 0) {
        const auto index = read_face_index(face, services);
        select_face_table(face, index, services);
        if (face.frame_count == 0)
            return;
    }
    const auto next = row(face.table);
    face.table = advanced(face.table);
    face.frame_count = next.frames;
    face.face = next.next_face;
}
} // namespace sadx::event_face
