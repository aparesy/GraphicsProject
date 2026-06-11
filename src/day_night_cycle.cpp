#include "day_night_cycle.hpp"
#include <cmath>

using namespace cgp;

void day_night_cycle::update(float dt) {
    time += dt * speed / cycle_duration;
    if (time >= 1.0f) time -= 1.0f;
}

bool day_night_cycle::is_day() const {
    return time > 0.2f && time < 0.8f;
}

// Full 360° orbit so the sun sets naturally instead of snapping
vec3 day_night_cycle::sun_direction() const {
    float angle = 2.0f * Pi * (time - 0.25f);
    return normalize(vec3{1.0f, std::cos(angle), std::sin(angle)});
}

float day_night_cycle::sun_intensity() const {
    if (!is_day()) return 0.0f;
    float t = (time - 0.25f) / 0.5f;
    return std::max(0.0f, std::sin(Pi * t));
}

vec3 day_night_cycle::light_color() const {
    if (!is_day()) return {0.02f, 0.02f, 0.05f};
    float elevation = sun_intensity();
    float f = std::min(1.0f, elevation * 4.0f); // fast orange→white blend near horizon
    vec3 orange = {1.0f, 0.5f, 0.1f};
    vec3 white  = {1.0f, 0.95f, 0.85f};
    return orange * (1.0f - f) + white * f;
}
