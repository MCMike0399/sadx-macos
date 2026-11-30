#pragma once
#include "cpu/fidelity_float.hpp"
#include "math/ninja_math.hpp"

#include <cstddef>
#include <cstdint>

namespace sadx::model_morph {
// NOTSA: a borrowed, pointer-typed view of one imported model's mutable arrays.
// Points and normals are binary32 words in the same layout the renderer reads;
// each meshset's face normals hold one NJS_VECTOR per primitive.
struct MeshView {
    std::uint16_t topology;        // NJS_MESHSET_SADX.type_matId >> 14
    std::uint32_t primitive_count; // NJS_MESHSET_SADX.nbMesh
    const std::int16_t *indices;   // NJS_MESHSET_SADX.meshes words
    std::size_t index_count;
    std::uint32_t *face_normals;   // NJS_MESHSET_SADX.normals, 3 words per primitive
    std::size_t face_normal_count; // primitives whose normal can be written
};
struct ModelView {
    std::uint32_t *points;         // 3 words per vertex
    std::uint32_t *vertex_normals; // 3 words per vertex
    std::uint32_t vertex_count;
    MeshView *meshsets;
    std::uint32_t meshset_count;
};

// FUNCTION: SONIC 0x4387b0 MorphPoints_
void morph_points_(const ModelView &a, const ModelView &b, const ModelView &destination,
                   float factor, NinjaMath &math, fidelity::Context &context);
// FUNCTION: SONIC 0x4389d0 FUN_004389d0
void refresh_morphed_model(const ModelView &model, fidelity::Context &context);
// FUNCTION: SONIC 0x4390f0 CalculateVertexNormals
void calculate_vertex_normals(const ModelView &model, fidelity::Context &context);
// FUNCTION: SONIC 0x439f20 MorphPoints
void morph_points(const ModelView &a, const ModelView &b, const ModelView &destination,
                  float factor, NinjaMath &math, fidelity::Context &context);
// FUNCTION: SONIC 0x45ad40 FUN_0045ad40
void deform_tail_vertices(const ModelView &destination, const ModelView &source,
                          std::int32_t frame, float weight, NinjaMath &math, fidelity::Context &context);

// NOTSA: the two fade-driven MILES_OBJECTS rows' mutable angle and scale words.
struct FadeObjects {
    std::int32_t &first_rotation, &second_rotation;
    float &first_scale_x, &first_scale_y, &first_scale_z;
    float &second_scale_x, &second_scale_y, &second_scale_z;
};
struct FadeState {
    FadeObjects objects;
    float display_current;      // playerwk free work +0x98
    bool backward;              // taskwk timer byte at +0x0d is 0xff
    std::int32_t logic_increment; // source frame delta
};
// FUNCTION: SONIC 0x45ac40 FUN_0045ac40
void display_fade(const FadeState &state, fidelity::Context &context);
} // namespace sadx::model_morph
