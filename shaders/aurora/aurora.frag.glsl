#version 330 core

in struct fragment_data {
    vec3 position;
    vec3 normal;
    vec3 color;
    vec2 uv;
} fragment;

out vec4 FragColor;

uniform float aurora_time;

void main() {
    vec2 uv = fragment.uv;

    // Layered sin waves for curtain motion
    float curtain = 0.35 * sin(uv.x * 4.0  + aurora_time * 0.7)
                  + 0.25 * sin(uv.x * 7.0  - aurora_time * 0.5 + 1.1)
                  + 0.20 * sin(uv.x * 11.0 + aurora_time * 0.9 + 2.3)
                  + 0.20 * sin(uv.x * 17.0 - aurora_time * 0.3 + 3.7);
    curtain = curtain * 0.5 + 0.5; // remap [-1,1] to [0,1]

    // Fade at bottom and top edges
    float fade = smoothstep(0.0, 0.25, uv.y) * smoothstep(1.0, 0.55, uv.y);

    // Color: green-teal to blue-violet mix animated horizontally
    vec3 green_teal  = vec3(0.0, 0.85, 0.3);
    vec3 blue_violet = vec3(0.3, 0.5,  1.0);
    float mix_t = sin(uv.x * 3.0 + aurora_time * 0.4) * 0.5 + 0.5;
    vec3 color = mix(green_teal, blue_violet, mix_t);

    FragColor = vec4(color, curtain * fade * 0.75);
}
