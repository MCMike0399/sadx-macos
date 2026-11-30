#include "player/char_bubble.hpp"

#include <cstring>

namespace sadx::char_bubble {
namespace {
// taskwk +0x34 (scale.y) holds PInitialize's float player index.
constexpr std::uint32_t kPlayerIndexOffset = 52;
constexpr std::uint32_t kListOffset = 16;
constexpr std::uint32_t kNodePreviousOffset = 44;
constexpr std::uint32_t kNodeNextOffset = 48;
constexpr std::uint32_t kNodePositionOffset = 4;
constexpr std::uint32_t kNodeAngleOffset = 28;
constexpr std::uint32_t kNodeFactorOffset = 32;
constexpr std::uint32_t kNodeScaleXOffset = 36;
constexpr std::size_t kCharacterGroupCount = 5;
// The source compares the player task's secondary mode byte with this value.
constexpr std::uint8_t kSwimmingMode = 39;
constexpr std::uint16_t kBubbleWaitFrames = 40;
// rand() is scaled by 2^-15, so the product is exact in binary32.
constexpr float kRandomUnitScale = 3.0517578125e-05f;
// The source doubling-halves its angle words; nothing else in the row is used.
constexpr std::uint32_t kRowVariantStride = 72;
constexpr std::uint32_t kRowThresholdOffset = 52;
constexpr std::uint32_t kTableGroupStride = 216;
constexpr std::uint32_t kTableBytes = 1080;

std::uint32_t read_word(const std::uint8_t *bytes) {
    return std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1]) << 8) |
           (std::uint32_t(bytes[2]) << 16) | (std::uint32_t(bytes[3]) << 24);
}

float read_float(const std::uint8_t *bytes) {
    std::uint32_t word = read_word(bytes);
    float value;
    std::memcpy(&value, &word, sizeof(value));
    return value;
}

// C++17 sign extension of the source's MOVSX on the low ftol byte.
std::int32_t signed_low_byte(std::uint32_t word) {
    const auto byte = static_cast<std::uint8_t>(word & 255U);
    return byte < 128 ? static_cast<std::int32_t>(byte)
                       : static_cast<std::int32_t>(byte) - 256;
}

bool retire(TaskScheduler &scheduler, const TaskHandle &task) {
    return static_cast<bool>(scheduler.free_task(task));
}

bool roll(const Work &work, Services &services) {
    const auto value = static_cast<std::int32_t>(services.random());
    const auto threshold = work.selection->table->roll_threshold(
        work.selection->group, work.variant);
    return static_cast<float>(value) * kRandomUnitScale < threshold;
}

// Actual4a04c0 returns before allocating any node unless bit 1 of the player's
// shadow top attributes is set. The spawn body is the next recovered step.
void try_spawn(Player player, Services &services) {
    const auto attributes = services.shadow_attributes_top(player);
    if ((attributes & 2U) == 0)
        return;
    throw Error(Boundary::Spawn);
}

std::optional<std::uint32_t> node_angle(TaskWorkArena &arena, const TaskWorkHandle &node) {
    std::uint8_t bytes[2] = {};
    if (!arena.read(node, kNodeAngleOffset, bytes, sizeof(bytes)))
        return std::nullopt;
    const auto word = static_cast<std::uint16_t>(bytes[0] | (std::uint16_t(bytes[1]) << 8));
    return word < 32768 ? static_cast<std::int32_t>(word)
                         : static_cast<std::int32_t>(word) - (1 << 16);
}
} // namespace

bool decode_table(const std::uint8_t *data, std::size_t size, Table &table) {
    if (!data || size != kTableBytes)
        return false;
    for (std::size_t group = 0; group < table.groups.size(); ++group) {
        auto &row = table.groups[group];
        row.character = read_word(data + group * kTableGroupStride);
        for (std::size_t variant = 0; variant < row.roll_threshold.size(); ++variant) {
            const auto at = group * kTableGroupStride + variant * kRowVariantStride +
                            kRowThresholdOffset;
            row.roll_threshold[variant] = read_float(data + at);
        }
    }
    return true;
}

std::shared_ptr<Work> bind_work(const TaskHandle &task) {
    if (!task)
        return {};
    return std::static_pointer_cast<Work>(task->auxiliary_native_work);
}

void initialize(TaskScheduler &scheduler, const TaskHandle &task, const Table *table,
                Services &services, const Callbacks &callbacks) {
    if (!task)
        throw Error(Boundary::Task);
    if (!callbacks.exec || !callbacks.display || !callbacks.destructor)
        throw Error(Boundary::Callbacks);
    // The source stores the display, exec and destructor subs before touching
    // the work fields.
    task->display = callbacks.display;
    task->exec = callbacks.exec;
    task->destructor = callbacks.destructor;
    if (!task->primary_work)
        throw Error(Boundary::PrimaryWork);
    if (!scheduler.work_arena())
        throw Error(Boundary::Arena);
    auto work = std::make_shared<Work>();
    // The source clears the list, state and wait counter, then calls
    // ObjectSelectedDebug. That routine is a bare zero return in this
    // executable, so the editor-selected branch is never taken.
    work->state = 0;
    work->variant = 0;
    work->wait = 0;
    // The source stores a null row pointer before scanning the five groups and
    // re-reads GetCharacterID(0) on every iteration.
    work->selection = Selection{};
    task->auxiliary_native_work = work;
    for (std::size_t group = 0; group < kCharacterGroupCount; ++group) {
        const auto character = services.character_id();
        if (!table)
            throw Error(Boundary::CharacterTable);
        if (character != table->character(group))
            continue;
        work->selection = Selection{table, static_cast<std::uint8_t>(group)};
        break;
    }
}

