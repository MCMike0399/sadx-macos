#include "player/ground_acceleration_internal.hpp"
#include "player/player_coordinates.hpp"

namespace sadx::physics {
namespace {
thread_local GroundRotationServices *rotation_services = nullptr;
}
GroundRotationServices *set_ground_rotation_services(GroundRotationServices *services) {
    auto *previous = rotation_services;
    rotation_services = services;
    return previous;
}
const GroundConstants &ground_constants(GroundContext &) {
    static constexpr GroundConstants values{};
    return values;
}
const NinjaVector &read_world_gravity(GroundContext &context) {
    return context.environment.gravity;
}
void report_ground_acceleration(GroundContext &) {}
void convert_gravity_to_player(GroundContext &context) {
    if (!context.environment.coordinates)
        throw UnavailableGroundOperation("world_to_player");
    const auto result = context.environment.coordinates->world_to_player(
        context.motion.orientation, context.acceleration, context.fp);
    if (!result)
        throw UnavailableGroundOperation("world_to_player");
}
bool query_ground_input(GroundContext &context) {
    if (!context.environment.query_input)
        throw UnavailableGroundOperation("get_player_input");
    context.input = context.environment.query_input(context.fp);
    return context.input.active;
}
std::int32_t ground_input_angle(GroundContext &context) { return context.input.angle; }
float ground_input_magnitude(GroundContext &context, InputGainBand) {
    return context.input.magnitude;
}
NinjaVector ground_contact_direction(GroundContext &context) {
    return context.environment.contact_direction;
}
void event_ground_acceleration(GroundContext &) {
    throw UnavailableGroundOperation("event_acceleration");
}
void attribute_ground_acceleration(GroundContext &) {
    throw UnavailableGroundOperation("attribute_acceleration");
}
void alternate_ground_acceleration(GroundContext &) {
    throw UnavailableGroundOperation("alternate_acceleration");
}
void passive_ground_rotation(GroundContext &context) {
    if (!rotation_services)
        throw UnavailableGroundOperation("passive_rotation");
    rotation_services->passive(context);
}
void reset_ground_direction(GroundContext &context) {
    if (!rotation_services)
        throw UnavailableGroundOperation("direction_reset");
    rotation_services->reset(context);
}
void rotate_ground_attribute(GroundContext &context) {
    if (!rotation_services)
        throw UnavailableGroundOperation("attribute_rotation");
    rotation_services->attribute(context);
}
void turn_ground_yaw(GroundContext &context, std::int32_t angle, GroundYaw yaw) {
    if (!rotation_services)
        throw UnavailableGroundOperation("turn_ground_yaw");
    rotation_services->turn(context, angle, yaw);
}
} // namespace sadx::physics
