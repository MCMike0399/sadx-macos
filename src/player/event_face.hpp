#pragma once

#include <cstddef>
#include <cstdint>

namespace sadx::event_face {
// NOTSA: a source facewk pointer becomes an imported identity plus a cursor.
// The identity is zero for the source null pointer. For the face table the
// offset is the row index; for the face-name string it is the character index.
struct Cursor {
    std::uint32_t value = 0;
};
// NOTSA: cursor accessors for the adapter that imports face-name strings.
std::uint16_t cursor_identity(Cursor);
std::uint16_t cursor_offset(Cursor);
Cursor make_cursor(std::uint16_t identity, std::uint16_t offset);
// NOTSA: the source facewk at eventwk +0x5c, 16 bytes with the source field
// offsets. dataPtr and tablePtr are native cursors, not guest pointers.
struct Work {
    std::uint8_t last_face = 0;   // +0x00 facewk.old
    std::uint8_t face = 0;        // +0x01 facewk.__new
    std::int16_t frame_count = 0; // +0x02 facewk.nbFrame
    std::int16_t frame = 0;       // +0x04 facewk.frame
    Cursor name{};                // +0x08 facewk.dataPtr
    Cursor table{};               // +0x0c facewk.tablePtr
};
static_assert(sizeof(Work) == 16);
static_assert(offsetof(Work, last_face) == 0);
static_assert(offsetof(Work, face) == 1);
static_assert(offsetof(Work, frame_count) == 2);
static_assert(offsetof(Work, frame) == 4);
static_assert(offsetof(Work, name) == 8);
static_assert(offsetof(Work, table) == 12);

// NOTSA: borrowed dependencies. The face-name strings are event script data
// that no importer provides yet, so the native reader reports an absent string
// and the source falls back to its neutral/random table exactly as with a null
// dataPtr. The random source is the pinned CRT rand.
struct Services {
    virtual ~Services() = default;
    // NOTSA: read one face-name character and advance the cursor; false is the
    // source's absent string or terminator.
    virtual bool read_name(Cursor &, char &) = 0;
    virtual std::uint32_t random() = 0;
};

// NOTSA: the native services: the event script face-name strings are not
// imported yet, so the source sees a null dataPtr, and randomness is the pinned
// CRT rand over the session seed.
class PinnedServices final : public Services {
  public:
    explicit PinnedServices(std::uint32_t *seed) : seed_(seed) {}
    bool read_name(Cursor &, char &) override { return false; }
    std::uint32_t random() override;
  private:
    std::uint32_t *seed_;
};

// FUNCTION: SONIC 0x418730 GetFaceNumber
std::int32_t read_face_index(Work &, Services &);
// FUNCTION: SONIC 0x4187f0 SetFaceTable
void select_face_table(Work &, std::int32_t index, Services &);
// FUNCTION: SONIC 0x418860 UpdateEventFace
void update(Work &, Services &);
} // namespace sadx::event_face
