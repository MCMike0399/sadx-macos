#pragma once

#include "engine/task.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>

namespace sadx::char_bubble {
// The source task work of a CharBubble task is its own taskwk union. Scale.y
// holds the float player index that PInitialize stores after creating the task,
// the counter pointer holds the selected character variant row, the value
// pointer starts the bubble list, and three timer bytes are the state, variant
// and wait counter. These typed fields are authoritative; the arena keeps the
// source allocation and PInitialize's index store.
struct Work {
    std::uint8_t state = 0;            // taskwk +0x01
    std::uint8_t variant = 0;          // taskwk +0x03
    std::uint16_t wait = 0;            // taskwk +0x06
    std::optional<std::uint8_t> group; // taskwk +0x08; null is no character row
    bool has_bubbles = false;          // taskwk +0x10; a node list starts empty
    float player_index = 0;            // taskwk +0x34
};

// NOTSA: the player facts the recovered update consumes, borrowed by the
// binding. A missing optional fact stops at its source instruction.
struct PlayerFacts {
    std::uint8_t character_id = 0;                            // taskwk +0x09
    std::optional<std::uint8_t> secondary_mode;               // taskwk +0x01
    std::optional<float> animation_frame;                     // playerwk +0x130
    std::optional<std::uint32_t> shadow_prior_attributes_top; // playerwk +0x1f4
};

// The three object callbacks the source init stores on the task.
struct Callbacks {
    TaskCallback exec = nullptr;
    TaskCallback display = nullptr;
    TaskCallback destructor = nullptr;
};

// NOTSA: borrowed source owners and product services. A missing player entry is
// the source null playertwp entry, never an unknown fixture fact.
struct Services {
    virtual ~Services() = default;
    virtual std::optional<PlayerFacts> player(std::uint8_t index) = 0;
    virtual std::uint16_t current_character() = 0; // GetCharacterID fallback
    virtual std::uint32_t random() = 0;            // CRT rand
    virtual std::int32_t pending_logic_ticks() = 0; // MissedFrames
    virtual void set_blend(std::uint32_t target, std::uint32_t mode) = 0; // njColorBlendingMode
};

enum class Boundary {
    Task,
    Callbacks,
    Work,
    Arena,
    PlayerIndex,
    PlayerSecondaryMode,
    PlayerAnimationFrame,
    PlayerShadowAttributes,
    CharacterRow,
    BubbleSpawn,
    BubbleChain,
    BubbleSprite,
    BubbleCleanup,
};

class Error : public std::runtime_error {
  public:
    explicit Error(Boundary boundary)
        : std::runtime_error("char bubble dependency is unavailable"), boundary(boundary) {}
    Boundary boundary;
};

// FUNCTION: SONIC 0x4a2b60 CharBubble_Init
void initialize(TaskScheduler &, const TaskHandle &, Services &, const Callbacks &);
// FUNCTION: SONIC 0x4a2570 CharBubble_Main
void update(TaskScheduler &, const TaskHandle &, Services &);
// FUNCTION: SONIC 0x4a0760 CharBubble_Display
void display(TaskScheduler &, const TaskHandle &, Services &);
// FUNCTION: SONIC 0x4a0720 CharBubble_Delete
void destroy(TaskScheduler &, const TaskHandle &);
// NOTSA: the typed auxiliary work installed by initialize.
std::shared_ptr<Work> bind_work(const TaskHandle &);
} // namespace sadx::char_bubble
