#pragma once

#include "engine/task.hpp"
#include "math/ninja_math.hpp"
#include "player/char_bubble_table.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>

namespace sadx::char_bubble {
// A borrowed entry of the live player registry. The value is the source
// task-work identity, never a guest address.
struct Player {
    std::uint8_t index = 0;
};

// The selected group row stored at taskwk +0x08. A null table is the source
// null row pointer after no table character matched.
struct Selection {
    const Table *table = nullptr;
    std::uint8_t group = 0;
};

// The typed auxiliary work PInitialize attaches after creating the task. These
// fields are the authoritative state the update writes; the arena keeps the
// source allocation identity.
struct Work {
    std::uint8_t state = 0;             // taskwk +0x01
    std::uint8_t variant = 0;           // taskwk +0x03
    std::uint16_t wait = 0;             // taskwk +0x06
    // taskwk +0x08. Empty is the source header before initialize stores it;
    // a present null row is the explicit no-selection value.
    std::optional<Selection> selection;
};

// The three object callbacks the source init stores on the task.
struct Callbacks {
    TaskCallback exec = nullptr;
    TaskCallback display = nullptr;
    TaskCallback destructor = nullptr;
};

// One sprite packet for the display walk. The two source asset identities are
// supplied by the adapter, not the game tier.
struct Sprite {
    NinjaVector position{};
    float scale_x = 0;
    float scale_y = 0;
    std::int32_t angle = 0;
};

// Borrowed source owners and product services. Each unavailable fact is a
// boundary in the adapter, never a game-tier optional.
struct Services {
    virtual ~Services() = default;
    virtual std::uint16_t character_id() = 0;                    // GetCharacterID(0)
    virtual std::optional<Player> player(std::int32_t index) = 0; // live player registry entry
    virtual std::uint8_t secondary_mode(Player player) = 0;      // taskwk +0x01
    virtual std::uint32_t shadow_attributes_top(Player player) = 0; // playerwk +0x1f4
    virtual float animation_frame(Player player) = 0;            // playerwk +0x130
    virtual std::uint32_t random() = 0;                          // source random draw
    virtual std::int32_t pending_logic_ticks() = 0;              // MissedFrames
    // The source converts the float player index through _ftol2; the
    // adapter owns the arithmetic context and returns its low word.
    virtual std::uint32_t truncate_index(float encoded) = 0;
    virtual void set_blend(std::uint32_t target, std::uint32_t mode) = 0;
    virtual void draw_sprite(const Sprite &sprite, unsigned option,
                             std::uint32_t flags) = 0;
};

enum class Boundary {
    Task,
    Callbacks,
    PrimaryWork,
    Arena,
    PlayerIndex,
    Registry,
    Selection,
    NullRow,
    SecondaryMode,
    CharacterTable,
    RandomPrimed,
    RandomIdle,
    Spawn,
    AnimationFrame,
    Work,
    ListHead,
    NodePrevious,
    NodeNext,
    NodeRelease,
    Chain,
    Sprite,
    Blend,
};

class Error : public std::runtime_error {
  public:
    explicit Error(Boundary boundary)
        : std::runtime_error("char bubble dependency is unavailable"), boundary(boundary) {}
    Boundary boundary;
};

// FUNCTION: SONIC 0x4a2b60 CharBubble_Init
void initialize(TaskScheduler &, const TaskHandle &, const Table *, Services &,
                const Callbacks &);
// FUNCTION: SONIC 0x4a2570 CharBubble_Main
void update(TaskScheduler &, const TaskHandle &, Services &);
// FUNCTION: SONIC 0x4a0760 CharBubble_Display
void display(TaskScheduler &, const TaskHandle &, Services &);
// FUNCTION: SONIC 0x4a0720 CharBubble_Delete
void destroy(TaskScheduler &, const TaskHandle &);
// NOTSA: the typed auxiliary work installed by initialize.
std::shared_ptr<Work> bind_work(const TaskHandle &);
} // namespace sadx::char_bubble
