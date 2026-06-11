#version 330 core

in struct fragment_data {
    vec3 position;
    vec3 normal;
    vec3 color;
    vec2 uv;
} fragment;

out vec4 FragColor;

uniform float cloud_time;
uniform float light_intensity;

struct phong_structure            { float ambient; float diffuse; float specular; float specular_exponent; };
struct texture_settings_structure { bool use_texture; bool texture_inverse_v; bool two_sided; };
struct material_structure         { vec3 color; float alpha; phong_structure phong; texture_settings_structure texture_settings; };
uniform material_structure material;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
float noise2d(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i+vec2(1,0)), u.x),
               mix(hash(i+vec2(0,1)), hash(i+vec2(1,1)), u.x), u.y);
}
float fbm(vec2 p) {
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 6; i++) {
        v += a * noise2d(p);
        p  = p * 2.1 + vec2(1.7, 9.2);
        a *= 0.5;
    }
    return v;
}

void main() {
    vec2 uv = fragment.uv;
    vec2 drift = vec2(cloud_time * 0.014, cloud_time * 0.005);

    // Domain warp: two fbm calls drive a third for organic shapes
    vec2 q = vec2(fbm(uv * 2.5 + drift),
                  fbm(uv * 2.5 + drift + vec2(5.2, 1.3)));
    float density = fbm(uv * 2.0 + drift + 0.75 * q);

    // Threshold into cloud / no-cloud — boosted for solid, opaque appearance
    float cloud_alpha = clamp(smoothstep(0.28, 0.50, density) * 1.6, 0.0, 1.0);

    // Soft rectangular border so quad edges are invisible
    vec2 edge = min(uv, 1.0 - uv);
    float edge_fade = smoothstep(0.0, 0.12, edge.x) * smoothstep(0.0, 0.12, edge.y);

    // Radial fade: concentrate clouds tightly around the mountain peak (600, 0)
    float dist = length(fragment.position.xy - vec2(600.0, 0.0));
    float peak_fade = 1.0 - smoothstep(150.0, 320.0, dist);

    cloud_alpha *= edge_fade * peak_fade * material.alpha;
    if (cloud_alpha < 0.005) discard;

    // Day: bright white-grey; night: dim but still visibly white (moonlit)
    vec3 color = mix(vec3(0.48, 0.50, 0.58), vec3(0.90, 0.92, 0.97), light_intensity);

    FragColor = vec4(color, cloud_alpha);
}
