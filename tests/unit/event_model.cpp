// The shared event-model display body (DrawEventModel / DrawEventActionModel).
#include "engine/character_resources.hpp"
#include "engine/task.hpp"
#include "player/event_actions.hpp"
#include "player/event_model.hpp"
#include "player/player_initialization.hpp"
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace e = sadx::event_actions;
namespace m = sadx::event_model;

namespace {
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
// The action source supplies only identity pairs; the body never resolves them.
struct Source final : e::ActionSource {
    sadx::character_pack::ResourceId object(sadx::ActionHandle) override { return 2; }
    sadx::character_pack::ResourceId motion(sadx::ActionHandle) override { return 3; }
};
struct Recorder final : m::Services {
    std::vector<std::string> order;
    std::vector<std::int32_t> lights;
    std::uint32_t frame_count = 10;
    sadx::character_pack::ResourceId object = 0, motion = 0;
    float frame = -1;
    std::uint32_t flags = 0xdeadbeefU;
    const char *unrecovered_reason = nullptr;
    void select_textures(sadx::texture_lifetime::List &) override {
        order.push_back("textures");
    }
    void select_light(std::int32_t light) override {
        order.push_back("light");
        lights.push_back(light);
    }
    std::uint32_t motion_frame_count(sadx::character_pack::ResourceId) override {
        order.push_back("frame_count");
        return frame_count;
    }
    void draw_pose(sadx::character_pack::ResourceId object_identity,
                   sadx::character_pack::ResourceId motion_identity, float value,
                   std::uint32_t queue_flags) override {
        order.push_back("pose");
        object = object_identity;
        motion = motion_identity;
        frame = value;
        flags = queue_flags;
    }
    void unrecovered(const char *reason) override {
        order.push_back("unrecovered");
        unrecovered_reason = reason;
    }
};
struct Fixture {
    std::shared_ptr<sadx::TaskWorkArena> arena = std::make_shared<sadx::TaskWorkArena>();
    sadx::TaskScheduler scheduler;
    e::State state;
    Source source;
    e::Context context;
    sadx::TaskHandle task;
    sadx::texture_lifetime::List textures;
    Fixture() : context{*arena, state, source} {
        require(static_cast<bool>(scheduler.initialize_source_pool(arena, {})), "arena");
        const auto created = scheduler.create_element(2, 1, sadx::TaskScheduler::source_no_op);
        require(static_cast<bool>(created), "task");
        task = created.task;
        sadx::player_initialization::establish_zeroed_primary(scheduler, task);
        e::initialize(context, task->primary_work);
    }
    Fixture(const Fixture &) = delete;
    Fixture &operator=(const Fixture &) = delete;
    void action(std::int32_t mode, std::int32_t link, float speed) {
        e::set_action(context, task, sadx::ActionHandle{}, &textures, speed, mode, link);
    }
    void clear() { e::clear_action(context, task); }
};
float timer(Fixture &fixture) { return e::action_timer(*fixture.arena, fixture.task->primary_work); }
void set_timer(Fixture &fixture, float value) {
    e::store_action_timer(*fixture.arena, fixture.task->primary_work, value);
}
m::Inputs run(std::int32_t loop_count = 1) {
    m::Inputs inputs;
    inputs.loop_count = loop_count;
    return inputs;
}
} // namespace

