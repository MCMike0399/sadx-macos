// Knuckles_ChildTaskA: source slots bind into the shared face-effect executor.
#include "player/character_initialization_effect.hpp"
#include "player/knuckles_selection_core.hpp"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace sadx;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct FakeCalls final : character_initialization_effect::Calls {
    bool present = true;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> siblings;
    std::vector<unsigned> event_updates;
    unsigned morphs = 0;
    const character_initialization_effect::FaceWork *stored_face = nullptr;
    unsigned stored_index = 0;

    character_initialization_effect::Handle object_slot(unsigned index) override {
        return 1000 + index;
    }
    character_initialization_effect::Handle motion_slot(unsigned index) override {
        return 2000 + index;
    }
    void set_object_sibling(character_initialization_effect::Handle object,
                            character_initialization_effect::Handle sibling) override {
        siblings.emplace_back(object, sibling);
    }
    bool player_present(unsigned) override { return present; }
    void update_event_face(unsigned index) override { event_updates.push_back(index); }
    void store_player_face(unsigned index,
                           const character_initialization_effect::FaceWork *face) override {
        stored_index = index;
        stored_face = face;
    }
    character_initialization_effect::EventFace event_face(unsigned) override { return {}; }
    character_initialization_effect::FaceTableRow
    face_table_row(character_initialization_effect::Handle, std::uint8_t) override {
        return {};
    }
    void apply_face_morph(const character_initialization_effect::FaceWork &,
                          character_initialization_effect::Handle) override {
        ++morphs;
    }
};

struct Fixture {
    TaskScheduler scheduler;
    std::shared_ptr<TaskWorkArena> arena = std::make_shared<TaskWorkArena>();
    TaskHandle task;
    std::shared_ptr<FakeCalls> calls = std::make_shared<FakeCalls>();
    std::shared_ptr<character_initialization_effect::TaskWork> work =
        std::make_shared<character_initialization_effect::TaskWork>();

    Fixture() {
        require(static_cast<bool>(scheduler.initialize_source_pool(arena, std::shared_ptr<void>{})),
                "source pool");
        const auto created =
            scheduler.create_element(2, 3, knuckles_selection::initialize_child_a);
        require(static_cast<bool>(created), "child task");
        task = created.task;
        player_initialization::establish_zeroed_primary(scheduler, task);
        player_initialization::bind_primary_view(task).player_index = 0;
        work->calls = calls;
        task->auxiliary_native_work = work;
    }
    void tick() { task->exec(scheduler, task); }
};
} // namespace

int main() {
    try {
        Fixture fixture;
        fixture.tick();
        require(fixture.task->exec == character_initialization_effect::run,
                "shared executor installed");
        require(fixture.task->destructor == character_initialization_effect::destroy,
                "shared destructor installed");
        require(static_cast<bool>(fixture.task->motion_work), "face work allocated");
        require(fixture.work->allocation == fixture.task->motion_work,
                "face work identity retained");
        require(fixture.work->face.sibling_object == 1054, "sibling slot 54");
        require(fixture.work->face.original_object == 1055, "original slot 55");
        require(fixture.work->face.morphed_object == 1056, "morphed slot 56");
        require(fixture.work->face.motion == 2000, "motion slot zero");

        fixture.tick();
        require(fixture.calls->event_updates.size() == 1 &&
                    fixture.calls->event_updates[0] == 0,
                "executor reads the event face request");
        require(fixture.calls->stored_face == &fixture.work->face &&
                    fixture.calls->stored_index == 0,
                "mode zero stores the face work on the player");
        require(fixture.calls->siblings.size() == 1 &&
                    fixture.calls->siblings[0] == std::make_pair(1054u, 1055u),
                "mode zero restores the original object");
        auto view = player_initialization::bind_primary_view(fixture.task);
        require(view.mode == 1, "mode zero advances to idle");

        fixture.tick();
        require(fixture.calls->morphs == 0, "no event face means no morph");
        require(fixture.calls->siblings.size() == 2 &&
                    fixture.calls->siblings[1] == std::make_pair(1054u, 1055u),
                "idle restores the original object again");
        std::cout << "Knuckles initialization effect: slots, mode zero and idle restore\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Knuckles initialization effect: " << error.what() << '\n';
        return 1;
    }
}
