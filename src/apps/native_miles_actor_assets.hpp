#pragma once
#include "apps/native_gamma_actor_assets.hpp"
#include "runtime/miles_actor_assets.hpp"

namespace sadx::native::app {
namespace {
// NOTSA: decode one imported Miles weld declaration without expanding buffers.
inline MilesJoinDeclaration miles_join(NSDictionary *row, const character_pack::CharacterPack &pack) {
    MilesJoinDeclaration result{};
    const auto identity = [&pack](id value, const char *label) {
        const auto id =
            static_cast<character_pack::ResourceId>(integer(value, 0, pack.record_count(), label));
        if (id)
            (void)pack.object(id);
        return id;
    };
    result.object = identity(row[@"object"], "Miles weld object");
    result.source_object = identity(row[@"source_object"], "Miles weld source object");
    result.destination_object =
        identity(row[@"destination_object"], "Miles weld destination object");
    result.vertex_count =
        static_cast<std::uint8_t>(integer(row[@"vertex_count"], 0, 255, "Miles weld vertices"));
    result.input_mode =
        static_cast<std::int8_t>(integer(row[@"input_mode"], -128, 127, "Miles weld mode"));
    result.source_depth = static_cast<std::uint8_t>(
        integer(row[@"source_node"], 0, 255, "Miles weld source depth"));
    result.destination_depth = static_cast<std::uint8_t>(
        integer(row[@"destination_node"], 0, 255, "Miles weld destination depth"));
    result.vertex_pairs = static_cast<character_pack::ResourceId>(
        integer(row[@"vertex_pairs"], 0, pack.record_count(), "Miles weld pairs"));
    return result;
}
} // namespace

// NOTSA: complete source recipe metadata binds to the SAME validated CharacterPack.
inline MilesActorAssets load_miles_actor_assets(const std::filesystem::path &directory,
                                                const character_pack::CharacterPack &pack) {
    const auto metadata = read_metadata(directory / "characters/miles-actor.json");
    if (string(metadata[@"pack_schema"], "Miles pack schema") != "SDXACT03")
        throw std::runtime_error("invalid Miles pack schema");
    (void)integer(metadata[@"character"], 2, 2, "Miles character");
    (void)integer(metadata[@"texture_character"], 2, 2, "Miles texture character");
    const auto stand_declaration =
        integer(metadata[@"initial_animation_export_index"], 0, 113, "Miles Stand export");
    MilesActorAssets result{};
    const auto declarations = array(metadata[@"declarations"], 114, "Miles declarations");
    for (std::size_t index = 0; index < result.declarations.size(); ++index) {
        const auto row = dictionary(declarations[index], "Miles declaration");
        (void)integer(row[@"index"], index, index, "Miles declaration index");
        result.declarations[index] = gamma_declaration(row, pack);
    }
    auto table = std::make_shared<animation::Table>();
    const auto recipes = array(metadata[@"recipes"], 136, "Miles recipes");
    for (std::size_t index = 0; index < result.recipes.size(); ++index) {
        const auto row = dictionary(recipes[index], "Miles recipe");
        (void)integer(row[@"row"], index, index, "Miles recipe row");
        auto &recipe = result.recipes[index];
        recipe.resource = gamma_declaration(row, pack);
        recipe.object_count = static_cast<std::uint8_t>(
            integer(row[@"object_count"], 0, 255, "Miles object count"));
        recipe.mode = static_cast<std::int8_t>(integer(row[@"mode"], -128, 127, "Miles motion mode"));
        recipe.next = static_cast<std::uint16_t>(integer(row[@"next"], 0, 135, "Miles next motion"));
        recipe.transition = actor_scalar(actor_word(row[@"transition_bits"]));
        recipe.speed = actor_scalar(actor_word(row[@"speed_bits"]));
        if (index == 89) {
            if (string(row[@"declaration"], "constructed Miles action") != "constructed")
                throw std::runtime_error("Miles constructed recipe identity changed");
        } else if (recipe.resource.status == ActorResourceStatus::KnownNull) {
            if (string(row[@"declaration"], "known-null Miles declaration") != "known_null")
                throw std::runtime_error("Miles known-null recipe identity changed");
        } else {
            const auto declaration = integer(row[@"declaration"], 0, 113, "Miles recipe declaration");
            const auto &resource = result.declarations[declaration];
            if (recipe.resource.status != resource.status ||
                recipe.resource.action.identity != resource.action.identity ||
                recipe.resource.boundary != resource.boundary)
                throw std::runtime_error("Miles recipe declaration mismatch");
            if (index == 0 && declaration != stand_declaration)
                throw std::runtime_error("Miles request zero does not use the exported Stand");
        }
        animation::Record record{};
        record.action.status = recipe.resource.status;
        record.action.identity = recipe.resource.action.identity;
        record.action.unavailable_reason = recipe.resource.boundary;
        record.object_count = recipe.object_count;
        record.mode = static_cast<animation::Mode>(recipe.mode);
        record.next = recipe.next;
        record.transition_step = recipe.transition;
        record.frame_step = recipe.speed;
        table->records.emplace(static_cast<std::uint16_t>(index), record);
    }
    result.stand.identity =
        integer(metadata[@"initial_animation_action"], 1, pack.record_count(), "Miles Stand action");
    if (result.stand.identity != result.declarations[stand_declaration].action.identity)
        throw std::runtime_error("Miles Stand declaration mismatch");
    if (result.recipes[0].resource.action.identity != result.stand.identity)
        throw std::runtime_error("Miles request zero does not use Stand");
    // Derive the reached motion identity from the same pack the actor binds.
    const auto stand = pack.resolve(result.stand);
    const auto motion = pack.motion(stand.motion);
    if (motion.part_count != result.recipes[0].object_count)
        throw std::runtime_error("Miles Stand motion part count differs from request zero");
    result.animation_table = std::move(table);
    const auto joins = array(metadata[@"joins"], 30, "Miles weld declarations");
    for (std::size_t index = 0; index < result.joins.size(); ++index) {
        result.joins[index] = miles_join(dictionary(joins[index], "Miles weld declaration"), pack);
        const auto pairs = result.joins[index].vertex_pairs;
        if (!pairs)
            continue;
        const auto &record = pack.record(pairs);
        if (record.kind != character_pack::ResourceKind::Indices)
            throw std::runtime_error("Miles weld pair array kind mismatch");
        constexpr std::size_t kArrayHeaderBytes = 4, kIndexBytes = 2;
        const auto &bytes = record.payload;
        for (std::size_t offset = kArrayHeaderBytes; offset + kIndexBytes <= bytes.size();
             offset += kIndexBytes) {
            std::uint16_t value = 0;
            std::memcpy(&value, bytes.data() + offset, sizeof(value));
            result.join_pairs[index].push_back(value);
        }
    }
    constexpr std::array<unsigned, 6> kTailObjectRows = {28, 31, 48, 51, 62, 63};
    constexpr std::array<unsigned, 8> kSiblingObjectRows = {32, 34, 52, 54, 60, 61, 64, 65};
    constexpr std::array<unsigned, 3> kTailModelRows = {0, 1, 14};
    const auto tail_objects = array(metadata[@"tail_objects"], 6, "Miles tail objects");
    for (std::size_t index = 0; index < result.tail_objects.size(); ++index) {
        const auto row = dictionary(tail_objects[index], "Miles tail object");
        (void)integer(row[@"index"], kTailObjectRows[index], kTailObjectRows[index],
                      "Miles tail object row");
        const auto object = static_cast<character_pack::ResourceId>(
            integer(row[@"object"], 1, pack.record_count(), "Miles tail object identity"));
        (void)pack.object(object);
        result.tail_objects[index] = object;
    }
    const auto sibling_objects = array(metadata[@"sibling_objects"], 8, "Miles sibling objects");
    for (std::size_t index = 0; index < result.sibling_objects.size(); ++index) {
        const auto row = dictionary(sibling_objects[index], "Miles sibling object");
        (void)integer(row[@"index"], kSiblingObjectRows[index], kSiblingObjectRows[index],
                      "Miles sibling object row");
        const auto object = static_cast<character_pack::ResourceId>(
            integer(row[@"object"], 1, pack.record_count(), "Miles sibling object identity"));
        (void)pack.object(object);
        result.sibling_objects[index] = object;
    }
    const auto tail_models = array(metadata[@"tail_models"], 3, "Miles tail models");
    for (std::size_t index = 0; index < result.tail_models.size(); ++index) {
        const auto row = dictionary(tail_models[index], "Miles tail model");
        (void)integer(row[@"index"], kTailModelRows[index], kTailModelRows[index],
                      "Miles tail model row");
        const auto model = static_cast<character_pack::ResourceId>(
            integer(row[@"model"], 1, pack.record_count(), "Miles tail model identity"));
        (void)pack.model(model);
        result.tail_models[index] = model;
    }
    constexpr std::array<unsigned, 2> kInterpolationObjectRows = {14, 15};
    const auto interpolation_objects =
        array(metadata[@"interpolation_objects"], 2, "Miles interpolation objects");
    for (std::size_t index = 0; index < result.interpolation_objects.size(); ++index) {
        const auto row = dictionary(interpolation_objects[index], "Miles interpolation object");
        (void)integer(row[@"index"], kInterpolationObjectRows[index],
                      kInterpolationObjectRows[index], "Miles interpolation object row");
        const auto object = static_cast<character_pack::ResourceId>(
            integer(row[@"object"], 1, pack.record_count(), "Miles interpolation object identity"));
        (void)pack.object(object);
        result.interpolation_objects[index] = object;
    }
    const auto load_object_rows = [&](NSString *key, std::size_t count, const unsigned *rows,
                                      auto &target, const char *label) {
        const auto values = array(metadata[key], count, label);
        for (std::size_t index = 0; index < target.size(); ++index) {
            const auto row = dictionary(values[index], label);
            (void)integer(row[@"index"], rows[index], rows[index], label);
            const auto object = static_cast<character_pack::ResourceId>(
                integer(row[@"object"], 1, pack.record_count(), label));
            (void)pack.object(object);
            target[index] = object;
        }
    };
    constexpr std::array<unsigned, 2> kFadeObjectRows = {12, 13};
    load_object_rows(@"fade_objects", 2, kFadeObjectRows.data(), result.fade_objects,
                     "Miles fade object");
    constexpr std::array<unsigned, 2> kFadeBranchObjectRows = {16, 17};
    load_object_rows(@"fade_branch_objects", 2, kFadeBranchObjectRows.data(),
                     result.fade_branch_objects, "Miles fade-branch object");
    constexpr std::array<unsigned, 7> kMorphModelRows = {7, 8, 9, 10, 11, 12, 13};
    const auto morph_models = array(metadata[@"morph_models"], 7, "Miles morph models");
    for (std::size_t index = 0; index < result.morph_models.size(); ++index) {
        const auto row = dictionary(morph_models[index], "Miles morph model");
        (void)integer(row[@"index"], kMorphModelRows[index], kMorphModelRows[index],
                      "Miles morph model row");
        const auto model = static_cast<character_pack::ResourceId>(
            integer(row[@"model"], 1, pack.record_count(), "Miles morph model identity"));
        (void)pack.model(model);
        result.morph_models[index] = model;
    }
    const auto load_direct_ahead = [&](NSArray *rows, auto &target, const char *label) {
    const auto load_objects = [&](NSArray *rows, auto &target, const char *label) {
        for (std::size_t index = 0; index < target.size(); ++index) {
            const auto object = static_cast<character_pack::ResourceId>(
                integer(rows[index], 1, pack.record_count(), label));
            (void)pack.object(object);
            target[index] = object;
        }
    };
    load_objects(array(metadata[@"direct_ahead_objects"], 3, "Miles direct-ahead objects"),
                 result.direct_ahead_objects, "Miles direct-ahead object identity");
    load_objects(
        array(metadata[@"direct_ahead_objects_b"], 3, "Miles second direct-ahead objects"),
        result.direct_ahead_objects_b, "Miles second direct-ahead object identity");
    // The initialization effect stores MILES_OBJECTS row 70 and MILES_MOTIONS[0]
    // in its face work and selects the 66/67 or 68/69 sibling pair each tick.
    constexpr std::array<unsigned, 5> kEffectObjectRows = {66, 67, 68, 69, 70};
    const auto effect_objects = array(metadata[@"effect_objects"], 5, "Miles effect objects");
    NSMutableArray *effect_identities = [NSMutableArray arrayWithCapacity:5];
    for (std::size_t index = 0; index < result.effect_objects.size(); ++index) {
        const auto row = dictionary(effect_objects[index], "Miles effect object");
        (void)integer(row[@"index"], kEffectObjectRows[index], kEffectObjectRows[index],
                      "Miles effect object row");
        [effect_identities addObject:row[@"object"]];
    }
    load_objects(effect_identities, result.effect_objects, "Miles effect object identity");
    const auto effect_motions = array(metadata[@"effect_motions"], 1, "Miles effect motions");
    {
        const auto row = dictionary(effect_motions[0], "Miles effect motion");
        (void)integer(row[@"index"], 0, 0, "Miles effect motion row");
        const auto motion = static_cast<character_pack::ResourceId>(
            integer(row[@"motion"], 1, pack.record_count(), "Miles effect motion identity"));
        if (pack.record(motion).kind != character_pack::ResourceKind::Motion)
            throw std::runtime_error("Miles effect motion kind mismatch");
        const auto resource = pack.motion(motion);
        if (resource.channels != 48 || resource.part_count == 0)
            throw std::runtime_error("Miles effect motion shape layout differs");
        result.effect_motion = motion;
    }
    constexpr std::array<unsigned, 2> kJiggleObjectRows = {4, 5};
    const auto jiggle_objects = array(metadata[@"jiggle_objects"], 2, "Miles jiggle objects");
    NSMutableArray *jiggle_identities = [NSMutableArray arrayWithCapacity:2];
    for (std::size_t index = 0; index < result.jiggle_objects.size(); ++index) {
        const auto row = dictionary(jiggle_objects[index], "Miles jiggle object");
        (void)integer(row[@"index"], kJiggleObjectRows[index], kJiggleObjectRows[index],
                      "Miles jiggle object row");
        [jiggle_identities addObject:row[@"object"]];
    }
    load_objects(jiggle_identities, result.jiggle_objects, "Miles jiggle object identity");
    constexpr std::array<unsigned, 3> kJiggleModelRows = {2, 3, 4};
    const auto jiggle_models = array(metadata[@"jiggle_models"], 3, "Miles jiggle models");
    for (std::size_t index = 0; index < result.jiggle_models.size(); ++index) {
        const auto row = dictionary(jiggle_models[index], "Miles jiggle model");
        (void)integer(row[@"index"], kJiggleModelRows[index], kJiggleModelRows[index],
                      "Miles jiggle model row");
        const auto model = static_cast<character_pack::ResourceId>(
            integer(row[@"model"], 1, pack.record_count(), "Miles jiggle model identity"));
        (void)pack.model(model);
        result.jiggle_models[index] = model;
    }
    constexpr std::array<unsigned, 2> kJiggleSourceRows = {0, 1};
    const auto jiggle_source_objects =
        array(metadata[@"jiggle_source_objects"], 2, "Miles jiggle source objects");
    NSMutableArray *jiggle_source_identities = [NSMutableArray arrayWithCapacity:2];
    for (std::size_t index = 0; index < jiggle_source_objects.count; ++index) {
        const auto row = dictionary(jiggle_source_objects[index], "Miles jiggle source object");
        (void)integer(row[@"index"], kJiggleSourceRows[index], kJiggleSourceRows[index],
                      "Miles jiggle source object row");
        [jiggle_source_identities addObject:row[@"object"]];
    }
    load_objects(jiggle_source_identities, result.jiggle_source_objects,
                 "Miles jiggle source object identity");
    const auto collision = array(metadata[@"collision_words"], 60, "Miles collision records");
    std::array<std::uint32_t, 60> collision_words{};
    for (std::size_t index = 0; index < collision_words.size(); ++index)
        collision_words[index] = static_cast<std::uint32_t>(
            integer(collision[index], 0, UINT32_MAX, "Miles collision word"));
    result.collision_info = gamma_collision_info(collision_words);
    return result;
}
} // namespace sadx::native::app
