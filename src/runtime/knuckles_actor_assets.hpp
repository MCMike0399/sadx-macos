#pragma once
#include "runtime/gamma_actor_assets.hpp"

#include <array>
#include <vector>

namespace sadx::native {
// NOTSA: Knuckles shares the imported declaration and recipe shapes with Gamma;
// its weld rows carry an additional vertex-pair array identity.
using KnucklesActionDeclaration = GammaActionDeclaration;
using KnucklesAnimationRecipe = GammaAnimationRecipe;
struct KnucklesJoinDeclaration {
    character_pack::ResourceId object = 0, source_object = 0, destination_object = 0;
    std::uint8_t vertex_count = 0;
    std::int8_t input_mode = 0;
    std::uint8_t source_depth = 0, destination_depth = 0;
    character_pack::ResourceId vertex_pairs = 0;
};
// NOTSA: one imported table, shared by the Knuckles preview actor.
struct KnucklesActorAssets {
    std::array<KnucklesActionDeclaration, 90> declarations{};
    std::array<KnucklesAnimationRecipe, 115> recipes{};
    std::shared_ptr<const animation::Table> animation_table;
    ActionHandle stand;
    std::array<KnucklesJoinDeclaration, 30> joins{};
    // Decoded pair arrays, parallel to joins; empty where the row has none.
    std::array<std::vector<std::uint16_t>, 30> join_pairs{};
    // KNUCKLES_OBJECTS rows 58..73 and KNUCKLES_MODELS rows 0..22, in table order.
    std::array<character_pack::ResourceId, 16> equipment_objects{};
    std::array<character_pack::ResourceId, 23> equipment_models{};
    // KNUCKLES_OBJECTS rows 51, 53 and 52, the direct-ahead sensor tree.
    std::array<character_pack::ResourceId, 3> direct_ahead_objects{};
    // KNUCKLES_OBJECTS rows 54..56 and KNUCKLES_MOTIONS[0], the shared
    // initialization-effect face work of Knuckles_ChildTaskA.
    std::array<character_pack::ResourceId, 3> effect_objects{};
    character_pack::ResourceId effect_motion = 0;
    // Knuckles_ChildTaskB: the two action roots it compares against
    // (KNUCKLES_OBJECTS rows 0 and 1), the two object rows it swaps (rows 49
    // and 50), and the three models the source model initializer binds
    // (KNUCKLES_MODELS rows 4, 5 then 6).
    std::array<character_pack::ResourceId, 2> child_b_source_objects{};
    std::array<character_pack::ResourceId, 2> child_b_objects{};
    std::array<character_pack::ResourceId, 3> child_b_models{};
    std::vector<collision_component::Info> collision_info;
};
} // namespace sadx::native
