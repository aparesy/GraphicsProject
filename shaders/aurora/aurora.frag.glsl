#version 330 core

in struct fragment_data {
    vec3 position;
    vec3 normal;
    vec3 color;
    vec2 uv;
} fragment;

out vec4 FragColor;

uniform float aurora_time;

// 1-D value noise: pseudo-random smooth values in [0,1]
float hash(float x) { return fract(sin(x * 127.1) * 43758.5453); }
float vnoise(float x) {
    float i = floor(x);
    float f = fract(x);
    float u = f * f * (3.0 - 2.0 * f); // smoothstep blend
    return mix(hash(i), hash(i + 1.0), u);
}

void main() {
    vec2 uv = fragment.uv;

    // Multi-octave noise for irregular vertical waviness (moves with time)
    float wave = 0.50 * vnoise(uv.x * 2.3 + aurora_time * 0.38)
               + 0.30 * vnoise(uv.x * 5.9 - aurora_time * 0.27 + 3.7)
               + 0.20 * vnoise(uv.x * 14.1 + aurora_time * 0.51 + 1.4);
    wave = (wave - 0.5) * 0.28; // center around 0, amplitude ~±0.14

    float wavy_y = uv.y + wave; // perturbed vertical coordinate

    // Layered sin waves for horizontal curtain motion
    float curtain = 0.35 * sin(uv.x * 4.0  + aurora_time * 0.7)
                  + 0.25 * sin(uv.x * 7.0  - aurora_time * 0.5 + 1.1)
                  + 0.20 * sin(uv.x * 11.0 + aurora_time * 0.9 + 2.3)
                  + 0.20 * sin(uv.x * 17.0 - aurora_time * 0.3 + 3.7);
    curtain = curtain * 0.5 + 0.5;

    // Height fade using wavy coordinate (bottom and top edges)
    float fade = smoothstep(0.0, 0.32, wavy_y) * smoothstep(1.0, 0.55, wavy_y);
    // Horizontal edge fade so the quad doesn't appear as a hard wall
    float edge_fade = smoothstep(0.0, 0.08, uv.x) * smoothstep(1.0, 0.92, uv.x);

    // Color: green-teal to blue-violet animated horizontally
    vec3 green_teal  = vec3(0.0, 0.85, 0.3);
    vec3 blue_violet = vec3(0.3, 0.5,  1.0);
    float mix_t = sin(uv.x * 3.0 + aurora_time * 0.4) * 0.5 + 0.5;
    vec3 color = mix(green_teal, blue_violet, mix_t);

    FragColor = vec4(color, curtain * fade * edge_fade * 0.75);
}
