#include "runtime/native_character_shadow_draw.hpp"

#include "engine/object_draw.hpp"
#include "game/game_mode.hpp"
#include "runtime/model_draw_environment.hpp"
#include "runtime/native_display.hpp"
#include "runtime/object_draw_context.hpp"

namespace sadx::native {
namespace {
[[noreturn]] void missing(const char *boundary) {
    throw flow::UnrecoveredGameFlowCall(boundary);
}
// DrawCharacterShadow's source literals and late queue facts.
constexpr float kShadowDepthCull = 20000.0f;
constexpr float kShadowFalloffPerUnit = 0.03f;
constexpr float kShadowGroundLift = 0.3f;
constexpr float kShadowVerticalSquash = 0.8f;
constexpr std::uint8_t kLateShadowFlags = 6;
constexpr float kShadowSortBias = -27952.0f;
} // namespace

void draw_character_shadow(const CharacterShadowDraw &context,
                           const character_shadow::Body &body,
                           character_shadow::ShadowWork &work) {
    if (context.rendering.pending_logic_ticks() != 0)
        return;
    auto &arithmetic = context.rendering.arithmetic();
    const auto vertical = fidelity::ExactFloat(arithmetic, body.y) - kShadowDepthCull;
    if (vertical.compare(work.bottom_y) != X87Comparison::less)
        return;
    const auto difference = fidelity::ExactFloat(arithmetic, body.y) - work.bottom_y;
    auto gap = difference + 1.0f;
    // FABS clears the sign without quieting a signaling NaN.
    if (gap.is_negative())
        gap = -gap;
    const auto denominator = gap * kShadowFalloffPerUnit + 1.0f;
    const auto scale = (fidelity::ExactFloat(arithmetic, work.scale) / denominator).rounded();
    // SetRegularTexture selects the common list. An unloaded list is an absent
    // selection, as in the recovered Gamma shadow binding.
    if (context.texture_state && context.texture_state->common)
        context.rendering.output().select_texture_list(*context.texture_state->common);
    if (!context.rendering.push_current_matrix())
        missing("native_character_shadow_matrix_capacity");
    const auto lifted =
        (fidelity::ExactFloat(arithmetic, work.bottom_y) + kShadowGroundLift).rounded();
    context.rendering.translate_current_matrix(body.x, lifted, body.z);
    if (work.angle_z != 0)
        context.rendering.rotate_current_z(static_cast<std::uint16_t>(work.angle_z));
    if (work.angle_x != 0)
        context.rendering.rotate_current_x(static_cast<std::uint16_t>(work.angle_x));
    if (body.yaw != 0) {
        // The source tests the full word, then negates the low 16 bits.
        const auto angle = static_cast<std::uint16_t>(-static_cast<std::uint16_t>(body.yaw));
        context.rendering.rotate_current_y(angle);
    }
    const auto flattened =
        (fidelity::ExactFloat(arithmetic, scale) * kShadowVerticalSquash).rounded();
    context.rendering.scale_current_matrix(scale, scale, flattened);
    // A missing queued texture list returns and the caller pops. A ready list
    // allocates the type-1 late model node for the imported shadow blob; the
    // frame consumes the mesh after the matrix stack unwinds.
    if (!context.rendering.late_texture_list_not_ready()) {
        if (!context.shadow_object)
            missing("native_character_shadow_object");
        if (!context.environment)
            missing("native_character_shadow_environment");
        const auto model = context.objects.object(*context.shadow_object).model;
        const auto environment = *context.environment;
        auto &display = context.rendering;
        const auto *list = context.texture_state ? context.texture_state->common : nullptr;
        auto draw_mesh = [&display, environment, model, list] {
            if (list)
                display.output().select_texture_list(*list);
            object_draw::Context draw{display, environment};
            object_draw::draw_model(draw, model);
        };
        const auto queued = context.rendering.queue_late_model(model, kLateShadowFlags,
                                                              kShadowSortBias, std::move(draw_mesh));
        if (!queued)
            missing("native_character_shadow_model_queue");
        if (queued.route != LateModelRoute::queued)
            missing("native_character_shadow_immediate");
    }
    context.rendering.pop_current_matrix();
}
} // namespace sadx::native
