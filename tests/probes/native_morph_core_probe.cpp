// Shared morph core fixtures: MorphPoints (0x439f20) and CalculateVertexNormals
// (0x4390f0). The probe rebuilds the source model arrays from a serialized
// fixture so the Python oracle can run the same logical scene under Unicorn.
#include "cpu/x87_math.hpp"
#include "engine/model_morph.hpp"
#include "math/ninja_sine_table.hpp"

#include <cstdint>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <vector>

namespace {
struct Reader {
    const std::uint8_t *data;
    std::size_t size;
    std::size_t at = 0;
    template <typename T> T get() {
        T value{};
        if (at + sizeof(T) > size)
            throw std::runtime_error("morph fixture truncated");
        std::memcpy(&value, data + at, sizeof(T));
        at += sizeof(T);
        return value;
    }
};

struct Scene {
    std::uint32_t a_count = 0, b_count = 0, dest_count = 0, meshset_count = 0;
    float factor = 0.0f;
    std::vector<std::uint32_t> a_points, b_points, dest_points, dest_normals;
    std::vector<std::vector<std::int16_t>> indices;
    std::vector<std::vector<std::uint32_t>> faces;
    std::vector<sadx::model_morph::MeshView> meshsets;
    sadx::model_morph::ModelView a{}, b{}, dest{};
};

Scene read_scene(const std::uint8_t *data, std::size_t size) {
    Reader reader{data, size};
    Scene scene;
    scene.a_count = reader.get<std::uint32_t>();
    scene.b_count = reader.get<std::uint32_t>();
    scene.dest_count = reader.get<std::uint32_t>();
    scene.meshset_count = reader.get<std::uint32_t>();
    std::uint32_t factor_bits = reader.get<std::uint32_t>();
    std::memcpy(&scene.factor, &factor_bits, sizeof(scene.factor));
    const auto a_words = reader.get<std::uint32_t>();
    const auto b_words = reader.get<std::uint32_t>();
    const auto dest_words = reader.get<std::uint32_t>();
    const auto normal_words = reader.get<std::uint32_t>();
    scene.a_points.resize(a_words);
    scene.b_points.resize(b_words);
    scene.dest_points.resize(dest_words);
    scene.dest_normals.resize(normal_words);
    for (auto &word : scene.a_points)
        word = reader.get<std::uint32_t>();
    for (auto &word : scene.b_points)
        word = reader.get<std::uint32_t>();
    for (auto &word : scene.dest_points)
        word = reader.get<std::uint32_t>();
    for (auto &word : scene.dest_normals)
        word = reader.get<std::uint32_t>();
    scene.indices.resize(scene.meshset_count);
    scene.faces.resize(scene.meshset_count);
    scene.meshsets.resize(scene.meshset_count);
    for (std::uint32_t set = 0; set < scene.meshset_count; ++set) {
        auto &mesh = scene.meshsets[set];
        mesh.topology = reader.get<std::uint16_t>();
        mesh.primitive_count = reader.get<std::uint16_t>();
        const auto index_count = reader.get<std::uint32_t>();
        scene.indices[set].resize(index_count);
        for (auto &value : scene.indices[set])
            value = reader.get<std::int16_t>();
        const auto face_count = reader.get<std::uint32_t>();
        scene.faces[set].resize(static_cast<std::size_t>(face_count) * 3);
        for (auto &word : scene.faces[set])
            word = reader.get<std::uint32_t>();
        mesh.indices = scene.indices[set].data();
        mesh.index_count = scene.indices[set].size();
        mesh.face_normals = scene.faces[set].data();
        mesh.face_normal_count = face_count;
    }
    scene.a = {scene.a_points.data(), nullptr, scene.a_count, nullptr, 0};
    scene.b = {scene.b_points.data(), nullptr, scene.b_count, nullptr, 0};
    scene.dest = {scene.dest_points.data(), scene.dest_normals.data(), scene.dest_count,
                  scene.meshsets.data(), scene.meshset_count};
    return scene;
}

std::size_t result_words(const Scene &scene) {
    std::size_t words = static_cast<std::size_t>(scene.dest_count) * 6;
    for (const auto &face : scene.faces)
        words += face.size();
    return words;
}

void write_result(const Scene &scene, std::uint32_t *out, std::size_t out_count) {
    if (out_count < result_words(scene))
        throw std::runtime_error("morph result buffer too small");
    std::size_t at = 0;
    for (const auto word : scene.dest_points)
        out[at++] = word;
    for (const auto word : scene.dest_normals)
        out[at++] = word;
    for (const auto &face : scene.faces)
        for (const auto word : face)
            out[at++] = word;
}

int guarded(const std::uint8_t *fixture, std::size_t size, std::uint16_t cw, std::uint32_t *out,
            std::size_t out_count,
            const std::function<void(Scene &, sadx::X87Context &, sadx::NinjaMath &)> &run) {
    try {
        if (!fixture || !out)
            return 1;
        auto scene = read_scene(fixture, size);
        sadx::X87Context context(cw);
        sadx::NinjaMath math(sadx::ninja_sine_table(), context);
        run(scene, context, math);
        write_result(scene, out, out_count);
        return 0;
    } catch (const std::exception &) {
        return 2;
    }
}
} // namespace

extern "C" int sadx_native_morph_points(const std::uint8_t *fixture, std::size_t size,
                                        std::uint16_t cw, std::uint32_t *out,
                                        std::size_t out_count) {
    return guarded(fixture, size, cw, out, out_count,
                   [](Scene &scene, sadx::X87Context &context, sadx::NinjaMath &math) {
                       sadx::model_morph::morph_points(scene.a, scene.b, scene.dest,
                                                       scene.factor, math, context);
                   });
}

extern "C" int sadx_native_calculate_vertex_normals(const std::uint8_t *fixture, std::size_t size,
                                                    std::uint16_t cw, std::uint32_t *out,
                                                    std::size_t out_count) {
    return guarded(fixture, size, cw, out, out_count,
                   [](Scene &scene, sadx::X87Context &context, sadx::NinjaMath &) {
                       sadx::model_morph::calculate_vertex_normals(scene.dest, context);
                   });
}
