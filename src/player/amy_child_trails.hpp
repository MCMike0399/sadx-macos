#pragma once
#include "cpu/fidelity_float.hpp"
#include "math/ninja_math.hpp"

#include <array>
#include <cstdint>

namespace sadx::amy_trails {
// NOTSA: the two mesh-trail children read the player's speed through two
// different source owners: ChildTaskB borrows playermwp +0x04, ChildTaskC
// borrows playerwk spd +0x38. The value shape is shared; the owner is not.
struct TrailSpeed {
    float x = 0;
    float y = 0;
    float z = 0;
};

// NOTSA: njCos is the source phase callee; the caller supplies the live trig owner.
struct ChildBTrig {
    virtual ~ChildBTrig() = default;
    virtual float cosine(std::int32_t angle) = 0;
};

// NOTSA: AmyChildTaskB's created-child work holds only two live fields: the
// spring strength at +0x08 and the accumulated phase at +0x30. The rest of the
// source block is unrelated allocator padding and is not modelled.
struct ChildBState {
    float strength = 0;     // child work +0x08
    std::int32_t phase = 0; // child work +0x30
};

struct ChildBResult {
    std::int32_t angle = 0;
    float strength = 0;
    std::int32_t phase = 0;
};

// NOTSA: the source selects the full-angle matrix for points at or above
// y 0.2, the half-angle matrix for points below y -3.2 with |z| above 1.7, and
// leaves every other point untouched.
enum class ChildBRegion { none, full_angle, half_angle };
ChildBRegion child_b_region(float x, float y, float z, fidelity::Context &);
// NOTSA: the rotation centre the source shifts each point by before the Ninja
// vector transform: full (1.0, 3.0), half (0.3, 1.2), none (0, 0).
struct ChildBPivot {
    float x = 0;
    float y = 0;
};
ChildBPivot child_b_pivot(ChildBRegion);

// NOTSA: AmyChildTaskB's arithmetic core: speed-length clamp, dead zone,
// damping, phase advance and the tail rotation angle.
ChildBResult advance_child_b(ChildBState &, const TrailSpeed &, ChildBTrig &,
                             fidelity::Context &);

// NOTSA: AmyChildTaskC steers one destination vertex toward a target built from
// the source vertex, the player speed and the four nearest reference node
// positions (source order 61, 51, 62, 52).
struct ChildCPointInputs {
    NinjaVector source{};
    NinjaVector speed{};
    std::array<NinjaVector, 4> references{};
};
NinjaVector advance_child_c_point(const NinjaVector &destination, const ChildCPointInputs &,
                                  fidelity::Context &);
} // namespace sadx::amy_trails
