#pragma once

#include <cstdint>

namespace sadx::gamma_selection {
// MD_E102 mode ids, from the mod loader's New.h names. GammaMain and
// GammaProcessAction both dispatch on this byte; one owner keeps them in sync.
enum class Mode : std::uint8_t {
    Initialize = 0, // MD_E102_INIT
    Stand = 1, // MD_E102_STND
    Walk = 2, // MD_E102_WALK
    Slide = 13, // MD_E102_SLID
    Plon = 14, // MD_E102_PLON
    GroundRun = 31, // MD_E102_GRUN
    WaterRun = 33, // MD_E102_WRUN
    WallJump = 35, // MD_E102_WJMP
    WallJumpHolding = 36, // MD_E102_WJPH
    GroundStopHolding = 40, // MD_E102_GHST
    Kill = 51, // MD_E102_KILL
    Cart = 53, // MD_E102_CART
    CandyStart = 55, // MD_E102_CNADE_START
    PetLoop = 56, // MD_E102_CNADE_LOOP
    Edit = 60 // MD_E102_EDIT
};
} // namespace sadx::gamma_selection
