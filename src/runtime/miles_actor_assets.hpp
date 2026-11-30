#pragma once
#include "runtime/gamma_actor_assets.hpp"

#include <array>
#include <vector>

namespace sadx::native {
// NOTSA: Miles shares the imported declaration and recipe shapes with Gamma;
// only the weld rows carry an additional vertex-pair array identity.
using MilesActionDeclaration = GammaActionDeclaration;
using MilesAnimationRecipe = GammaAnimationRecipe;
struct MilesJoinDeclaration {
    character_pack::ResourceId object = 0, source_object = 0, destination_object = 0;
    std::uint8_t vertex_count = 0;
    std::int8_t input_mode = 0;
    std::uint8_t source_depth = 0, destination_depth = 0;
    character_pack::ResourceId vertex_pairs = 0;
};
// NOTSA: one imported table, shared by the Miles preview actor.
struct MilesActorAssets {
    std::array<MilesActionDeclaration, 114> declarations{};
    std::array<MilesAnimationRecipe, 136> recipes{};
    std::shared_ptr<const animation::Table> animation_table;
    ActionHandle stand;
    std::array<MilesJoinDeclaration, 30> joins{};
    // Decoded pair arrays, parallel to joins; empty where the row has none.
    std::array<std::vector<std::uint16_t>, 30> join_pairs{};
    // MILES_OBJECTS rows 28/31/48/51 receive sibling identities; rows 62/63
    // receive a model identity. The tail rewrites weld rows 8/9/20/21.
    std::array<character_pack::ResourceId, 6> tail_objects{};
    std::array<character_pack::ResourceId, 8> sibling_objects{};
    std::array<character_pack::ResourceId, 3> tail_models{};
    // MilesDisplay's tails interpolation rotates MILES_OBJECTS rows 14/15.
    std::array<character_pack::ResourceId, 2> interpolation_objects{};
    // The fade tail rewrites the model word of MILES_OBJECTS rows 12/13 and the
    // fade-driven branch rotates rows 16/17.
    std::array<character_pack::ResourceId, 2> fade_objects{};
    std::array<character_pack::ResourceId, 2> fade_branch_objects{};
    // The fade tail morphs MILES_MODELS rows 7..13.
    std::array<character_pack::ResourceId, 7> morph_models{};
    // MilesInitializationEffect: rows 66..70 and MILES_MOTIONS[0]. The installer
    // stores row 70 and the motion; each tick selects the 66/67 or 68/69 pair.
    std::array<character_pack::ResourceId, 5> effect_objects{};
    character_pack::ResourceId effect_motion = 0;
    // Tails_Jiggle_Main: rows 4/5 draw the deformed model 4 and the destructor
    // restores models 2 and 3; source vertices come from model 2 or 3 according
    // to the requested action's object row 0 or 1.
    std::array<character_pack::ResourceId, 2> jiggle_objects{};
    std::array<character_pack::ResourceId, 3> jiggle_models{};
    std::array<character_pack::ResourceId, 2> jiggle_source_objects{};
    // MILES_OBJECTS rows 6/9/8 and 7/10/11, the two auxiliary sensor trees.
    std::array<character_pack::ResourceId, 3> direct_ahead_objects{};
    std::array<character_pack::ResourceId, 3> direct_ahead_objects_b{};
    std::vector<collision_component::Info> collision_info;
};
} // namespace sadx::native
