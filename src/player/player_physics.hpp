#pragma once

#include "player/player_join_vertices.hpp"
#include "player/player_motion.hpp"
#include "player/player_contact.hpp"
#include "engine/task.hpp"
#include "engine/scene_resource_reference.hpp"
#include "player/player_animation_state.hpp"
#include <optional>

namespace sadx {

namespace character_initialization_effect { struct FaceWork; }

// One native owner shared by acceleration, heading and speed. Source routines
// consume only their own fields; an unavailable optional collision/floor fact
// is never silently supplied by a zero vector or another independent snapshot.
struct PlayerPhysicsState {
    PlayerMotion motion;
    float dotp;                            // playerwk +0x1c
    NinjaVector effect;                    // +0x20
    std::optional<NinjaVector> floor_normal; // +0x50
    std::uint32_t attributes;               // +0x5c
    std::uint32_t shadow_attributes_top;     // +0x1e4
    std::optional<PlayerContactWork> contact_work = {}; // playerwk +0x64, owned contact fields
    std::optional<NinjaVector> source_vector_at_44 = {}; // source position/collision scratch +0x44
    std::optional<std::uint32_t> prior_attributes = {}; // +0x60, copied before current attrs clear
    std::optional<float> path_distance = {}; // source playerwk+0x18
    std::optional<TaskHandle> held_task_at_68 = {}; // unknown outer, observed-null handle
    std::optional<std::uint16_t> equipment = {}; // playerwk +0x4
    std::optional<std::uint16_t> island_number_at_12 = {};
    std::optional<std::int16_t> animation_mode = {}, // playerwk +0x120
        join_vertex_mode_at_122 = {};
    std::optional<float> shadow_scale = {};
    std::optional<std::uint16_t> flags_at_10 = {};
    std::optional<std::int16_t> no_control_time_at_a = {};
    std::optional<TaskHandle> moving_task_at_6c = {};
    // playerwk +0x70 (pfp); the source stores the player face work pointer here.
    const character_initialization_effect::FaceWork *face_work = nullptr;
    std::optional<SceneResourceReference> cached_land_object_at_74 = {};
    std::optional<std::uint16_t> source_flags_at_6 = {},timer_at_7e = {};
    std::optional<std::uint16_t> requested_animation_at_124 = {},current_animation_at_126 = {},previous_animation_at_128 = {};
    std::optional<float> source_charge_at_0 = {}; // source work union float+0
    std::optional<std::int16_t> timer_at_80 = {},timer_at_82 = {},jump_timer_at_8 = {};
    std::optional<std::uint16_t> idle_timer_at_e = {};
    PlayerAnimationTail animation_tail = {}; // unknown fields until source calloc establishes availability
    std::optional<std::int16_t> breath_timer = {}; // playerwk +0xc
    std::optional<float> shadow_top_y = {}; // shadowwk y_top, playerwk +0x1ec
    std::optional<std::uint32_t> shadow_prior_attributes_top = {}; // shadowwk _Attr_top, +0x1f4
    std::optional<std::int32_t> shadow_angle_x = {}; // shadowwk angx, playerwk +0x1dc
    std::optional<std::int32_t> shadow_angle_z = {}; // shadowwk angz, +0x1e0
    std::optional<std::uint32_t> shadow_attributes_bottom = {}; // shadowwk Attr_bottom, +0x1e8
    std::optional<float> shadow_bottom_y = {}; // shadowwk y_bottom, +0x1f0
    std::optional<std::uint32_t> shadow_prior_attributes_bottom = {}; // shadowwk _Attr_bottom, +0x1f8
    // playerwk +0x14c..+0x1d8. PJoinVertexes modes 4..9 are the only writers
    // recovered so far; display attachment code still reads these through the
    // original allocation in the reference adapter.
    PlayerAttachmentVectors attachment_vectors = {};
    // playerwk +0x7c. The source's free union is zero-filled; Sonic's common
    // tail shifts this byte once per frame. Characters that store a reference
    // in the same source word keep their own transport.
    std::uint8_t free_work_shift_byte = 0;
};

// NOTSA: the current animation frame borrowed by effect callbacks. A missing
// optional means the source frame word was never observed.
inline std::optional<float> animation_frame(const PlayerPhysicsState &player) {
    return player.animation_tail.frame_at_130;
}

inline const NinjaVector* player_contact_direction(const PlayerPhysicsState& player) noexcept {
    if(!player.contact_work || !player.contact_work->direction_at_1c)return nullptr;
    return &*player.contact_work->direction_at_1c;
}

// NOTSA: semantic borrow of the playerwk status word consumed by the Big guards.
inline std::optional<std::uint16_t> player_status_flags(
    const PlayerPhysicsState& player) noexcept {
    return player.flags_at_10;
}

// NOTSA: semantic borrow of the playerwk no-control timer consumed by GetAnalog.
inline std::optional<std::int16_t> player_no_control_timer(
    const PlayerPhysicsState& player) noexcept {
    return player.no_control_time_at_a;
}

} // namespace sadx
