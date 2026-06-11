#version 330 core

in struct fragment_data {
    vec3 position;
    vec3 normal;
    vec3 color;
    vec2 uv;
} fragment;

out vec4 FragColor;

uniform float sun_elevation; // [0,1]: 0=horizon/dusk, 1=noon

void main() {
    vec2 c = fragment.uv - vec2(0.5);
    float d = length(c) * 2.0; // 0=center, 1=edge of disc

    if (d > 1.0) discard;

    // Noon: bright white-yellow core fading to golden edge
    // Dusk: orange core fading to deep red edge
    vec3 noon_core = vec3(1.0,  1.0,  0.88);
    vec3 noon_edge = vec3(1.0,  0.82, 0.20);
    vec3 dusk_core = vec3(1.0,  0.62, 0.15);
    vec3 dusk_edge = vec3(1.0,  0.18, 0.02);

    float e = sun_elevation;
    vec3 core_color = mix(dusk_core, noon_core, e);
    vec3 edge_color = mix(dusk_edge, noon_edge, e);

    vec3 color = mix(core_color, edge_color, smoothstep(0.0, 0.9, d));

    // Hard disc alpha + soft outer halo
    float alpha = smoothstep(1.0, 0.82, d) + 0.4 * smoothstep(1.0, 0.5, d);
    alpha = min(alpha, 1.0);

    FragColor = vec4(color, alpha);
}
