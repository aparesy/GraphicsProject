#pragma once

#include "cgp/cgp.hpp"
#include "environment.hpp"

struct lakeframebuffer {
	cgp::opengl_fbo_structure fbo;
	cgp::mesh_drawable lake;
	

	void initialize();
	void initialize(cgp::vec3 p);
	void set_lakeshader(cgp::opengl_shader_structure const& shader);

	void update_screen_size(int width, int height);
	void clear_screen(cgp::vec3 const background_color = { 1,1,1 }) const;

	void start_pass_1(cgp::vec3 const background_color = { 1,1,1 });
	void end_pass_1();

	void start_pass_2(cgp::vec3 const background_color = { 1,1,1 });
	void draw_pass_2(cgp::environment_generic_structure const& environment);
	void end_pass_2();

};