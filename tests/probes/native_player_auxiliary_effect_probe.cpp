#include "cpu/crt_integer.hpp"
#include "cpu/x87_math.hpp"
#include "guest/task_reference.hpp"
#include "player/char_bubble.hpp"
#include "player/char_bubble_table.hpp"

#include <cstring>
#include <optional>
#include <vector>

namespace {
struct ProbeStop {
    sadx::char_bubble::Boundary boundary;
};

// The fixture facts the oracle can withhold. Each unavailable fact stops at
// its source instruction through ProbeStop, so no game-tier optional models a
// fixture gap.
struct ProbeServices final : sadx::char_bubble::Services {
    const std::uint32_t *words = nullptr;
    const sadx::char_bubble::Table *table = nullptr;
    std::shared_ptr<sadx::char_bubble::Work> work;
    sadx::X87Context *fp = nullptr;

    std::uint16_t character_id() override {
        if (words[1] == 0)
            throw ProbeStop{sadx::char_bubble::Boundary::Registry};
        if (words[1] == 2)
            return static_cast<std::uint16_t>(words[2]);
        if (words[3])
            return static_cast<std::uint16_t>(words[4]);
        throw ProbeStop{sadx::char_bubble::Boundary::Registry};
    }
    std::optional<sadx::char_bubble::Player> player(std::int32_t index) override {
        if (words[1] == 0)
            throw ProbeStop{sadx::char_bubble::Boundary::Registry};
        if (words[1] == 1)
            return std::nullopt;
        sadx::char_bubble::Player player;
        player.index = static_cast<std::uint8_t>(index);
        return player;
    }
    std::uint8_t secondary_mode(sadx::char_bubble::Player) override {
        if (words[12] == 0)
            throw ProbeStop{sadx::char_bubble::Boundary::SecondaryMode};
        return static_cast<std::uint8_t>(words[13]);
    }
    std::uint32_t shadow_attributes_top(sadx::char_bubble::Player) override {
        throw ProbeStop{sadx::char_bubble::Boundary::Spawn};
    }
    float animation_frame(sadx::char_bubble::Player) override {
        throw ProbeStop{sadx::char_bubble::Boundary::AnimationFrame};
    }
    std::uint32_t random() override {
        throw ProbeStop{work && work->state != 0
                            ? sadx::char_bubble::Boundary::RandomPrimed
                            : sadx::char_bubble::Boundary::RandomIdle};
    }
    std::int32_t pending_logic_ticks() override { return 0; }
    std::uint32_t truncate_index(float encoded) override {
        return sadx::crt_ftol_low32(fp->from_float(encoded), *fp);
    }
    void set_blend(std::uint32_t, std::uint32_t) override {}
    void draw_sprite(const sadx::char_bubble::Sprite &, unsigned, std::uint32_t) override {}
};

void probe_init_callback(sadx::TaskScheduler &, const sadx::TaskHandle &) {}
void probe_exec_callback(sadx::TaskScheduler &, const sadx::TaskHandle &) {}
void probe_display_callback(sadx::TaskScheduler &, const sadx::TaskHandle &) {}
void probe_destroy_callback(sadx::TaskScheduler &, const sadx::TaskHandle &) {}

std::uint32_t address(const sadx::TaskWorkHandle &w) {
    return w ? 0x20000000 + w->data_offset() : 0;
}

std::uint32_t callback(sadx::TaskCallback f) {
    if (!f)
        return 0;
    if (f == &probe_init_callback)
        return 0x4a2b60;
    if (f == &probe_exec_callback)
        return 0x4a2570;
    if (f == &probe_display_callback)
        return 0x4a0760;
    if (f == &probe_destroy_callback)
        return 0x4a0720;
    if (f == &sadx::TaskScheduler::destroy_callback)
        return 0x40b570;
    if (f == &sadx::TaskScheduler::source_no_op)
        return 0x51f680;
    return 0xffffffff;
}

std::uint32_t boundary_address(std::optional<sadx::char_bubble::Boundary> boundary,
                               std::uint32_t op) {
    using B = sadx::char_bubble::Boundary;
    if (!boundary)
        return 0;
    if (op == 0) {
        switch (*boundary) {
        case B::PrimaryWork:
            return 0x4a2afd;
        case B::Registry:
            return 0x4a2b21;
        case B::CharacterTable:
            return 0x4a2b26;
        default:
            return 0;
        }
    }
    if (op == 1) {
        switch (*boundary) {
        case B::PrimaryWork:
        case B::Work:
            return 0x4a0728;
        case B::NodePrevious:
            return 0x4a0733;
        case B::NodeNext:
            return 0x4a0738;
        case B::NodeRelease:
            return 0x4a074d;
        default:
            return 0;
        }
    }
    switch (*boundary) {
    case B::PrimaryWork:
    case B::PlayerIndex:
        return 0x4a25aa;
    case B::Registry:
        return 0x4a25b5;
    case B::Selection:
        return 0x4a25cb;
    case B::NullRow:
        return 0x4a25ce;
    case B::SecondaryMode:
        return 0x4a25d9;
    case B::RandomPrimed:
        return 0x4a2600;
    case B::Spawn:
        return 0x4a262c;
    case B::RandomIdle:
        return 0x4a264d;
    case B::AnimationFrame:
        return 0x4a2687;
    default:
        return 0;
    }
}

} // namespace

