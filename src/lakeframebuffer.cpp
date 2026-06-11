#include "lakeframebuffer.hpp"
using namespace cgp;


void lakeframebuffer::initialize() {
	fbo.initialize();
	lake.initialize_data_on_gpu(mesh_primitive_quadrangle(vec3(-1.0f, -1.0f, 0.0f), vec3(1.0f, -1.0f, 0.0f), vec3(1.0f, 1.0f, 0.0f), vec3(-1.0f, 1.0f, 0.0f)));
	lake.model.scaling = 200.0f;
	lake.texture = fbo.texture;
	lake.shader.load(project::path + "shaders/mesh_lake/mesh_lake.vert.glsl", project::path + "shaders/mesh_lake/mesh_lake.frag.glsl");
}

void lakeframebuffer::initialize(vec3 p) {
	fbo.initialize();
	lake.initialize_data_on_gpu(mesh_primitive_quadrangle(vec3(-1.0f, -1.0f, 0.0f),vec3(1.0f, -1.0f, 0.0f), vec3(1.0f, 1.0f, 0.0f),vec3(-1.0f, 1.0f, 0.0f)));
	lake.model.scaling = 200.0f;
	lake.model.translation = p;
	lake.texture = fbo.texture;
	lake.shader.load(project::path + "shaders/mesh_lake/mesh_lake.vert.glsl", project::path + "shaders/mesh_lake/mesh_lake.frag.glsl");
}

void lakeframebuffer::set_lakeshader(opengl_shader_structure const& shader) {
	lake.shader = shader;
}

void lakeframebuffer::update_screen_size(int width, int height)
{
	fbo.update_screen_size(width, height);
	//lake.texture = fbo.texture; // Optional: update texture size in texture structure if needed
}

void lakeframebuffer::clear_screen(vec3 const background_color) const {
	{
		glViewport(0, 0, fbo.width, fbo.height);
		glClearColor(background_color.x, background_color.y, background_color.z, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glEnable(GL_DEPTH_TEST);
	}
}

void lakeframebuffer::start_pass_1(vec3 const background_color) {
	fbo.bind();
	clear_screen(background_color);
}

void lakeframebuffer::end_pass_1() {
	fbo.unbind();
}

void lakeframebuffer::start_pass_2(vec3 const background_color) {
	clear_screen(background_color);
}

void lakeframebuffer::draw_pass_2(environment_generic_structure const& environment) {
	{
		lake.texture = fbo.texture;
		draw(lake, environment, 1, false);
	}
}

void lakeframebuffer::end_pass_2() {

}