#include "player/char_bubble.hpp"

namespace sadx::char_bubble {
namespace {
// taskwk +0x34 (scale.y) holds PInitialize's float player index.
constexpr std::uint32_t kPlayerIndexOffset = 52;
constexpr std::uint8_t kCharacterGroupCount = 5;
constexpr std::int8_t kPlayerSlotCount = 8;
// The source compares the player task's secondary mode byte with this value.
constexpr std::uint8_t kSwimmingMode = 39;
constexpr std::uint16_t kBubbleWaitFrames = 40;
// rand() is scaled by 2^-15, so the product is exact in binary32.
constexpr float kRandomUnitScale = 3.0517578125e-05f;

// SADX character ids; the bubble table has one group per swimmer.
enum class Character : std::uint16_t {
    Sonic = 0,
    Tails = 2,
    Knuckles = 3,
    Amy = 5,
    Gamma = 6,
    Big = 7,
};

// First dword of each 216-byte source group, in table order. Gamma and any
// other character have no group, so the source row pointer stays null.
std::optional<std::uint8_t> group_for_character(std::uint16_t character) {
    switch (character) {
    case static_cast<std::uint16_t>(Character::Tails):
        return 0;
    case static_cast<std::uint16_t>(Character::Big):
        return 1;
    case static_cast<std::uint16_t>(Character::Sonic):
        return 2;
    case static_cast<std::uint16_t>(Character::Knuckles):
        return 3;
    case static_cast<std::uint16_t>(Character::Amy):
        return 4;
    default:
        return std::nullopt;
    }
}

// GetCharacterID(0): the live player task id, else the current character word.
std::uint16_t character_id(Services &services) {
    if (const auto player = services.player(0))
        return player->character_id;
    return services.current_character();
}

// Row +0x34 is the roll threshold: variant zero rolls at 0.1 and the only
// rolling non-zero variant, two, rolls at 0.4. Variant one spawns without a
// roll, so its 0.9 row value is not consumed here.
float spawn_threshold(std::uint8_t variant) {
    return variant == 2 ? 0.4f : 0.1f;
}

// The source draws one rand word for this compare even when the bubble spawn
// body then rejects the spawn.
bool spawn_roll(Services &services, std::uint8_t variant) {
    const auto value = static_cast<std::int32_t>(services.random());
    return static_cast<float>(value) * kRandomUnitScale < spawn_threshold(variant);
}

// Actual4a04c0 returns before allocating any node unless bit 1 of the player's
// shadow top attributes is set. The selection preview has no water.
void try_spawn(const PlayerFacts &player) {
    if (!player.shadow_prior_attributes_top)
        throw Error(Boundary::PlayerShadowAttributes);
    if ((*player.shadow_prior_attributes_top & 2U) == 0)
        return;
    throw Error(Boundary::BubbleSpawn);
}

} // namespace

std::shared_ptr<Work> bind_work(const TaskHandle &task) {
    if (!task)
        return {};
    return std::static_pointer_cast<Work>(task->auxiliary_native_work);
}

void initialize(TaskScheduler &scheduler, const TaskHandle &task, Services &services,
                const Callbacks &callbacks) {
    if (!task)
        throw Error(Boundary::Task);
    if (!callbacks.exec || !callbacks.display || !callbacks.destructor)
        throw Error(Boundary::Callbacks);
    // The source stores the display, exec and destructor subs before touching
    // the work fields.
    task->display = callbacks.display;
    task->exec = callbacks.exec;
    task->destructor = callbacks.destructor;
    auto work = std::make_shared<Work>();
    // The source clears the bubble list, state and wait counter, then calls
    // ObjectSelectedDebug. That routine is a bare zero return in this
    // executable, so the editor-selected branch is never taken.
    if (!task->primary_work || !scheduler.work_arena())
        throw Error(Boundary::Arena);
    float encoded_index = 0;
    const auto read = scheduler.work_arena()->read(task->primary_work, kPlayerIndexOffset,
                                                   &encoded_index, sizeof(encoded_index));
    if (!read)
        throw Error(Boundary::PlayerIndex);
    work->player_index = encoded_index;
    // The source clears the variant and the row pointer, then scans the five
    // groups re-reading GetCharacterID(0) on every iteration.
    for (std::uint8_t group = 0; group < kCharacterGroupCount; ++group) {
        if (group_for_character(character_id(services)) == group) {
            work->group = group;
            break;
        }
    }
    task->auxiliary_native_work = work;
}

void update(TaskScheduler &scheduler, const TaskHandle &task, Services &services) {
    auto work = bind_work(task);
    if (!work)
        throw Error(Boundary::Work);
    if (!task->primary_work || !scheduler.work_arena())
        throw Error(Boundary::Arena);
    float encoded_index = 0;
    const auto read = scheduler.work_arena()->read(task->primary_work, kPlayerIndexOffset,
                                                   &encoded_index, sizeof(encoded_index));
    if (!read)
        throw Error(Boundary::PlayerIndex);
    // PInitialize is the only writer of this word and stores float(index) for
    // an index in 0..7, so the source CRT conversion is exact here.
    const auto index = static_cast<std::int32_t>(encoded_index);
    if (index < 0 || index >= kPlayerSlotCount)
        throw Error(Boundary::PlayerIndex);
    const auto player = services.player(static_cast<std::uint8_t>(index));
    if (!player) {
        if (!scheduler.free_task(task))
            throw Error(Boundary::Task);
        return;
    }
    // The row lookup uses the variant stored by the previous call when it
    // happens. A null base with variant zero is the source null row pointer.
    if (!work->group && work->variant == 0) {
        if (!scheduler.free_task(task))
            throw Error(Boundary::Task);
        return;
    }
    if (!work->group)
        throw Error(Boundary::CharacterRow);
    if (!player->secondary_mode)
        throw Error(Boundary::PlayerSecondaryMode);
    std::uint8_t variant = 0;
    if (*player->secondary_mode == kSwimmingMode)
        variant = static_cast<std::uint8_t>(work->state == 0 ? 2 : 1);
    work->variant = variant;
    if (work->state != 0) {
        if (variant == 0) {
            if (spawn_roll(services, variant))
                try_spawn(*player);
        } else {
            try_spawn(*player);
        }
        if (work->wait != 0)
            --work->wait;
        else {
            work->state = 0;
            work->wait = static_cast<std::uint16_t>(work->wait - 1);
        }
    } else {
        if (variant != 0 && spawn_roll(services, variant))
            try_spawn(*player);
        if (!player->animation_frame)
            throw Error(Boundary::PlayerAnimationFrame);
        if (*player->animation_frame <= 1.0f) {
            work->state = 1;
            work->wait = kBubbleWaitFrames;
        }
    }
    display(scheduler, task, services);
    // Only a frame without a missed logic tick reaches the chain update; the
    // final wait increment follows it in the source.
    if (services.pending_logic_ticks() != 0)
        return;
    throw Error(Boundary::BubbleChain);
}

void display(TaskScheduler &, const TaskHandle &task, Services &services) {
    auto work = bind_work(task);
    if (!work)
        throw Error(Boundary::Work);
    if (services.pending_logic_ticks() > 0)
        return;
    services.set_blend(0, 8);
    services.set_blend(1, 10);
    if (!work->has_bubbles)
        return;
    // The node sprite list is empty on the selection path; its sprite draw is
    // the next recovered step.
    throw Error(Boundary::BubbleSprite);
}

void destroy(TaskScheduler &, const TaskHandle &task) {
    auto work = bind_work(task);
    if (!work)
        throw Error(Boundary::Work);
    if (!work->has_bubbles)
        return;
    // The node unlink and free walk is the next recovered step.
    throw Error(Boundary::BubbleCleanup);
}
} // namespace sadx::char_bubble
