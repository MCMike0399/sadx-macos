#include "cpu/fidelity_float.hpp"
#include "player/sonic_model.hpp"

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
    RollMotion = 0,
    SwingMotion,
    SwingPitchPhase,
    SwingYawPhase,
    RollPhase,
    VerticalSpeed,
    RollCosine,
    YawCosine,
    PitchSine,
    ControlWord,
    InputWords,
};
enum Output : unsigned {
    OutRollAngle = 0,
    OutYawAngle,
    OutPitchAngle,
    OutRotationX,
    OutRotationY,
    OutRotationZ,
    OutRollMotion,
    OutSwingMotion,
    OutRollPhase,
    OutSwingYawPhase,
    OutSwingPitchPhase,
    OutFlags,
    OutStatus,
    OutputWords,
};

// NOTSA: the source trigonometric callees are scripted from the case so this
// probe compares the recovered arithmetic, not the trig implementation.
struct ScriptedTrig final : sadx::sonic_model::JiggleTrig {
    ScriptedTrig(float roll, float yaw, float pitch)
        : roll_cosine(roll), yaw_cosine(yaw), pitch_sine(pitch) {}
    float roll_cosine;
    float yaw_cosine;
    float pitch_sine;
    std::int32_t roll_angle = 0;
    std::int32_t yaw_angle = 0;
    std::int32_t pitch_angle = 0;
    unsigned cos_calls = 0;
    float cosine(std::int32_t angle) override {
        if (cos_calls++ == 0) {
            roll_angle = angle;
            return roll_cosine;
        }
        yaw_angle = angle;
        return yaw_cosine;
    }
    float sine(std::int32_t angle) override {
        pitch_angle = angle;
        return pitch_sine;
    }
};
} // namespace

extern "C" int sadx_native_sonic_jiggle(const std::uint32_t *input, std::uint32_t *output) {
    try {
        using namespace sadx;
        fidelity::Context arithmetic(static_cast<std::uint16_t>(input[ControlWord]));
        sonic_model::JiggleWorkState work{};
        work.roll_motion = float_at(input[RollMotion]);
        work.swing_motion = float_at(input[SwingMotion]);
        work.swing_pitch_phase = static_cast<std::int32_t>(input[SwingPitchPhase]);
        work.swing_yaw_phase = static_cast<std::int32_t>(input[SwingYawPhase]);
        work.roll_phase = static_cast<std::int32_t>(input[RollPhase]);
        ScriptedTrig trig{float_at(input[RollCosine]), float_at(input[YawCosine]),
                          float_at(input[PitchSine])};
        const auto result =
            sonic_model::advance_jiggle(work, float_at(input[VerticalSpeed]), trig, arithmetic);
        std::memset(output, 0, OutputWords * sizeof(std::uint32_t));
        output[OutRollAngle] = static_cast<std::uint32_t>(result.roll_cosine_angle);
        output[OutYawAngle] = static_cast<std::uint32_t>(result.yaw_cosine_angle);
        output[OutPitchAngle] = static_cast<std::uint32_t>(result.pitch_sine_angle);
        output[OutRotationX] = static_cast<std::uint32_t>(result.rotation.x);
        output[OutRotationY] = static_cast<std::uint32_t>(result.rotation.y);
        output[OutRotationZ] = static_cast<std::uint32_t>(result.rotation.z);
        output[OutRollMotion] = bits_of(work.roll_motion);
        output[OutSwingMotion] = bits_of(work.swing_motion);
        output[OutRollPhase] = static_cast<std::uint32_t>(work.roll_phase);
        output[OutSwingYawPhase] = static_cast<std::uint32_t>(work.swing_yaw_phase);
        output[OutSwingPitchPhase] = static_cast<std::uint32_t>(work.swing_pitch_phase);
        output[OutFlags] = arithmetic.exception_flags() & 0x3fU;
        output[OutStatus] = 1;
        return 1;
    } catch (...) {
        return 0;
    }
}
