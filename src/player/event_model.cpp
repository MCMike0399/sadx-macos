#include "player/event_model.hpp"

#include "player/event_actions.hpp"

namespace sadx::event_model {
namespace {
// The node mode bits the source tests before and during the submitted pose.
constexpr std::uint8_t kModeLoop = 1;       // odd modes wrap or advance the timer
constexpr std::uint8_t kModeAction = 4;     // the plain queued late_Action pose
constexpr std::uint8_t kModeActionMesh = 8; // the late_ActionMesh pose
constexpr std::uint8_t kModeNoLight = 0x20; // skip both palette selections
constexpr unsigned kFlagsShift = 4;         // queue flags = (mode >> 4) & 0xd
constexpr std::uint32_t kFlagsMask = 0xd;
} // namespace

void draw_event_action_model(TaskWorkArena &arena, const TaskWorkHandle &primary,
                             Services &services, const Inputs &inputs, std::int32_t light) {
    // The source returns before touching the event work on a missed-logic tick.
    if (inputs.missed_frames)
        return;
    PlayerEventActionNode *node = nullptr;
    try {
        node = event_actions::action_head(arena, primary);
    } catch (const event_actions::Error &) {
        // A null event work or action head returns without drawing.
        return;
    }
    if (!node)
        return;
    // The action motion's frame count is read before the texture and light setup.
    const auto frame_count =
        static_cast<float>(services.motion_frame_count(node->action.motion));
    const auto mode = static_cast<std::uint8_t>(node->mode);
    const bool light_enabled = light >= 0 && (mode & kModeNoLight) == 0;
    if (node->textures)
        services.select_textures(*node->textures);
    if (light_enabled)
        services.select_light(light);
    // The source's EPJoinVertexes welding pass is not recovered; the reached
    // pose renders without it, matching the integrated Gamma branch.
    // A node with link frames takes the unreached two-node blend path.
    if (node->link_frames != 0) {
        services.unrecovered("event_model_blend");
        return;
    }
    const auto timer = event_actions::action_timer(arena, primary);
    const auto flags = (mode >> kFlagsShift) & kFlagsMask;
    if ((mode & kModeActionMesh) != 0) {
        services.unrecovered("event_model_action_mesh");
        return;
    }
    if ((mode & kModeAction) != 0) {
        services.unrecovered("event_model_action_plain");
        return;
    }
    services.draw_pose(node->action.object, node->action.motion, timer, flags);
    // Order is behaviour: the timer advances before the palette is reset and
    // the new value is stored after the reset.
    auto advanced = timer + static_cast<float>(inputs.loop_count) * node->speed;
    if ((mode & kModeLoop) != 0) {
        if (advanced >= frame_count) {
            if (event_actions::next_action(arena, node) != nullptr) {
                services.unrecovered("event_model_next_action");
                return;
            }
            advanced = advanced - frame_count;
        }
    } else if (frame_count - 1.0f <= advanced) {
        // One-shot nodes advance the list head when the last frame is reached.
        services.unrecovered("event_model_one_shot");
        return;
    }
    if (light_enabled)
        services.select_light(0);
    event_actions::store_action_timer(arena, primary, advanced);
}

void draw_event_model(TaskWorkArena &arena, const TaskWorkHandle &primary, Services &services,
                      const Inputs &inputs) {
    draw_event_action_model(arena, primary, services, inputs, kPaletteLightType);
}
} // namespace sadx::event_model
