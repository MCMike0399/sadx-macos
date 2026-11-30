// UpdateEventFace, GetFaceNumber and SetFaceTable over the imported FACETBL table.
#include "player/event_face.hpp"
#include "player/face_table.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct FakeServices final : sadx::event_face::Services {
    std::string text;
    std::uint32_t random_value = 0;
    unsigned random_calls = 0;
    bool read_name(sadx::event_face::Cursor &cursor, char &value) override {
        const auto identity = sadx::event_face::cursor_identity(cursor);
        const auto offset = sadx::event_face::cursor_offset(cursor);
        if (identity == 0 || offset >= text.size())
            return false;
        value = text[offset];
        cursor = sadx::event_face::make_cursor(identity, static_cast<std::uint16_t>(offset + 1));
        return true;
    }
    std::uint32_t random() override {
        ++random_calls;
        return random_value;
    }
};
} // namespace

int main() {
    try {
        using namespace sadx;
        // The source frame advances inside a row, then reloads the next row and
        // advances the table cursor only on completion.
        {
            event_face::Work face;
            face.frame_count = 2;
            face.face = 3;
            face.table = event_face::make_cursor(2, 0);
            FakeServices services;
            event_face::update(face, services);
            require(face.frame == 1 && face.face == 3, "frame advances inside the row");
            require(event_face::cursor_offset(face.table) == 0, "row cursor waits");
            event_face::update(face, services);
            require(face.last_face == 3 && face.face == 1, "row 0 reloads face 1");
            require(face.frame == 0 && face.frame_count == 2, "row 0 frame count");
            require(event_face::cursor_offset(face.table) == 1, "row cursor advances");
            event_face::update(face, services);
            event_face::update(face, services);
            require(face.last_face == 1 && face.face == 2, "row 1 reloads face 2");
            require(event_face::cursor_offset(face.table) == 2, "row 1 cursor advances");
        }
        // A null table reloads the sequence named by the face string.
        {
            event_face::Work face;
            face.frame_count = 1;
            face.name = event_face::make_cursor(1, 0);
            FakeServices services;
            services.text = "B";
            event_face::update(face, services);
            require(face.last_face == 0 && face.face == 1, "named face B selects key 1");
            require(face.frame_count == 2, "selected row frame count");
            require(event_face::cursor_identity(face.table) == 2, "face index 1 selects sequence 1");
            require(event_face::cursor_offset(face.name) == 1, "name cursor advances");
        }
        // The source rejects only the character '0'; the negative index clears
        // the table and the name pointer.
        {
            event_face::Work face;
            face.frame_count = 1;
            face.table = event_face::make_cursor(32, 0);
            face.name = event_face::make_cursor(1, 0);
            FakeServices services;
            services.text = "0";
            event_face::update(face, services);
            require(face.frame_count == 0, "zero character stops the face");
            require(face.table.value == 0 && face.name.value == 0, "zero character clears cursors");
        }
        // Index zero and an empty sequence take the source 0.75/0.25 choice.
        {
            event_face::Work face;
            FakeServices services;
            services.random_value = 0;
            event_face::select_face_table(face, 0, services);
            require(event_face::cursor_identity(face.table) == 1, "random low selects neutral");
            require(services.random_calls == 1, "index zero draws once");
            services.random_value = 32767;
            event_face::select_face_table(face, 0, services);
            require(event_face::cursor_identity(face.table) == 2, "random high selects alternate");
            services.random_calls = 0;
            event_face::select_face_table(face, 2, services);
            require(event_face::cursor_identity(face.table) == 3, "index two selects sequence 2");
            require(services.random_calls == 0, "non-empty index needs no random draw");
            event_face::select_face_table(face, 31, services);
            require(services.random_calls == 1, "empty sequence takes the random choice");
        }
        // Character mapping: A-Z, a-z, '0', any other character and the terminator.
        {
            event_face::Work face;
            face.name = event_face::make_cursor(1, 0);
            FakeServices services;
            services.text = "Az0!";
            require(event_face::read_face_index(face, services) == 0, "A maps to zero");
            require(event_face::read_face_index(face, services) == 51, "z maps to 51");
            require(event_face::read_face_index(face, services) == -1, "zero maps to minus one");
            require(event_face::read_face_index(face, services) == 0, "other characters map to zero");
            require(event_face::read_face_index(face, services) == 0, "terminator maps to zero");
            require(face.name.value == 0, "terminator clears the name cursor");
        }
        std::cout << "Event face: row frame, named reload, rejection and table choice\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Event face: " << error.what() << '\n';
        return 1;
    }
}
