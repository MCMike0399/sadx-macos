#include "player/character_initialization_effect.hpp"
#include "engine/sprite_registry.hpp"
#include "player/player_initialization.hpp"
#include "player/sonic_player.hpp"
#include <memory>
#include <stdexcept>

namespace sadx::character_initialization_effect {
namespace {
// NOTSA: the source's shared face reset: restore the original object,
// clear the frame and the pending table row, and leave the task idle.
void reset_table(FaceWork &face, Calls &calls, std::uint8_t &mode) {
    calls.set_object_sibling(face.sibling_object, face.original_object);
    face.frame = 0;
    face.frame_speed = 0;
    face.face = 0;
    face.table_point = 0;
    face.table = 0;
    mode = 1;
}
// NOTSA: advance the face frame, apply the morph and, on completion, step the
// source FACETBL row. The comparison follows the source FCOMP: NaN
// takes the not-less-than path, so it neither clamps nor completes.
void advance_face(FaceWork &face, Calls &calls, std::uint8_t &mode) {
    face.frame += face.frame_speed;
    if (face.frame >= 1.0f)
        face.frame = 1.0f;
    calls.apply_face_morph(face, face.morphed_object);
    if (face.frame >= 1.0f) {
        mode = 2;
        ++face.table_point;
    }
    calls.set_object_sibling(face.sibling_object, face.morphed_object);
}
// NOTSA: start one FACETBL row; a null table or a zero frame count resets to the
// original object and idle.
void begin_table_row(FaceWork &face, Calls &calls, std::uint8_t &mode) {
    mode = 2;
    const auto table = face.table;
    face.last_face = face.face;
    if (table == 0) {
        reset_table(face, calls, mode);
        return;
    }
    const auto row = calls.face_table_row(table, face.table_point);
    if (row.frames == 0) {
        reset_table(face, calls, mode);
        return;
    }
    face.face = row.next_face;
    face.frame = 0;
    face.frame_speed = 1.0f / static_cast<float>(row.frames);
    mode = 3;
    advance_face(face, calls, mode);
}
} // namespace

std::shared_ptr<TaskWork> task_work(const TaskHandle &task) {
    if (!task || !task->auxiliary_native_work)
        return {};
    return std::static_pointer_cast<TaskWork>(task->auxiliary_native_work);
}

void initialize(TaskScheduler &scheduler, const TaskHandle &task, unsigned sibling,
                unsigned original, unsigned morphed, unsigned motion) {
    const auto work = task_work(task);
    if (!work || !work->calls)
        throw std::runtime_error("character_initialization_effect_work");
    auto &calls = *work->calls;
    const auto arena = scheduler.work_arena();
    if (!arena)
        throw std::runtime_error("character_initialization_effect_arena");
    // The source CAlloc(1, 0x20) block becomes the task motion work. A null
    // result returns without installing the executor callbacks.
    const auto allocation =
        sprite_registry::allocate_zeroed(*arena, 1, sizeof(FaceWork));
    if (!allocation) {
        if (allocation.failure != TaskWorkFailure::Exhausted)
            throw std::runtime_error("character_initialization_effect_allocation");
        return;
    }
    task->motion_work = allocation.work;
    work->allocation = allocation.work;
    work->face = {};
    work->face.sibling_object = calls.object_slot(sibling);
    work->face.original_object = calls.object_slot(original);
    work->face.morphed_object = calls.object_slot(morphed);
    work->face.motion = calls.motion_slot(motion);
    task->exec = run;
    task->destructor = destroy;
}

void destroy(TaskScheduler &, const TaskHandle &task) {
    const auto work = task_work(task);
    // The source returns for a null motion work or a null sibling object.
    if (!work || !work->calls || work->face.sibling_object == 0)
        return;
    work->calls->set_object_sibling(work->face.sibling_object, work->face.original_object);
    work->face.table = 0;
}

void run(TaskScheduler &scheduler, const TaskHandle &task) {
    const auto work = task_work(task);
    if (!work || !work->calls)
        throw sonic::Unavailable("character_initialization_effect_work");
    auto &face = work->face;
    auto &calls = *work->calls;
    auto view = player_initialization::bind_primary_view(task);
    const auto player = view.player_index;
    // The source returns through FreeTask when playertwp[player] is null.
    if (!calls.player_present(player)) {
        (void)scheduler.free_task(task);
        return;
    }
    calls.update_event_face(player);
    switch (view.mode) {
    case 0:
        face.table_point = 0;
        calls.store_player_face(player, &face);
        if (face.table != 0)
            begin_table_row(face, calls, view.mode);
        else {
            calls.set_object_sibling(face.sibling_object, face.original_object);
            face.frame = 0;
            face.frame_speed = 0;
            view.mode = 1;
        }
        return;
    case 1: {
        const auto event = calls.event_face(player);
        if (event.frame_count == 0) {
            if (face.table != 0) {
                view.mode = 2;
                return;
            }
            calls.set_object_sibling(face.sibling_object, face.original_object);
            face.frame = 0;
            face.frame_speed = 0;
            return;
        }
        view.mode = 4;
        [[fallthrough]];
    }
    case 4: {
        const auto event = calls.event_face(player);
        if (event.frame_count == 0) {
            view.mode = 1;
            return;
        }
        face.last_face = event.last_face;
        face.face = event.face;
        face.frame = static_cast<float>(event.frame) / static_cast<float>(event.frame_count);
        calls.apply_face_morph(face, face.morphed_object);
        calls.set_object_sibling(face.sibling_object, face.morphed_object);
        return;
    }
    case 2:
        begin_table_row(face, calls, view.mode);
        return;
    case 3:
        advance_face(face, calls, view.mode);
        return;
    default:
        return;
    }
}
} // namespace sadx::character_initialization_effect
