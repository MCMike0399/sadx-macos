#pragma once

#include "cpu/fidelity_float.hpp"
#include "engine/character_geometry.hpp"
#include "engine/character_pack.hpp"
#include "player/character_initialization_effect.hpp"
#include <cstddef>
#include <cstdint>

namespace sadx::face_morph {
// Blends `count` NJS_POINT3 vertices as (1 - amount) * old + amount * new. The
// imported vectors are raw binary32 words; each component follows the source's
// x87 order: amount * new, remaining * old, then one rounded add.
// FUNCTION: SONIC 0x4385b0 BigMorphVertices
void big_morph_vertices(const std::uint32_t *old_points, const std::uint32_t *new_points,
                        std::uint32_t *out_points, float amount, std::size_t count,
                        fidelity::Context &arithmetic);

// Pre-order walk over the morphed object tree. Each node consumes the next
// motion mdata part and, when that part has shape keys, blends the two key
// vertex arrays into the node's model points.
// FUNCTION: SONIC 0x4404d0 MorphFaceObjects
void morph_face_objects(character_pack::ResourceId root,
                        const character_initialization_effect::FaceWork &face,
                        std::int16_t &node_index,
                        const character_pack::ObjectState &objects,
                        character_pack::GeometryState &geometry,
                        const character_pack::CharacterPack &pack,
                        fidelity::Context &arithmetic);
} // namespace sadx::face_morph
