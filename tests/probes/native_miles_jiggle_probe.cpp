#include "cpu/fidelity_float.hpp"
#include "player/miles_selection_core.hpp"

#include <cstdint>
#include <cstring>

namespace {
float float_at(std::uint32_t word) {
    float value;
    std::memcpy(&value, &word, sizeof(value));
    return value;
}
std::uint32_t bits_of(float value) {
    std::uint32_t word;
    std::memcpy(&word, &value, sizeof(word));
    return word;
}
enum Input : unsigned {
    VerticalSpeed = 0,
    SpeedX,
    SpeedY,
    SpeedZ,
    Cosine,
    InitialPhase,
    ControlWord,
    InputWords,
};
enum Output : unsigned {
    OutAngle = 0,
    OutVerticalSpeed,
    OutPhase,
    OutCosineAngle,
    OutFlags,
    OutStatus,
    OutputWords,
};

// NOTSA: the source njCos callee is scripted from the case so the probe
// compares the recovered arithmetic, not the sine-table implementation.
struct ScriptedTrig final : sadx::miles_selection::JiggleTrig {
    explicit ScriptedTrig(float cosine) : value(cosine) {}
    float value;
    std::int32_t angle = 0;
    unsigned calls = 0;
    float cosine(std::int32_t received) override {
        ++calls;
        angle = received;
        return value;
    }
};
} // namespace

extern "C" int sadx_native_miles_jiggle(const std::uint32_t *input, std::uint32_t *output) {
    try {
        using namespace sadx;
        fidelity::Context arithmetic(static_cast<std::uint16_t>(input[ControlWord]));
        miles_selection::JiggleWorkState work{};
        work.vertical_speed = float_at(input[VerticalSpeed]);
        work.phase = static_cast<std::int32_t>(input[InitialPhase]);
        const miles_selection::JiggleSpeed speed{float_at(input[SpeedX]), float_at(input[SpeedY]),
                                                 float_at(input[SpeedZ])};
        ScriptedTrig trig{float_at(input[Cosine])};
        const auto result = miles_selection::advance_jiggle(work, speed, trig, arithmetic);
        std::memset(output, 0, OutputWords * sizeof(std::uint32_t));
        output[OutAngle] = static_cast<std::uint32_t>(result.angle);
        output[OutVerticalSpeed] = bits_of(work.vertical_speed);
        output[OutPhase] = static_cast<std::uint32_t>(result.phase);
        output[OutCosineAngle] = static_cast<std::uint32_t>(trig.angle);
        output[OutFlags] = arithmetic.exception_flags() & 0x3fU;
        output[OutStatus] = trig.calls == 1 ? 1 : 0;
        return 1;
    } catch (...) {
        return 0;
    }
}