int main() {
    // Reached PLON shape: mode 1, link 0, speed 0.25. The body reads the motion
    // frame count first, then selects the node texture list and palette light,
    // submits the node action at the event timer, resets the light, stores 0.25.
    {
        Fixture fixture;
        fixture.action(1, 0, 0.25f);
        Recorder recorder;
        set_timer(fixture, 0);
        m::draw_event_model(*fixture.arena, fixture.task->primary_work, recorder, run());
        require(recorder.order ==
                    std::vector<std::string>{"frame_count", "textures", "light", "pose", "light"},
                "reached event-model call order");
        require(recorder.lights == std::vector<std::int32_t>{m::kPaletteLightType, 0},
                "DrawEventModel uses PaletteLightType and resets to zero");
        require(recorder.object == 2 && recorder.motion == 3 && recorder.frame == 0 &&
                    recorder.flags == 0,
                "reached pose submits the node action at the event timer with flag zero");
        require(timer(fixture) == 0.25f, "looping timer advances by loop*speed");
    }
    // The missed-logic gate returns before any source read or draw.
    {
        Fixture fixture;
        fixture.action(1, 0, 0.25f);
        Recorder recorder;
        set_timer(fixture, 0.5f);
        m::Inputs inputs = run();
        inputs.missed_frames = true;
        m::draw_event_model(*fixture.arena, fixture.task->primary_work, recorder, inputs);
        require(recorder.order.empty(), "missed frames suppress the whole body");
        require(timer(fixture) == 0.5f, "missed frames leave the timer unchanged");
    }
    // A looping node with no successor wraps by subtracting its frame count.
    {
        Fixture fixture;
        fixture.action(1, 0, 0.25f);
        Recorder recorder;
        set_timer(fixture, 9.9f);
        m::draw_event_model(*fixture.arena, fixture.task->primary_work, recorder, run());
        const auto expected = (9.9f + 0.25f) - 10.0f;
        require(timer(fixture) == expected, "looping wrap subtracts the frame count");
        require(!recorder.unrecovered_reason, "wrap stays in the reached path");
    }
    // A negative palette light disables both selections. E102Display passes its
    // own light argument through the body entry.
    {
        Fixture fixture;
        fixture.action(1, 0, 0.25f);
        Recorder recorder;
        set_timer(fixture, 0);
        m::draw_event_action_model(*fixture.arena, fixture.task->primary_work, recorder, run(), -1);
        require(recorder.order == std::vector<std::string>{"frame_count", "textures", "pose"},
                "negative light skips the palette setup and reset");
    }
    // Mode bit 0x20 suppresses both palette selections.
    {
        Fixture fixture;
        fixture.action(0x21, 0, 0.25f);
        Recorder recorder;
        set_timer(fixture, 0);
        m::draw_event_model(*fixture.arena, fixture.task->primary_work, recorder, run());
        require(recorder.order == std::vector<std::string>{"frame_count", "textures", "pose"},
                "mode 0x20 skips the palette setup and reset");
        require(recorder.flags == 0, "mode 0x20 keeps the flag-zero single pose");
    }
    // Unreached branches stay named stops rather than drawing a wrong pose.
    {
        Fixture fixture;
        fixture.action(1, 1, 0.25f);
        Recorder recorder;
        m::draw_event_model(*fixture.arena, fixture.task->primary_work, recorder, run());
        require(recorder.unrecovered_reason &&
                    std::string(recorder.unrecovered_reason) == "event_model_blend" &&
                    recorder.object == 0,
                "link frames stop at the blend branch");
    }
    {
        Fixture fixture;
        fixture.action(0, 0, 0.25f);
        Recorder recorder;
        recorder.frame_count = 10;
        set_timer(fixture, 9.5f);
        m::draw_event_model(*fixture.arena, fixture.task->primary_work, recorder, run());
        require(recorder.unrecovered_reason &&
                    std::string(recorder.unrecovered_reason) == "event_model_one_shot",
                "an even mode one-shot stop is named");
    }
    {
        Fixture fixture;
        fixture.action(1, 0, 0.25f);
        fixture.action(1, 0, 0.25f);
        Recorder recorder;
        set_timer(fixture, 9.9f);
        m::draw_event_model(*fixture.arena, fixture.task->primary_work, recorder, run());
        require(recorder.unrecovered_reason &&
                    std::string(recorder.unrecovered_reason) == "event_model_next_action",
                "a looping node with a successor stops at the next-action branch");
    }
    std::cout << "Event-model body proves the reached PLON pose, gate, palette order and timer "
                 "advance; unreached blend/one-shot/next branches stay named stops\n";
    return 0;
}
