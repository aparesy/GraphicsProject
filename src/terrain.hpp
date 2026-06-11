#pragma once

#include "cgp/cgp.hpp"

// Generates a random world using Perlin noise

struct terrain_structure {
	int N = 500;          // number of samples per direction
	float length = 2000.0f; // terrain size in world coordinates [-length/2, length/2]

	// Convert normalized coordinate u in [0,1] to world coordinate in [-length/2, length/2]
	float to_world(float u) const;
	// Convert world coordinate to normalized coordinate in [0,1]
	float to_normalized(float x) const;

	// Evaluate height at world coordinates (x,y)
	float evaluate_height(float x, float y) const;
	// Evaluate height at normalized coordinates (u,v) in [0,1]
	float evaluate_height_normalized(float u, float v) const;

	std::vector<cgp::vec3> generate_castle_position(int N_positions) const;
	std::vector<cgp::vec3> generate_tree_position(int N_positions, std::vector<cgp::vec3> const& excluded_centers, float exclusion_radius = 200.0f) const;
	std::vector<float> generate_random_rotation(int N_positions) const;
	std::vector<cgp::vec3> generate_rock_position(int N_positions) const;
	cgp::mesh create_mesh() const;

private:
	float mountain_height(float x, float y) const;
};
