#pragma once
#include "engine/collision_component.hpp"
#include "player/sonic_model.hpp"
#include <map>
#include <optional>

namespace sadx::native {
// NOTSA: pointer-free declarations from the existing sonic-actor metadata.
struct SonicJoinDeclaration {
    character_pack::ResourceId object = 0, source = 0, destination = 0;
    std::uint8_t count = 0;
    std::int8_t mode = 0;
    std::uint8_t source_depth = 0, destination_depth = 0;
    std::size_t pairs = 0;
};
struct SonicModelDeclarations {
    character_pack::ResourceId attach = 0, root = 0, join_target = 0;
    // SONIC_OBJECTS rows beyond the constructor three, keyed by table index.
    std::map<unsigned, character_pack::ResourceId> common_slots;
    std::array<character_pack::ResourceId, 3> direct_ahead{};
    // SONIC_OBJECTS slot 55, the aura transform root the direct-ahead task aims.
    character_pack::ResourceId action_model = 0;
    // SONIC_OBJECTS slots 45, 46 and 47: the player face work's sibling,
    // original and morphed-buffer objects.
    std::array<character_pack::ResourceId, 3> effect_objects{};
    // SONIC_MOTIONS slot 0: the vertex/normal shape motion the face buffer morphs with.
    character_pack::ResourceId effect_motion = 0;
    // SONIC_OBJECTS row 49, the same imported object as slot 46. Sonic_Jiggle_Main
    // swaps its model between SONIC_MODELS[8] (original) and SONIC_MODELS[9]
    // (deformed); Sonic_Jiggle_Delete restores the original.
    character_pack::ResourceId quill_object = 0;
    std::array<character_pack::ResourceId, 2> quill_models{};
    std::array<SonicJoinDeclaration, 8> metal_joins{};
    std::array<SonicJoinDeclaration, 37> joins{};
    std::vector<std::vector<std::uint16_t>> pairs;
    std::vector<collision_component::Info> collision;
};
// NOTSA: owns only source Sonic join/cache state. Objects, geometry, materials,
// parameters, animations and collision allocations retain their existing owners.
class SonicModelAssets {
  public:
    SonicModelAssets(const character_pack::CharacterPack &, SonicModelDeclarations);
    SonicModelAssets(const SonicModelAssets &) = delete;
    SonicModelAssets &operator=(const SonicModelAssets &) = delete;
    void bind_scene(character_pack::ObjectState &);
    character_pack::ObjectState &objects() const;
    sonic_model::State &state() { return state_; }
    character_pack::ResourceId attach() const { return declarations_.attach; }
    character_pack::ResourceId root() const { return declarations_.root; }
    character_pack::ResourceId join_target() const { return declarations_.join_target; }
    character_pack::ResourceId action_model() const { return declarations_.action_model; }
    character_pack::ResourceId effect_object(unsigned index) const {
        return declarations_.effect_objects.at(index);
    }
    character_pack::ResourceId effect_motion() const { return declarations_.effect_motion; }
    character_pack::ResourceId quill_object() const { return declarations_.quill_object; }
    character_pack::ResourceId quill_original_model() const {
        return declarations_.quill_models.at(0);
    }
    character_pack::ResourceId quill_deformed_model() const {
        return declarations_.quill_models.at(1);
    }
    // NOTSA: the source writes SONIC_OBJECTS row 49's model word directly.
    void set_quill_model(bool deformed);
    std::optional<character_pack::ResourceId> common_slot(unsigned index) const {
        const auto found = declarations_.common_slots.find(index);
        if (found == declarations_.common_slots.end())
            return std::nullopt;
        return found->second;
    }
    const std::vector<collision_component::Info> &collision() const {
        return declarations_.collision;
    }

  private:
    friend struct SonicModelProbeAccess; // NOTSA: read canonical pair storage in isolated judges.
    SonicModelDeclarations declarations_;
    sonic_model::State state_;
    character_pack::ObjectState *objects_ = nullptr;
};
} // namespace sadx::native
