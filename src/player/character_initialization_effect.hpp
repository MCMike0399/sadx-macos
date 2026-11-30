#pragma once
#include "engine/task.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>

namespace sadx::character_initialization_effect {
// Imported object and motion identities are opaque here; the adapter owns the
// source tables. A zero identity is the source NULL pointer.
using Handle = std::uint32_t;

// NOTSA: the source PL_FACE block. SonicInitializationEffect allocates
// 32 zeroed bytes, copies SONIC_OBJECTS slots 45/46/47 and SONIC_MOTIONS[0],
// stores the block in the effect task motion work and in playerwk+0x70 (pfp).
// Offsets are the source fields the shared executor reads and writes.
struct FaceWork {
    std::uint8_t last_face = 0;   // +0x00
    std::uint8_t face = 0;        // +0x01 next keyframe
    std::uint8_t request_face = 0; // +0x02 no recovered reader
    std::uint8_t table_point = 0; // +0x03 source FACETBL row
    float frame = 0;              // +0x04
    float frame_speed = 0;        // +0x08
    Handle table = 0;             // +0x0c FACETBL; zero for Sonic
    Handle sibling_object = 0;    // +0x10 SONIC_OBJECTS slot 45
    Handle original_object = 0;   // +0x14 SONIC_OBJECTS slot 46
    Handle morphed_object = 0;    // +0x18 SONIC_OBJECTS slot 47
    Handle motion = 0;            // +0x1c SONIC_MOTIONS slot 0
};
static_assert(sizeof(FaceWork) == 32);
static_assert(offsetof(FaceWork, last_face) == 0);
static_assert(offsetof(FaceWork, face) == 1);
static_assert(offsetof(FaceWork, table_point) == 3);
static_assert(offsetof(FaceWork, frame) == 4);
static_assert(offsetof(FaceWork, frame_speed) == 8);
static_assert(offsetof(FaceWork, table) == 12);
static_assert(offsetof(FaceWork, sibling_object) == 16);
static_assert(offsetof(FaceWork, original_object) == 20);
static_assert(offsetof(FaceWork, morphed_object) == 24);
static_assert(offsetof(FaceWork, motion) == 28);

// NOTSA: eventwk face fields at +0x5c, the face an event asks the player to show.
struct EventFace {
    std::uint8_t last_face = 0;  // +0x5c
    std::uint8_t face = 0;       // +0x5d
    std::int16_t frame_count = 0; // +0x5e
    std::int16_t frame = 0;      // +0x60
};
// NOTSA: one source FACETBL row, {nbFrame, faceNo}.
struct FaceTableRow {
    std::uint8_t frames = 0;
    std::uint8_t next_face = 0;
};

// NOTSA: the shared executor's dependencies. The installer and destructor use
// the first three methods; the executor uses the rest.
struct Calls {
    virtual ~Calls() = default;
    virtual Handle object_slot(unsigned index) = 0;
    virtual Handle motion_slot(unsigned index) = 0;
    virtual void set_object_sibling(Handle object, Handle sibling) = 0;
    virtual bool player_present(unsigned index) = 0;
    // Recovered as event_face::update; the adapter supplies the event face.
    virtual void update_event_face(unsigned index) = 0;
    // The source stores the face work pointer into playerwk+0x70 (pfp).
    virtual void store_player_face(unsigned index, const FaceWork *face) = 0;
    virtual EventFace event_face(unsigned index) = 0;
    // NOTSA: one source FACETBL row; the table is character source data and is
    // read through this seam.
    virtual FaceTableRow face_table_row(Handle table, std::uint8_t index) = 0;
    // NOTSA: the face morph tree walk is face_morph::morph_face_objects; the
    // adapter supplies its typed object, motion and geometry owners.
    virtual void apply_face_morph(const FaceWork &, Handle object) = 0;
};
struct TaskWork {
    TaskWorkHandle allocation;
    FaceWork face{};
    std::shared_ptr<Calls> calls;
};
// NOTSA: borrow the typed effect work stored on the task.
std::shared_ptr<TaskWork> task_work(const TaskHandle &);
// NOTSA: the installer Amy's and Big's initialization effects use. Sonic,
// Knuckles and Miles install the same allocation inline. The four source
// object/motion table rows come from the character's asset table.
void initialize(TaskScheduler &, const TaskHandle &, unsigned sibling, unsigned original,
                unsigned morphed, unsigned motion);
// FUNCTION: SONIC 0x440540 CharacterInitializationEffectDestruct
void destroy(TaskScheduler &, const TaskHandle &);
// FUNCTION: SONIC 0x440560 CharacterInitializationEffectExecutor
void run(TaskScheduler &, const TaskHandle &);
} // namespace sadx::character_initialization_effect
