#pragma once

#include "engine/character_pack.hpp"
#include "game/regular_textures.hpp"
#include "player/character_shadow.hpp"

#include <optional>

namespace sadx::native {
class Display;
struct ModelDrawEnvironment;

// NOTSA: the native DrawCharacterShadow body shared by the player bindings. The
// caller owns the shadow record and the task body; this borrows the live
// renderer, the common texture list, the scene objects and the imported blob.
struct CharacterShadowDraw {
    Display &rendering;
    const regular_textures::State *texture_state;
    character_pack::ObjectState &objects;
    const ModelDrawEnvironment *environment;
    std::optional<character_pack::ResourceId> shadow_object;
};

// FUNCTION: SONIC 0x49f0b0 DrawCharacterShadow
void draw_character_shadow(const CharacterShadowDraw &, const character_shadow::Body &,
                           character_shadow::ShadowWork &);
} // namespace sadx::native