void update(TaskScheduler &scheduler, const TaskHandle &task, Services &services) {
    auto work = bind_work(task);
    if (!work)
        throw Error(Boundary::Work);
    if (!task->primary_work)
        throw Error(Boundary::PrimaryWork);
    auto arena = scheduler.work_arena();
    if (!arena)
        throw Error(Boundary::Arena);
    float encoded_index = 0;
    if (!arena->read(task->primary_work, kPlayerIndexOffset, &encoded_index,
                     sizeof(encoded_index)))
        throw Error(Boundary::PlayerIndex);
    // The source loads the index with x87 and converts it through _ftol2; the
    // low byte then indexes the player registry with MOVSX.
    const auto index = signed_low_byte(services.truncate_index(encoded_index));
    const auto player = services.player(index);
    if (!player) {
        if (!retire(scheduler, task))
            throw Error(Boundary::Task);
        return;
    }
    // The row check uses the variant stored by the previous call, before the
    // secondary mode recomputes it.
    if (!work->selection)
        throw Error(Boundary::Selection);
    if (!work->selection->table) {
        if (work->variant != 0)
            throw Error(Boundary::NullRow);
        if (!retire(scheduler, task))
            throw Error(Boundary::Task);
        return;
    }
    const auto secondary = services.secondary_mode(*player);
    const auto variant = secondary == kSwimmingMode
                             ? static_cast<std::uint8_t>(work->state == 0 ? 2 : 1)
                             : static_cast<std::uint8_t>(0);
    work->variant = variant;
    if (work->state != 0) {
        if (variant == 0) {
            if (roll(*work, services))
                try_spawn(*player, services);
        } else {
            try_spawn(*player, services);
        }
        if (work->wait != 0) {
            --work->wait;
        } else {
            work->state = 0;
            work->wait = static_cast<std::uint16_t>(work->wait - 1);
        }
    } else {
        if (variant != 0 && roll(*work, services))
            try_spawn(*player, services);
        const auto frame = services.animation_frame(*player);
        if (frame <= 1.0f) {
            work->state = 1;
            work->wait = kBubbleWaitFrames;
        }
    }
    display(scheduler, task, services);
    // Only a frame without a missed logic tick reaches the chain update; the
    // final wait increment follows it in the source.
    if (services.pending_logic_ticks() != 0)
        return;
    auto head = arena->reference(task->primary_work, kListOffset);
    if (!head)
        throw Error(Boundary::ListHead);
    // The source computes the bubble anchor before this check; its outputs feed
    // only the node body, so an empty list returns without it. A non-empty list
    // enters the inline node body, which scales the node velocity by an
    // uninitialised caller stack slot (no store to that slot exists in the
    // main callback) after the anchor transform; both remain a named stop.
    if (head.work)
        throw Error(Boundary::Chain);
    work->wait = static_cast<std::uint16_t>(work->wait + 1);
}

void display(TaskScheduler &scheduler, const TaskHandle &task, Services &services) {
    if (!task)
        throw Error(Boundary::Task);
    if (!task->primary_work)
        throw Error(Boundary::PrimaryWork);
    if (services.pending_logic_ticks() > 0)
        return;
    services.set_blend(0, 8);
    services.set_blend(1, 10);
    auto arena = scheduler.work_arena();
    if (!arena)
        throw Error(Boundary::Arena);
    auto node = arena->reference(task->primary_work, kListOffset);
    if (!node)
        throw Error(Boundary::ListHead);
    while (node.work) {
        Sprite sprite{};
        const auto angle = node_angle(*arena, node.work);
        if (!angle)
            throw Error(Boundary::Sprite);
        sprite.angle = *angle;
        if (!arena->read(node.work, kNodePositionOffset, &sprite.position,
                         sizeof(sprite.position)))
            throw Error(Boundary::Sprite);
        float scale_x = 0;
        if (!arena->read(node.work, kNodeScaleXOffset, &scale_x, sizeof(scale_x)))
            throw Error(Boundary::Sprite);
        sprite.scale_x = scale_x;
        float factor = 0;
        if (!arena->read(node.work, kNodeFactorOffset, &factor, sizeof(factor)))
            throw Error(Boundary::Sprite);
        sprite.scale_y = factor * scale_x;
        services.draw_sprite(sprite, 0, 49);
        node = arena->reference(node.work, kNodeNextOffset);
        if (!node)
            throw Error(Boundary::NodeNext);
    }
}

void destroy(TaskScheduler &scheduler, const TaskHandle &task) {
    if (!task)
        throw Error(Boundary::Task);
    if (!task->primary_work)
        throw Error(Boundary::PrimaryWork);
    auto arena = scheduler.work_arena();
    if (!arena)
        throw Error(Boundary::Arena);
    for (;;) {
        const auto head = arena->reference(task->primary_work, kListOffset);
        if (!head)
            throw Error(Boundary::ListHead);
        if (!head.work)
            return;
        const auto previous = arena->reference(head.work, kNodePreviousOffset);
        if (!previous)
            throw Error(Boundary::NodePrevious);
        const auto next = arena->reference(head.work, kNodeNextOffset);
        if (!next)
            throw Error(Boundary::NodeNext);
        auto stored = previous.work
                          ? arena->set_reference(previous.work, kNodeNextOffset, next.work)
                          : arena->set_reference(task->primary_work, kListOffset, next.work);
        if (!stored)
            throw Error(Boundary::NodeRelease);
        if (next.work) {
            stored = arena->set_reference(next.work, kNodePreviousOffset, previous.work);
            if (!stored)
                throw Error(Boundary::NodeRelease);
        }
        if (!arena->release(head.work))
            throw Error(Boundary::NodeRelease);
        // The head is reloaded after the release, as in the original.
    }
}
} // namespace sadx::char_bubble
