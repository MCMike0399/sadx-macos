#pragma once
#include "runtime/gamma_actor_assets.hpp"

#include <array>
#include <vector>

namespace sadx::native {
// NOTSA: Big shares the imported declaration and recipe shapes with Gamma;
// only the weld rows carry an additional vertex-pair array identity.
using BigActionDeclaration = GammaActionDeclaration;
using BigAnimationRecipe = GammaAnimationRecipe;
struct BigJoinDeclaration {
    character_pack::ResourceId object = 0, source_object = 0, destination_object = 0;
    std::uint8_t vertex_count = 0;
    std::int8_t input_mode = 0;
    std::uint8_t source_depth = 0, destination_depth = 0;
    character_pack::ResourceId vertex_pairs = 0;
};
// NOTSA: one imported table, shared by the Big preview actor.
struct BigActorAssets {
    std::array<BigActionDeclaration, 90> declarations{};
    std::array<BigAnimationRecipe, 105> recipes{};
    std::shared_ptr<const animation::Table> animation_table;
    ActionHandle stand;
    std::array<BigJoinDeclaration, 17> joins{};
    // Decoded pair arrays, parallel to joins; empty where the row has none.
    std::array<std::vector<std::uint16_t>, 17> join_pairs{};
    // BIG_OBJECTS rows 31..36 and BIG_MODELS rows 2..3, in table order.
    std::array<character_pack::ResourceId, 6> equipment_objects{};
    std::array<character_pack::ResourceId, 2> equipment_models{};
    // BIG_OBJECTS rows 22, 23 and 24: the direct-ahead sensor objects.
    std::array<character_pack::ResourceId, 3> direct_ahead_objects{};
    // BIG_OBJECTS rows 26, 27 and 28: the initialization-effect face objects.
    std::array<character_pack::ResourceId, 3> effect_objects{};
    // BIG_MOTIONS slot 0: the shape motion the face buffer morphs with.
    character_pack::ResourceId effect_motion = 0;
    // BIG_OBJECTS row 27: the object child B re-models while the player exists.
    std::array<character_pack::ResourceId, 1> swap_objects{};
    // BIG_MODELS rows 0 and 1, in table order: restored/swapped models.
    std::array<character_pack::ResourceId, 2> swap_models{};
    std::vector<collision_component::Info> collision_info;
};
} // namespace sadx::native
