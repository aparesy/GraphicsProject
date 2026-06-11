#pragma once
#include "cgp/cgp.hpp"

struct day_night_cycle {
    float time  = 0.3f; // [0,1]: 0=midnight, 0.25=dawn, 0.5=noon, 0.75=dusk
    float speed = 1.0f; // cycle speed multiplier
    static constexpr float cycle_duration = 60.0f;

    void update(float dt);
    cgp::vec3 sun_direction() const; // unit vector toward sun; zero when !is_day()
    cgp::vec3 light_color()   const;
    float     sun_intensity() const; // [0,1]
    bool      is_day()        const; // time in (0.2, 0.8)
};
