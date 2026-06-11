#version 330 core

in struct fragment_data {
    vec3 position;
    vec3 normal;
    vec3 color;
    vec2 uv;
} fragment;

out vec4 FragColor;

uniform sampler2D image_texture;

// Full struct matching CGP's material_structure to suppress warnings
struct phong_structure {
    float ambient;
    float diffuse;
    float specular;
    float specular_exponent;
};
struct texture_settings_structure {
    bool use_texture;
    bool texture_inverse_v;
    bool two_sided;
};
struct material_structure {
    vec3  color;
    float alpha;
    phong_structure          phong;
    texture_settings_structure texture_settings;
};
uniform material_structure material;

void main() {
    // Clip to circular disc
    vec2 c = fragment.uv - vec2(0.5);
    float d = length(c) * 2.0; // 0=centre, 1=edge
    if (d > 1.0) discard;

    // Texture provides surface detail; remap to [0.55, 1.0] so the tint always shows
    float lum = dot(texture(image_texture, fragment.uv).rgb, vec3(0.333));
    float detail = mix(0.55, 1.0, lum);

    // Soft circular edge fade
    float edge = smoothstep(1.0, 0.80, d);

    // material.color = base_tint * moon_alpha (set per-frame in scene.cpp)
    FragColor = vec4(material.color * detail, edge);
}
