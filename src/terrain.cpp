#include "terrain.hpp"
#include <algorithm>

using namespace cgp;

static float smooth_t(float a, float b, float x) {
    float t = clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float terrain_structure::to_world(float u) const{
    return (u - 0.5f) * length;
}

float terrain_structure::to_normalized(float x) const
{
    return x / length + 0.5f;
}

float terrain_structure::evaluate_height(float x, float y) const
{
    float mountain = mountain_height(x, y);

    float scale = 10.f;
    x /= scale;
    y /= scale;

    float max_h = 60.0f * noise_perlin(vec2(0.1f * x + 400.f, 0.1f * y + 400.f) * 0.02f, 3, 0.8f, 2.0f)
                  - 95.0f
                  + 10.0f * noise_perlin(vec2(0.7f * x + 400.f, 0.7f * y + 400.f) * 0.02f, 3, 0.8f, 2.0f);
    float min_h = 30.0f * noise_perlin(vec2(0.2f * x + 1000.f, 0.2f * y + 1000.f) * 0.02f, 5, 0.6f, 2.0f)
                  - 100.0f;
    float h = 40.0f * noise_perlin(vec2(x * 0.5f + 1400.f, y * 0.5f + 1700.f) * 0.02f, 4, 0.7f, 2.0f)
              - 85.0f;

    float base = (h > max_h) ? max_h : (h < min_h ? min_h : h);
    return base + mountain;
}

float terrain_structure::evaluate_height_normalized(float u, float v) const {
    return evaluate_height(to_world(u), to_world(v));
}

float terrain_structure::mountain_height(float x, float y) const
{
    // Single Gaussian peak centered at (600, 0) in world space
    float dx = (x - 600.0f) / 200.0f;
    float dy = y / 300.0f;
    float gauss = std::exp(-(dx * dx + dy * dy));

    // Surface detail noise on top of the peak shape
    float xs = x / 10.0f;
    float ys = y / 10.0f;
    float detail = noise_perlin(vec2(xs * 0.05f + 12.f, ys * 0.05f + 8.f), 3, 0.5f, 2.0f);

    return gauss * (220.0f + 60.0f * detail);
}

std::vector<cgp::vec3> terrain_structure::generate_castle_position(int N_positions) const {
    std::vector<vec3> v;
    v.resize(N_positions);
    for (int i = 0; i < N_positions; i++) {
        float x = (rand_uniform() - 0.5f) * 500.0f;
        float y = (rand_uniform() - 0.5f) * 500.0f;
        v[i] = vec3(x, y, 0.0f);
    }
    return v;
}

std::vector<cgp::vec3> terrain_structure::generate_tree_position(int N_positions , std::vector<cgp::vec3> castle) const {
    std::vector<vec3> v;
    int n = castle.size();
    v.resize(N_positions);
    for (int i = 0; i < N_positions; i++) {
        float x =  (rand_uniform() - 0.5f) * (length - 200.0f);
        float y =  (rand_uniform() - 0.5f) * (length - 200.0f);
        bool a = true;
        int j = 0;
        vec3 b = vec3(x, y, 0.0f);
        while (a && (j<n)) {
            if ((norm(castle[j] - b) < 60.0f) || (((x - 70.0f) < 200.0f) && ((y + 400.0f) < 200.0f))) a = false;
            j++;
        }
        if (a) v[i] = vec3(x, y, 0.0f);
        else v[i] = vec3(0.0f, 0.0f, 1.0f);
    }
    return v;
}

std::vector<float> terrain_structure::generate_random_rotation(int N) const {
    std::vector<float> v;
    v.resize(N);
    for (int i = 0; i < N; i++) {
        v[i] = rand_uniform() * 2 * Pi;
    }
    return v;
}

std::vector<cgp::vec3> terrain_structure::generate_rock_position(int N_positions) const {
    std::vector<vec3> v;
    v.resize(N_positions);
    for (int i = 0; i < N_positions; i++) {
        float x = (rand_uniform() - 0.5f) * (length - 200.0f);
        float y = (rand_uniform() - 0.5f) * (length - 200.0f);
        v[i] = vec3(x, y, 0.0f);
    }
    return v;
}

mesh terrain_structure::create_mesh() const
{
    mesh terrain;
    terrain.position.resize(N*N);
    terrain.uv.resize(N*N);

    // Fill terrain geometry
    for(int ku=0; ku<N; ++ku)
    {
        for(int kv=0; kv<N; ++kv)
        {
            // Compute local parametric coordinates (u,v) in [0,1]
            float u = ku/(N-1.0f);
            float v = kv/(N-1.0f);

            // Compute the real coordinates (x,y) of the terrain
            float x = to_world(u);
            float y = to_world(v);

            // Compute the surface height function at the given sampled coordinate
            float z = evaluate_height(x, y);

            // Store vertex coordinates
            terrain.position[kv+N*ku] = {x, y, z};
            terrain.uv[kv+N*ku] = {u*3.f,v*3.f}; // Une période correspond à 1/1000 de longueur
        }
    }

    // Generate triangle organization
    for(int ku=0; ku<N-1; ++ku)
    {
        for(int kv=0; kv<N-1; ++kv)
        {
            unsigned int idx = kv + N*ku;

            uint3 triangle_1 = {idx, idx+1+N, idx+1};
            uint3 triangle_2 = {idx, idx+N, idx+1+N};

            terrain.connectivity.push_back(triangle_1);
            terrain.connectivity.push_back(triangle_2);
        }
    }

    terrain.fill_empty_field();

    return terrain;
}


