#include "engine/model_morph.hpp"

#include "cpu/fidelity_float.hpp"

#include <cstring>
#include <stdexcept>

namespace sadx::model_morph {
namespace {
constexpr std::size_t kComponents = 3;
constexpr std::size_t kFaceNormalWords = kComponents;
// Source cap/index and angle words named so the readability metric can follow them.
constexpr std::uint16_t kCapIndexMask = 0x3fff;
constexpr std::uint16_t kWindingBit = 0x8000;
constexpr std::int32_t kFrameWrap = 0x8000;
constexpr std::int32_t kHalfTurn = 0x4000;
constexpr std::int32_t kFullTurn = 0x10000;
constexpr std::uint32_t kAngleStepFast = 0x1000;
constexpr std::uint32_t kAngleStepSlow = 0x800;
constexpr std::uint32_t kFirstAngleMask = 0xfc00;
constexpr std::uint32_t kSecondAngleMask = 0xf800;

float number(std::uint32_t word) {
    float value;
    std::memcpy(&value, &word, sizeof(value));
    return value;
}
std::uint32_t bits(float value) {
    std::uint32_t word;
    std::memcpy(&word, &value, sizeof(word));
    return word;
}
float component(const std::uint32_t *words, std::size_t index) { return number(words[index]); }
void store(std::uint32_t *words, std::size_t index, float value) { words[index] = bits(value); }

// NOTSA: the source stores fsqrt's 24-bit result and the reciprocal to binary32.
float square_root(fidelity::Context &context, float value) {
    return fidelity::ExactFloat(context, value).square_root().rounded();
}
float reciprocal(fidelity::Context &context, float value) {
    return (fidelity::ExactFloat(context, 1.0f) / value).rounded();
}

// NOTSA: fcomp against zero takes the all-zero branch only for an exact zero;
// a NaN compares unordered and follows the normal divide path.
void normalize(fidelity::Context &context, float &x, float &y, float &z) {
    const float length = square_root(context, z * z + y * y + x * x);
    if (length == 0.0f) {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        return;
    }
    const float scale = reciprocal(context, length);
    x *= scale;
    y *= scale;
    z *= scale;
}

std::int32_t truncate(fidelity::Context &context, float value) {
    return static_cast<std::int32_t>(fidelity::ExactFloat(context, value).truncated_integer());
}

// NOTSA: one primitive's face normal. Edges are normalized before the cross
// product and the cross is normalized again, matching the source instructions.
void face_normal(const std::uint32_t *points, std::int16_t i0, std::int16_t i1,
                 std::int16_t i2, bool flip, std::uint32_t *destination, fidelity::Context &context) {
    const auto p0 = static_cast<std::size_t>(static_cast<std::uint16_t>(i0)) * kComponents;
    const auto p1 = static_cast<std::size_t>(static_cast<std::uint16_t>(i1)) * kComponents;
    const auto p2 = static_cast<std::size_t>(static_cast<std::uint16_t>(i2)) * kComponents;
    float e1x = component(points, p1) - component(points, p0);
    float e1y = component(points, p1 + 1) - component(points, p0 + 1);
    float e1z = component(points, p1 + 2) - component(points, p0 + 2);
    float e2x = component(points, p2) - component(points, p0);
    float e2y = component(points, p2 + 1) - component(points, p0 + 1);
    float e2z = component(points, p2 + 2) - component(points, p0 + 2);
    normalize(context, e1x, e1y, e1z);
    normalize(context, e2x, e2y, e2z);
    float nx = e1y * e2z - e1z * e2y;
    float ny = e1z * e2x - e2z * e1x;
    float nz = e1x * e2y - e2x * e1y;
    if (flip) {
        nx = -nx;
        ny = -ny;
        nz = -nz;
    }
    // The cross length squares Z, then Y, then X, matching the source order.
    const float cross_length = square_root(context, nx * nx + ny * ny + nz * nz);
    if (cross_length == 0.0f) {
        nx = 0.0f;
        ny = 0.0f;
        nz = 0.0f;
    } else {
        const float scale = reciprocal(context, cross_length);
        nx *= scale;
        ny *= scale;
        nz *= scale;
    }
    store(destination, 0, nx);
    store(destination, 1, ny);
    store(destination, 2, nz);
}

std::int16_t index_word(const MeshView &mesh, std::size_t offset) {
    if (offset >= mesh.index_count)
        throw std::out_of_range("model morph: mesh index outside record");
    return mesh.indices[offset];
}
std::uint16_t header_word(const MeshView &mesh, std::size_t offset) {
    return static_cast<std::uint16_t>(index_word(mesh, offset));
}
} // namespace

void morph_points_(const ModelView &a, const ModelView &b, const ModelView &destination,
                   float factor, NinjaMath &math, fidelity::Context &context) {
    const auto count = static_cast<std::size_t>(a.vertex_count);
    const auto angle = truncate(context, factor * 16384.0f);
    const float weight = math.sin(angle);
    const float one_minus = 1.0f - weight;
    for (std::size_t index = 0; index < count * kComponents; ++index) {
        const float from_a = component(a.points, index);
        const float from_b = component(b.points, index);
        store(destination.points, index, weight * from_b + one_minus * from_a);
    }
}

void refresh_morphed_model(const ModelView &model, fidelity::Context &context) {
    for (std::uint32_t set = 0; set < model.meshset_count; ++set) {
        const auto &mesh = model.meshsets[set];
        std::size_t cursor = 0;
        if (mesh.topology == 0) {
            for (std::uint32_t primitive = 0; primitive < mesh.primitive_count; ++primitive) {
                face_normal(model.points, index_word(mesh, cursor), index_word(mesh, cursor + 1),
                            index_word(mesh, cursor + 2), false,
                            mesh.face_normals + primitive * kFaceNormalWords, context);
                cursor += 3;
            }
        } else if (mesh.topology == 1) {
            for (std::uint32_t primitive = 0; primitive < mesh.primitive_count; ++primitive) {
                // The quad normal uses corners 0, 1 and 3.
                face_normal(model.points, index_word(mesh, cursor), index_word(mesh, cursor + 1),
                            index_word(mesh, cursor + 3), false,
                            mesh.face_normals + primitive * kFaceNormalWords, context);
                cursor += 4;
            }
        } else if (mesh.topology == 3) {
            for (std::uint32_t cap = 0; cap < mesh.primitive_count; ++cap) {
                const auto header = header_word(mesh, cursor);
                const unsigned size = header & kCapIndexMask;
                const bool winding = (header & kWindingBit) != 0;
                if (size >= 3) {
                    // Cap normals restart at the first slot for every cap, and a
                    // triangle strip alternates its winding on each triangle.
                    for (unsigned triangle = 0; triangle + 2 < size; ++triangle) {
                        face_normal(model.points, index_word(mesh, cursor + 1 + triangle),
                                    index_word(mesh, cursor + 2 + triangle),
                                    index_word(mesh, cursor + 3 + triangle),
                                    winding != ((triangle & 1U) != 0),
                                    mesh.face_normals + triangle * kFaceNormalWords, context);
                    }
                }
                cursor += static_cast<std::size_t>(size) + 1;
            }
        } else {
            // The source stops at an unknown topology.
            return;
        }
    }
}

void calculate_vertex_normals(const ModelView &model, fidelity::Context &context) {
    for (std::uint32_t vertex = 0; vertex < model.vertex_count; ++vertex) {
        float sum_x = 0.0f, sum_y = 0.0f, sum_z = 0.0f, count = 0.0f;
        for (std::uint32_t set = 0; set < model.meshset_count; ++set) {
            const auto &mesh = model.meshsets[set];
            const auto hit = [&](std::size_t face, std::int16_t i0, std::int16_t i1,
                                 std::int16_t i2, std::int16_t i3, unsigned corners) {
                const auto target = static_cast<std::int16_t>(vertex);
                bool matches = i0 == target || i1 == target || i2 == target;
                if (corners == 4)
                    matches = matches || i3 == target;
                if (!matches)
                    return;
                const auto *face_words = mesh.face_normals + face * kFaceNormalWords;
                sum_x += component(face_words, 0);
                sum_y += component(face_words, 1);
                sum_z += component(face_words, 2);
                count += 1.0f;
            };
            std::size_t cursor = 0;
            if (mesh.topology == 0) {
                for (std::uint32_t primitive = 0; primitive < mesh.primitive_count; ++primitive) {
                    hit(primitive, index_word(mesh, cursor), index_word(mesh, cursor + 1),
                        index_word(mesh, cursor + 2), 0, 3);
                    cursor += 3;
                }
            } else if (mesh.topology == 1) {
                for (std::uint32_t primitive = 0; primitive < mesh.primitive_count; ++primitive) {
                    hit(primitive, index_word(mesh, cursor), index_word(mesh, cursor + 1),
                        index_word(mesh, cursor + 2), index_word(mesh, cursor + 3), 4);
                    cursor += 4;
                }
            } else if (mesh.topology == 3) {
                for (std::uint32_t cap = 0; cap < mesh.primitive_count; ++cap) {
                    const unsigned size = header_word(mesh, cursor) & kCapIndexMask;
                    if (size >= 3) {
                        for (unsigned triangle = 0; triangle + 2 < size; ++triangle) {
                            hit(triangle, index_word(mesh, cursor + 1 + triangle),
                                index_word(mesh, cursor + 2 + triangle),
                                index_word(mesh, cursor + 3 + triangle), 0, 3);
                        }
                    }
                    cursor += static_cast<std::size_t>(size) + 1;
                }
            } else {
                return;
            }
        }
        const float scale = reciprocal(context, count);
        store(model.vertex_normals, static_cast<std::size_t>(vertex) * kComponents,
              scale * sum_x);
        store(model.vertex_normals, static_cast<std::size_t>(vertex) * kComponents + 1,
              scale * sum_y);
        store(model.vertex_normals, static_cast<std::size_t>(vertex) * kComponents + 2,
              scale * sum_z);
    }
}

void morph_points(const ModelView &a, const ModelView &b, const ModelView &destination,
                  float factor, NinjaMath &math, fidelity::Context &context) {
    morph_points_(a, b, destination, factor, math, context);
    refresh_morphed_model(destination, context);
    calculate_vertex_normals(destination, context);
}

void deform_tail_vertices(const ModelView &destination, const ModelView &source,
                          std::int32_t frame, float weight, NinjaMath &math,
                          fidelity::Context &context) {
    const std::int32_t wrapped = frame >= kFrameWrap ? frame - kFrameWrap : frame;
    const float t = static_cast<float>(wrapped) * 0.000244140625f;
    const float u = 8.0f - t;
    const float amount = (1.0f - weight) + weight * 1.570796012878418f;
    const float b = t * amount;
    const float c = amount * u;
    const auto count = static_cast<std::size_t>(source.vertex_count);
    for (std::size_t index = 0; index < count; ++index) {
        const auto at = index * kComponents;
        const float x = component(source.points, at);
        const float y = component(source.points, at + 1);
        const float z = component(source.points, at + 2);
        float x_coord, y_displacement;
        const auto shape = [&](float p, float q, int half, bool add_lateral) {
            const float s2 = math.sin(half);
            const float c2 = math.cos(half);
            const float lateral = c2 * y;
            y_displacement = p - 2.0f * (c2 * c2 * y);
            x_coord = add_lateral ? q + 2.0f * (lateral * s2) : q - 2.0f * (lateral * s2);
        };
        if (x < 0.0f) {
            x_coord = x;
            y_displacement = 0.0f;
        } else if (b > x) {
            if (b == 0.0f) {
                x_coord = x;
                y_displacement = 0.0f;
            } else {
                const auto angle = truncate(context, (x / b) * 32768.0f);
                const float sine = math.sin(angle);
                const float p = ((sine * t) * weight) * 0.5f;
                const float cosine = math.cos(angle);
                const int half = (angle + kHalfTurn) >> 1;
                const float q = ((cosine - 1.0f) * t) * -0.5f;
                if (frame < kFrameWrap)
                    shape(p, q, half, false);
                else
                    shape(-p, q, half, true);
            }
        } else {
            if (c == 0.0f) {
                x_coord = (x - b) + t;
                y_displacement = 0.0f;
            } else {
                const auto angle = kFullTurn - truncate(context, ((x - b) / c) * 32768.0f);
                const float sine = math.sin(angle);
                const float p = ((sine * u) * weight) * 0.5f;
                const float cosine = math.cos(angle);
                const int half = (kHalfTurn - angle) >> 1;
                const float q = t - (((cosine - 1.0f) * u) * 0.5f);
                if (frame < kFrameWrap)
                    shape(p, q, half, true);
                else
                    shape(-p, q, half, false);
            }
        }
        store(destination.points, at, x_coord * 1.15f);
        store(destination.points, at + 1, y_displacement + y);
        store(destination.points, at + 2, z);
    }
}

void display_fade(const FadeState &state, fidelity::Context &) {
    auto &objects = state.objects;
    std::uint32_t step = state.logic_increment == 2 ? kAngleStepFast : kAngleStepSlow;
    if (state.display_current < 0.4f)
        step >>= 1;
    objects.first_rotation =
        static_cast<std::int32_t>((static_cast<std::uint32_t>(objects.first_rotation) + step) &
                                  kFirstAngleMask);
    objects.second_rotation =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(objects.first_rotation) & kSecondAngleMask);
    if (state.backward) {
        objects.first_scale_x += 0.02f;
        objects.first_scale_y -= 0.02f;
    } else {
        objects.first_scale_x -= 0.02f;
        objects.first_scale_y += 0.02f;
    }
    if (objects.first_scale_x < 1.0f) {
        objects.first_scale_x = 1.0f;
        objects.first_scale_y = 1.0f;
    }
    if (objects.first_scale_x > 1.3f) {
        objects.first_scale_x = 1.3f;
        objects.first_scale_y = 0.7f;
    }
    objects.first_scale_z = objects.first_scale_x;
    objects.second_scale_x = objects.first_scale_x;
    objects.second_scale_y = objects.first_scale_y;
    objects.second_scale_z = objects.first_scale_x;
}
} // namespace sadx::model_morph
