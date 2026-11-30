#include "player/amy_child_trails.hpp"

namespace sadx::amy_trails {
namespace {
using fidelity::ExactFloat;

// NOTSA: FABS clears the sign bit; for the comparison-only use here an ordered
// negative value is negated and every other case, including unordered, keeps
// its register value. The source keeps one NaN source per case.
ExactFloat absolute(const ExactFloat &value) {
    return value.compare(0.0f) == X87Comparison::less ? -value : value;
}
} // namespace

// NOTSA: AmyChildTaskB point-region selector; the source owner is annotated in amy_selection_core.hpp.
ChildBRegion child_b_region(float x, float y, float z, fidelity::Context &arithmetic) {
    (void)x;
    // The source compares point.y with 0.2 first; only an ordered value at or
    // above the cutoff takes the full-angle matrix.
    const auto upper = ExactFloat(arithmetic, y).compare(0.2f);
    if (upper == X87Comparison::greater || upper == X87Comparison::equal)
        return ChildBRegion::full_angle;
    // The second region needs y strictly below -3.2 and |z| strictly above 1.7.
    const auto left = ExactFloat(arithmetic, y).compare(-3.2f);
    if (left != X87Comparison::less)
        return ChildBRegion::none;
    const auto depth =
        ExactFloat(arithmetic, fidelity::absolute_float(z)).compare(1.7f);
    if (depth != X87Comparison::greater)
        return ChildBRegion::none;
    return ChildBRegion::half_angle;
}

ChildBPivot child_b_pivot(ChildBRegion region) {
    switch (region) {
    case ChildBRegion::full_angle:
        return {1.0f, 3.0f};
    case ChildBRegion::half_angle:
        return {0.3f, 1.2f};
    default:
        return {};
    }
}

// NOTSA: AmyChildTaskB mode-one arithmetic; the source owner is annotated in amy_selection_core.hpp.
ChildBResult advance_child_b(ChildBState &state, const TrailSpeed &speed, ChildBTrig &trig,
                             fidelity::Context &arithmetic) {
    // The source loads and squares x, y, z in order, adds the x/y pair then z,
    // stores the sum to binary32 and takes njSqrt with its sign-preserving
    // negative branch.
    const ExactFloat x(arithmetic, speed.x);
    const ExactFloat y(arithmetic, speed.y);
    const ExactFloat z(arithmetic, speed.z);
    const auto squared_xy = x * x + y * y;
    const auto squared = squared_xy + z * z;
    const auto magnitude = ExactFloat::signed_square_root(arithmetic, squared.rounded());
    const auto two_magnitude = magnitude + magnitude;
    // The vertical-speed clamp compares |strength| with twice the speed
    // magnitude and, when below, replaces it with the magnitude capped at 6.
    const ExactFloat absolute_strength(arithmetic, fidelity::absolute_float(state.strength));
    if (absolute_strength.compare(two_magnitude) == X87Comparison::less) {
        state.strength = two_magnitude.compare(6.0f) == X87Comparison::greater
                             ? 6.0f
                             : two_magnitude.rounded();
    }
    // Dead zone: values at or beyond plus/minus 0.2 decay by 0.99; values inside
    // snap to zero. The source reloads the stored float for each comparison.
    const auto upper = ExactFloat(arithmetic, state.strength).compare(0.2f);
    bool decay = upper == X87Comparison::greater || upper == X87Comparison::equal;
    if (!decay) {
        const auto lower = ExactFloat(arithmetic, state.strength).compare(-0.2f);
        decay = lower == X87Comparison::less || lower == X87Comparison::equal;
        if (!decay)
            state.strength = 0.0f;
    }
    if (decay)
        state.strength =
            (ExactFloat(arithmetic, state.strength) * 0.99f).rounded();
    // The phase advances by trunc(|strength| * 512) plus the bias, clamped to
    // the limit and wrapped as a 32-bit integer.
    constexpr std::int32_t kPhaseBias = 0x800;
    constexpr std::int32_t kPhaseLimit = 0x800;
    const auto scaled = ExactFloat(arithmetic, state.strength) * 512.0f;
    const auto magnitude_scaled = scaled.is_negative() ? -scaled : scaled;
    auto increment =
        static_cast<std::int32_t>(magnitude_scaled.truncated_integer()) + kPhaseBias;
    if (increment > kPhaseLimit)
        increment = kPhaseLimit;
    state.phase = static_cast<std::int32_t>(static_cast<std::uint32_t>(state.phase) +
                                            static_cast<std::uint32_t>(increment));
    const auto cosine = trig.cosine(state.phase);
    auto angle = (ExactFloat(arithmetic, state.strength) * 0.2f) *
                 ExactFloat(arithmetic, cosine);
    angle = angle * 4096.0f;
    ChildBResult result;
    result.angle = static_cast<std::int32_t>(static_cast<std::uint32_t>(angle.truncated_integer()));
    result.strength = state.strength;
    result.phase = state.phase;
    return result;
}

// NOTSA: AmyChildTaskC per-vertex update; the source owner is annotated in amy_selection_core.hpp.
NinjaVector advance_child_c_point(const NinjaVector &destination, const ChildCPointInputs &inputs,
                                  fidelity::Context &arithmetic) {
    constexpr float kPlaneScale = 0.4300518f;
    constexpr float kDepthLift = -0.47f;
    constexpr float kHeightLimit = 0.376f;
    constexpr float kHeightOffset = 0.47f;
    constexpr float kMatchRadiusSquared = 1.75f;
    constexpr float kDirectionScale = 1.31f;
    constexpr float kSmoothing = 0.2f;
    constexpr float kDeadZone = 0.001f;
    // The source stores x*0.43 and z*0.43 to binary32 and reloads them.
    const float plane_x = (ExactFloat(arithmetic, inputs.source.x) * kPlaneScale).rounded();
    const float plane_z = (ExactFloat(arithmetic, inputs.source.z) * kPlaneScale).rounded();
    // local vector: speed + source, with the plane term removed, then sign-gated.
    float local_x = ((ExactFloat(arithmetic, inputs.speed.x) + inputs.source.x) - plane_x).rounded();
    float local_y =
        ((ExactFloat(arithmetic, inputs.source.y) - inputs.speed.y) - kDepthLift).rounded();
    float local_z = ((ExactFloat(arithmetic, inputs.speed.z) + inputs.source.z) - plane_z).rounded();
    if ((ExactFloat(arithmetic, local_x) * plane_x).compare(0.0f) == X87Comparison::less)
        local_x = 0.0f;
    if ((ExactFloat(arithmetic, local_z) * plane_z).compare(0.0f) == X87Comparison::less)
        local_z = 0.0f;
    if (ExactFloat(arithmetic, local_y).compare(kHeightLimit) == X87Comparison::greater)
        local_y = kHeightLimit;
    // The nearest-reference search target; each component is stored to binary32.
    const float target_x = (ExactFloat(arithmetic, local_x) + plane_x).rounded();
    const float target_y = (ExactFloat(arithmetic, local_y) - kHeightOffset).rounded();
    const float target_z = (ExactFloat(arithmetic, local_z) + plane_z).rounded();
    for (const auto &reference : inputs.references) {
        // The source stores the x and z differences to binary32 and squares the
        // z difference against the stored copy; the y difference stays in the
        // register for both squarings.
        const auto difference_x = ExactFloat(arithmetic, target_x) - reference.x;
        const float stored_x = difference_x.rounded();
        const auto difference_y = ExactFloat(arithmetic, target_y) - reference.y;
        const auto difference_z = ExactFloat(arithmetic, target_z) - reference.z;
        const float stored_z = difference_z.rounded();
        const auto squared_z = difference_z * stored_z;
        const auto squared_y = difference_y * difference_y;
        const auto squared_x = ExactFloat(arithmetic, stored_x) * stored_x;
        const auto squared = (squared_z + squared_y) + squared_x;
        if (squared.compare(kMatchRadiusSquared) != X87Comparison::less)
            continue;
        const auto absolute_y = absolute(difference_y);
        local_x = (ExactFloat(arithmetic, stored_x) + local_x).rounded();
        local_y = (absolute_y + local_y).rounded();
        local_z = (ExactFloat(arithmetic, stored_z) + local_z).rounded();
        break;
    }
    // The source takes njScalor's signed square root, then recomputes the
    // magnitude with a plain square root for the direction.
    const auto scalar = ExactFloat::vector_length_return(arithmetic, local_x, local_y, local_z);
    const bool scalar_zero =
        ExactFloat::retained(arithmetic, scalar).compare(0.0f) == X87Comparison::equal;
    float direction_x = 0.0f;
    float direction_y = 0.0f;
    auto direction_z = ExactFloat(arithmetic, 0.0f);
    if (scalar_zero) {
        // Both the z and y components are cleared and the x direction is +1.
        const auto previous = ExactFloat(arithmetic, 1.0f);
        direction_x = (ExactFloat(arithmetic, kDirectionScale) * previous).rounded();
        direction_y = (ExactFloat(arithmetic, 0.0f) * kDirectionScale).rounded();
        direction_z = ExactFloat(arithmetic, 0.0f) * kDirectionScale;
    } else {
        const auto squared_z = ExactFloat(arithmetic, local_z) * local_z;
        const auto squared_y = ExactFloat(arithmetic, local_y) * local_y;
        const auto squared_zy = squared_z + squared_y;
        const auto squared_x = ExactFloat(arithmetic, local_x) * local_x;
        const auto length = (squared_zy + squared_x).square_root();
        if (length.compare(0.0f) == X87Comparison::equal) {
            // The plain square root is zero even though njScalor was not: the
            // source keeps the x register at zero here.
            const auto previous = ExactFloat(arithmetic, 0.0f);
            direction_x = (ExactFloat(arithmetic, kDirectionScale) * previous).rounded();
            direction_y = (ExactFloat(arithmetic, 0.0f) * kDirectionScale).rounded();
            direction_z = ExactFloat(arithmetic, 0.0f) * kDirectionScale;
        } else {
            const auto inverse = ExactFloat(arithmetic, 1.0f) / length;
            const float stored_inverse = inverse.rounded();
            const float normalised_y =
                (ExactFloat(arithmetic, stored_inverse) * local_y).rounded();
            const float normalised_z =
                (ExactFloat(arithmetic, stored_inverse) * local_z).rounded();
            const auto previous = ExactFloat(arithmetic, stored_inverse) * local_x;
            direction_x = (ExactFloat(arithmetic, kDirectionScale) * previous).rounded();
            direction_y = (ExactFloat(arithmetic, normalised_y) * kDirectionScale).rounded();
            direction_z = ExactFloat(arithmetic, normalised_z) * kDirectionScale;
        }
    }
    // Each destination component moves a fifth of the way toward its target
    // unless the delta is inside the source's 0.001 dead zone.
    const auto x_delta = ((ExactFloat(arithmetic, direction_x) + plane_x) - destination.x) *
                         kSmoothing;
    const auto y_delta =
        ((ExactFloat(arithmetic, direction_y) - kHeightOffset) - destination.y) * kSmoothing;
    const auto z_delta = ((direction_z + plane_z) - destination.z) * kSmoothing;
    const auto step = [&arithmetic](const ExactFloat &delta, float destination_component) {
        if (absolute(delta).compare(kDeadZone) == X87Comparison::less)
            return (ExactFloat(arithmetic, 0.0f) + destination_component).rounded();
        return (delta + destination_component).rounded();
    };
    return {step(x_delta, destination.x), step(y_delta, destination.y),
            step(z_delta, destination.z)};
}
} // namespace sadx::amy_trails
