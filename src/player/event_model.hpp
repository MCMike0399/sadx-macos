#pragma once

#include "engine/character_pack.hpp"
#include "engine/native_texture_lifetime.hpp"
#include "engine/task.hpp"

#include <cstdint>

namespace sadx::event_model {
// NOTSA: borrowed renderer operations for the source event-model draw. One
// adapter per actor keeps this module free of any actor's display context.
struct Services {
    virtual ~Services() = default;
    // Source njSetTexture over the current event node's texture list.
    virtual void select_textures(texture_lifetime::List &) = 0;
    // Source ___dsSetPalette through the actor's display owner.
    virtual void select_light(std::int32_t light) = 0;
    // Source NJS_MOTION.frame_count for the event node's action motion.
    virtual std::uint32_t motion_frame_count(character_pack::ResourceId motion) = 0;
    // Source late_ActionEx, the reached single pose. The flags value is the
    // source's (mode >> 4) & 0xd queue argument.
    virtual void draw_pose(character_pack::ResourceId object, character_pack::ResourceId motion,
                           float frame, std::uint32_t flags) = 0;
    // An unreached source branch or absent native owner, reported by the caller.
    virtual void unrecovered(const char *reason) = 0;
};

// The two source words the event-model body reads.
struct Inputs {
    // MissedFrames: a nonzero value returns before any draw.
    bool missed_frames = false;
    // gu32loop_count: the event timer's per-tick advance factor.
    std::int32_t loop_count = 0;
};

// The original data cell initialises to two and no source instruction writes
// it; DrawEventModel passes it to the event-model body as the palette light.
// DATA: SONIC 0x90c4e8 PaletteLightType size=4
constexpr std::int32_t kPaletteLightType = 2;

// Draws the primary's current event action list node and advances the event
// timer. The palette light is the caller's argument; E102Display passes four.
// FUNCTION: SONIC 0x417fb0 DrawEventActionModel
void draw_event_action_model(TaskWorkArena &, const TaskWorkHandle &primary, Services &,
                             const Inputs &, std::int32_t light);

// Shared display wrapper: supplies PaletteLightType to the event-model body.
// FUNCTION: SONIC 0x4187d0 DrawEventModel
void draw_event_model(TaskWorkArena &, const TaskWorkHandle &primary, Services &,
                      const Inputs &);
} // namespace sadx::event_model