// Explicit seeded owner fixtures:16 LE words,16 output words, complete arena.
// Source addresses are only provenance bytes for this comparison, never
// functional pointers in the native production task/work owners.
extern "C" int sadx_native_player_auxiliary_effect(const std::uint8_t *table_bytes,
                                                   std::size_t table_size,
                                                   const std::uint32_t *w, std::size_t words,
                                                   std::uint16_t cw, std::uint32_t *out,
                                                   std::size_t count, std::uint8_t *memory,
                                                   std::size_t memory_size) {
    if (!table_bytes || table_size != 0x438 || !w || words != 16 || !out || count != 16 ||
        !memory || memory_size != sadx::TaskWorkArena::usable_bytes + 32 || w[6] > 4)
        return 1;
    using namespace sadx::char_bubble;
    try {
        auto arena = std::make_shared<sadx::TaskWorkArena>(
            sadx::task_reference::pointer_encoder(0x20000000));
        sadx::TaskScheduler scheduler;
        if (!scheduler.initialize_source_pool(arena, std::shared_ptr<void>{}))
            return 2;
        auto task = scheduler.create_element(2, 2, &probe_init_callback).task;
        if (!task)
            return 2;
        const auto primary = task->primary_work;
        std::array<std::uint8_t, 64> seed{};
        seed.fill(static_cast<std::uint8_t>(w[15]));
        if (!arena->write(primary, 0, seed.data(), 64))
            return 3;
        Table table{};
        if (w[5] && !decode_table(table_bytes, table_size, table))
            return 1;
        sadx::X87Context fp(cw);
        ProbeServices services;
        services.words = w;
        services.table = w[5] ? &table : nullptr;
        services.fp = &fp;
        std::vector<sadx::TaskWorkHandle> nodes;
        for (unsigned i = 0; i < w[6]; ++i) {
            auto n = arena->allocate(52).work;
            if (!n || !arena->fill(n, 0, 0, 52))
                return 3;
            nodes.push_back(n);
        }
        if (w[0] != 0) {
            if (!arena->set_reference(primary, 0x10,
                                      nodes.empty() ? sadx::TaskWorkHandle{} : nodes[0]))
                return 3;
            for (unsigned i = 0; i < nodes.size(); ++i)
                if (!arena->set_reference(nodes[i], 0x2c,
                                          i ? nodes[i - 1] : sadx::TaskWorkHandle{}) ||
                    !arena->set_reference(nodes[i], 0x30,
                                          i + 1 < nodes.size() ? nodes[i + 1]
                                                              : sadx::TaskWorkHandle{}))
                    return 3;
        }
        std::optional<Boundary> stopped;
        if (w[0] == 0) {
            if (!w[14])
                task->primary_work.reset();
            try {
                initialize(scheduler, task, services.table, services,
                           {&probe_exec_callback, &probe_display_callback,
                            &probe_destroy_callback});
            } catch (const ProbeStop &stop) {
                stopped = stop.boundary;
            } catch (const Error &error) {
                stopped = error.boundary;
            }
        } else {
            auto work = std::make_shared<Work>();
            if (w[0] == 2) {
                work->state = static_cast<std::uint8_t>(w[8]);
                work->variant = static_cast<std::uint8_t>(w[9]);
                work->wait = static_cast<std::uint16_t>(
                    (w[15] & 0xff) | ((w[15] & 0xff) << 8));
                if (w[10] == 1)
                    work->selection = Selection{};
                else if (w[10] == 2)
                    work->selection = Selection{services.table,
                                                static_cast<std::uint8_t>(w[11])};
                task->auxiliary_native_work = work;
                services.work = work;
                const auto pointer = w[10] == 2 ? 0x9275a0U + w[11] * 216U : 0U;
                if (!arena->write(primary, 8, &pointer, 4) ||
                    !arena->write(primary, 0x34, &w[7], 4))
                    return 3;
            } else {
                work->state = static_cast<std::uint8_t>(w[15]);
                work->variant = static_cast<std::uint8_t>(w[15]);
                work->wait = static_cast<std::uint16_t>(
                    (w[15] & 0xff) | ((w[15] & 0xff) << 8));
                task->auxiliary_native_work = work;
                services.work = work;
            }
            if (!w[14])
                task->primary_work.reset();
            try {
                if (w[0] == 1)
                    destroy(scheduler, task);
                else
                    update(scheduler, task, services);
            } catch (const ProbeStop &stop) {
                stopped = stop.boundary;
            } catch (const Error &error) {
                stopped = error.boundary;
            }
        }
        // The typed work is the authoritative state; serialize the source
        // task-work fields it owns into the arena snapshot the oracle compares.
        if (const auto work = bind_work(task)) {
            if (w[0] == 0) {
                std::array<std::uint8_t, 7> zeros{};
                if (!arena->write(primary, 1, zeros.data(), 1) ||
                    !arena->write(primary, 3, zeros.data(), 1) ||
                    !arena->write(primary, 6, zeros.data(), 2))
                    return 3;
                if (!arena->set_reference(primary, 0x10, sadx::TaskWorkHandle{}))
                    return 3;
                const auto row = work->selection && work->selection->table
                                     ? 0x9275a0U + work->selection->group * 216U
                                     : 0U;
                if (!arena->write(primary, 8, &row, 4))
                    return 3;
            } else if (w[0] == 2) {
                if (!arena->write(primary, 1, &work->state, 1) ||
                    !arena->write(primary, 3, &work->variant, 1) ||
                    !arena->write(primary, 6, &work->wait, 2))
                    return 3;
            }
        }
        std::memset(out, 0, 16 * 4);
        std::memcpy(memory, arena->source_bytes().data(), memory_size);
        out[0] = 0;
        out[1] = boundary_address(stopped, w[0]);
        out[2] = 0;
        out[3] = 0;
        out[4] = callback(task->exec);
        out[5] = callback(task->destructor);
        out[6] = callback(task->display);
        out[7] = address(primary);
        if (const auto work = bind_work(task)) {
            if (work->selection) {
                out[8] = work->selection->table ? 2 : 1;
                out[9] = work->selection->group;
            }
        }
        out[10] = arena->free_head() ? 0x20000000 + *arena->free_head() : 0;
        out[11] = fp.control_word();
        out[12] = fp.exception_flags();
        for (unsigned i = 0; i < nodes.size(); ++i)
            if (nodes[i]->released())
                out[13] |= 1U << i;
        out[14] = bind_work(task) ? 1 : 0;
        out[15] = task->primary_state ? 1 : 0;
        return 0;
    } catch (const sadx::X87Error &) {
        return 4;
    }
}
