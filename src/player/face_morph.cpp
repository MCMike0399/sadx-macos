#include "player/face_morph.hpp"
#include <cstring>
#include <stdexcept>

namespace sadx::face_morph {
namespace {
constexpr std::size_t kComponents = 3;
// Imported MorphTracks rows: {shape keys, normal keys, shape count, normal count}.
constexpr std::size_t kRecordHeader = 4;
constexpr std::size_t kMorphTrackStride = 16;
// Imported MorphKeys rows: {keyframe, vertex array}.
constexpr std::size_t kMorphKeyStride = 8;
constexpr std::size_t kMorphKeyVector = 4;

float float_word(std::uint32_t word) {
    float value;
    std::memcpy(&value, &word, sizeof(value));
    return value;
}
std::uint32_t word_of(float value) {
    std::uint32_t word;
    std::memcpy(&word, &value, sizeof(word));
    return word;
}
std::uint32_t payload_word(const std::vector<std::uint8_t> &bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < sizeof(std::uint32_t))
        throw std::runtime_error("face morph record extent");
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
// NOTSA: the motion part at this pre-order node names its shape-key table.
character_pack::ResourceId node_keys(const character_pack::CharacterPack &pack,
                                     character_pack::ResourceId motion,
                                     std::int16_t node) {
    if (motion == 0)
        throw std::runtime_error("face morph motion");
    const auto value = pack.motion(motion);
    const auto &tracks = pack.record(value.tracks).payload;
    const auto count = payload_word(tracks, 0);
    if (node < 0 || static_cast<std::uint32_t>(node) >= count)
        throw std::runtime_error("face morph node");
    return payload_word(tracks, kRecordHeader + static_cast<std::size_t>(node) * kMorphTrackStride);
}
// NOTSA: one NJS_MKEY_P entry names its vertex array; a null entry is skipped.
character_pack::ResourceId key_vector(const character_pack::CharacterPack &pack,
                                      character_pack::ResourceId keys, std::uint8_t key) {
    const auto &bytes = pack.record(keys).payload;
    const auto count = payload_word(bytes, 0);
    if (key >= count)
        throw std::runtime_error("face morph key");
    return payload_word(bytes, kRecordHeader + static_cast<std::size_t>(key) * kMorphKeyStride +
                                   kMorphKeyVector);
}
} // namespace

void big_morph_vertices(const std::uint32_t *old_points, const std::uint32_t *new_points,
                        std::uint32_t *out_points, float amount, std::size_t count,
                        fidelity::Context &arithmetic) {
    // The source stores 1 - amount to binary32 once, then reloads it per vertex.
    const auto remaining = (fidelity::ExactFloat(arithmetic, 1.0f) - amount).rounded();
    for (std::size_t index = 0; index < count; ++index) {
        for (std::size_t component = 0; component < kComponents; ++component) {
            const auto offset = index * kComponents + component;
            const auto scaled_new =
                fidelity::ExactFloat(arithmetic, amount) * float_word(new_points[offset]);
            const auto scaled_old =
                fidelity::ExactFloat(arithmetic, remaining) * float_word(old_points[offset]);
            out_points[offset] = word_of((scaled_new + scaled_old).rounded());
        }
    }
}

void morph_face_objects(character_pack::ResourceId root,
                        const character_initialization_effect::FaceWork &face,
                        std::int16_t &node_index,
                        const character_pack::ObjectState &objects,
                        character_pack::GeometryState &geometry,
                        const character_pack::CharacterPack &pack,
                        fidelity::Context &arithmetic) {
    auto object = root;
    while (object) {
        const auto &node = objects.object(object);
        const auto keys = node_keys(pack, face.motion, node_index);
        if (keys) {
            const auto model = pack.model(node.model);
            if (model.points == 0)
                throw std::runtime_error("face morph model points");
            const auto old_vector = key_vector(pack, keys, face.last_face);
            const auto new_vector = key_vector(pack, keys, face.face);
            const auto &old_words = geometry.vector_words(old_vector);
            const auto &new_words = geometry.vector_words(new_vector);
            auto &out_words = geometry.vector_words(model.points);
            const auto count = static_cast<std::size_t>(model.vertex_count);
            if (old_words.size() < count * kComponents || new_words.size() < count * kComponents ||
                out_words.size() < count * kComponents)
                throw std::runtime_error("face morph vertex extent");
            big_morph_vertices(old_words.data(), new_words.data(), out_words.data(), face.frame,
                               count, arithmetic);
        }
        if (node.child) {
            ++node_index;
            morph_face_objects(node.child, face, node_index, objects, geometry, pack, arithmetic);
        }
        object = node.sibling;
        if (object)
            ++node_index;
    }
}
} // namespace sadx::face_morph
