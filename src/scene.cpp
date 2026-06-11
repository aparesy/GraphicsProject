#include "scene.hpp"


using namespace cgp;




int nombre_rotations = 20;
// Main initialization function called once at program startup
// Sets up the camera, 3D scene elements, and the image animation system
void scene_structure::initialize()
{
	
	std::cout << "Start function scene_structure::initialize()" << std::endl;

	 //Set the behavior of the camera and its initial position
	 
	 camera_control.initialize(inputs, window); 
	 camera_control.set_rotation_axis_z(); // camera rotates around z-axis
	 //   look_at(camera_position, targeted_point, up_direction)
	 camera_control.look_at(
	 	{ 5.0f, -4.0f, 3.5f } /* position of the camera in the 3D scene */,
	 	{0,0,0} /* targeted point in 3D scene */,
	 	{0,0,1} /* direction of the "up" vector */);

	camera_projection = camera_projection_perspective{
		50.0f * Pi/180, // Field of view
		1.0f,           // Aspect ratio
		0.01f,          // Depth min
		5000.0f         // Depth max
	};

	player_camera.initialize(inputs, window); 
	player_camera.look_at(
		{0.f,0.f,100.f},
		{1.f,0.f,100.f},
		{0.f,0.f,1.f}
	);
	player_camera.translation_speed=5;

	// General information
	display_info();
	// Create 3D coordinate frame (x, y, z axes) for visual reference
	global_frame.initialize_data_on_gpu(mesh_primitive_frame());

	// Initialize the shapes of the scene
	// ***************************************** //
	castle_position = terrain_data.generate_castle_position(4);
	// Build castle polygons: random sides (8-12), radius (80-150), remove 0-4 vertices
	for (auto const& cp : castle_position) {
		castle_t c;
		c.center = vec3(cp.x, cp.y, terrain_data.evaluate_height(cp.x, cp.y));
		c.sides  = 8 + (int)(rand_uniform() * 5.0f);
		c.radius = 80.0f + rand_uniform() * 70.0f;
		for (int v = 0; v < c.sides; v++) c.verts.push_back(v);
		int to_remove = (int)(rand_uniform() * 5.0f);
		for (int r = 0; r < to_remove && (int)c.verts.size() > 4; r++) {
			int idx2 = (int)(rand_uniform() * c.verts.size());
			c.verts.erase(c.verts.begin() + idx2);
		}
		castles.push_back(c);
	}
	// Trees avoid castle centers (radius 220), lake, and each other
	tree_position = terrain_data.generate_tree_position(600, castle_position, 220.0f);
	// Exclude trees inside the lake bounds
	for (auto& p : tree_position)
		if (std::abs(p.x - 70.0f) < 200.0f && std::abs(p.y + 400.0f) < 200.0f)
			p.z = 1.0f;
		random_rotation = terrain_data.generate_random_rotation(nombre_rotations);

	gui.display_frame = true;

	mesh terrain_mesh = terrain_data.create_mesh();
	terrain.initialize_data_on_gpu(terrain_mesh);

	terrain.shader.load(project::path + "shaders/mesh_terrain/mesh_terrain.vert.glsl", project::path + "shaders/mesh_terrain/mesh_terrain.frag.glsl");
	terrain.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/rocks.jpg", GL_REPEAT, GL_REPEAT);
	terrain.supplementary_texture["snow"].load_and_initialize_texture_2d_on_gpu(project::path + "assets/snow.jpg", GL_MIRRORED_REPEAT,
		GL_MIRRORED_REPEAT);
	terrain.supplementary_texture["rock_terrain"].load_and_initialize_texture_2d_on_gpu(project::path + "assets/rock_terrain.jpg", GL_REPEAT, GL_REPEAT);
	terrain.material.phong  = { 0.4f, 0.6f, 0, 1 };

	lake_height = -45.0f;

	lake0.initialize(vec3(70.0f, -400.0f, -45.0f));
	{
		opengl_shader_structure lake_shader;
		lake_shader.load(project::path + "shaders/mesh_lake/mesh_lake.vert.glsl",
		                 project::path + "shaders/mesh_lake/mesh_lake.frag.glsl");
		lake0.set_lakeshader(lake_shader);
	}
	lake0.lake.material.alpha = 0.5f;


	tree.initialize_data_on_gpu(mesh_load_file_obj(project::path + "assets/palm_tree/palm_tree.obj"));
	tree.model.rotation = rotation_transform::from_axis_angle({ 1,0,0 }, Pi / 2.0f);
	tree.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/palm_tree/palm_tree.jpg", GL_REPEAT, GL_REPEAT);
	

	cube1.initialize_data_on_gpu(mesh_primitive_cube({ 0,0,0 }, 0.5f));
	cube1.model.rotation = rotation_transform::from_axis_angle({ -1,1,0 }, Pi / 7.0f);
	cube1.model.translation = { 1.0f,1.0f,-0.1f };
	cube1.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/wood.jpg");

	cube2 = cube1;

	tower0.initialize_data_on_gpu(mesh_primitive_cylinder(1.0f , {0.0f,0.0f,0.0f} , { 0.0f,0.0f,7.0f }, 10 , 7 , true));
	tower0.model.translation = { -10.0f , 0.0f , 0.0f };
	tower0.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/brick_wall.jpg",GL_REPEAT, GL_REPEAT);
	tower0.model.scaling = 4.0f;
	tower0.material.phong = { 0.4f, 0.6f, 0, 1 };

	roof0.shader.load(project::path + "shaders/mesh_transparent/mesh_transparent.vert.glsl", project::path + "shaders/mesh_transparent/mesh_transparent.frag.glsl");
	roof0.initialize_data_on_gpu(mesh_primitive_cone( 13.0f , 12.0f ,vec3(0.0f,0.0f,0.0f) , vec3(0.0f, 0.0f, 1.0f) , false));
	roof0.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/snow_holes.png", GL_REPEAT, GL_REPEAT);
	roof0.material.phong = { 0.4f, 0.6f, 0.3, 1 };

	roof2.shader.load(project::path + "shaders/mesh_roof/mesh_roof.vert.glsl", project::path + "shaders/mesh_roof/mesh_roof.frag.glsl");
	roof2.initialize_data_on_gpu(mesh_primitive_cone(13.0f, 12.0f, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f), false));
	roof2.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/roof_tower.jpg", GL_REPEAT, GL_REPEAT);
	roof2.material.phong = { 0.4f, 0.6f, 0, 1 };

	roof1.initialize_data_on_gpu(mesh_primitive_cone(13.0f, 7.0f, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 0.0f, -1.0f), false, 9, 9));
	roof1.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/wood.jpg", GL_REPEAT, GL_REPEAT);
	roof1.material.phong = { 0.4f, 0.6f, 0, 1 };
	
	wall.initialize_data_on_gpu(mesh_primitive_quadrangle(vec3(0.0f, 0.0f,0.0f) , vec3(1.0f, 0.0f, 0.0f), vec3(1.0f, 0.0f, 1.0f), vec3(0.0f, 0.0f, 1.0f)));
	wall.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/brick_wall.jpg", GL_REPEAT, GL_REPEAT);
	wall.model.scaling = 1.0f;

	wall.material.phong = { 0.4f, 0.6f, 0, 1 };
	
	trunk.initialize_data_on_gpu(mesh_load_file_obj(project::path + "assets/tree/trunk.obj"));
	trunk.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/tree/trunk.png");

	branches.initialize_data_on_gpu(mesh_load_file_obj(project::path + "assets/tree/branches.obj"));
	branches.material.color = { 0.45f, 0.41f, 0.34f }; // no textures on branches

	foliage.initialize_data_on_gpu(mesh_load_file_obj(project::path + "assets/tree/foliage.obj"));
	foliage.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/tree/pine.png");

	foliage.shader.load(project::path + "shaders/mesh_transparent/mesh_transparent.vert.glsl", project::path + "shaders/mesh_transparent/mesh_transparent.frag.glsl"); // set the shader handling transparency for the foliage
	foliage.material.phong = { 0.4f, 0.6f, 0, 1 };  // remove specular effect for the billboard

	// Rocks
	rock.initialize_data_on_gpu(mesh_primitive_cube({0,0,0}, 1.0f));
	rock.material.color = {0.45f, 0.45f, 0.45f};
	rock.material.phong = {0.4f, 0.6f, 0.0f, 1.0f};

	std::vector<cgp::vec3> rock_pos = terrain_data.generate_rock_position(150);
	rock_instances.reserve(150);
	for (auto const& p : rock_pos) {
		rock_instance ri;
		ri.pos = vec3(p.x, p.y, terrain_data.evaluate_height(p.x, p.y));
		ri.scale = vec3(
			3.0f + rand_uniform() * 5.0f,
			3.0f + rand_uniform() * 5.0f,
			1.5f + rand_uniform() * 2.5f
		);
		ri.rotation = rand_uniform() * 2.0f * Pi;
		rock_instances.push_back(ri);
	}

	//wall.model.rotation.from_axis_angle(vec3(1.0f , 1.0f , 1.0f),90.0f);

	// replace day with night if you want
	image_structure sky_front = image_load_png("assets/sky_day/front.png");
	image_structure sky_back = image_load_png("assets/sky_day/back.png").mirror_horizontal().mirror_vertical();
	image_structure sky_right = image_load_png("assets/sky_day/right.png").rotate_90_degrees_clockwise();
	image_structure sky_left = image_load_png("assets/sky_day/left.png").rotate_90_degrees_counterclockwise();
	image_structure sky_top = image_load_png("assets/sky_day/top.png");
	image_structure sky_bottom = image_load_png("assets/sky_day/bottom.png").mirror_horizontal().mirror_vertical();
	skybox.vao = 0;
	skybox.vbo_position.clear();
	skybox.initialize_data_on_gpu();
	skybox.texture.initialize_cubemap_on_gpu(sky_right, sky_left, sky_front, sky_back, sky_bottom, sky_top);

	// Sun sphere (emissive: ambient=1, no diffuse/specular)
	sun_sphere.initialize_data_on_gpu(mesh_primitive_sphere(1.0f));
	sun_sphere.material.color = {1.0f, 0.95f, 0.7f};
	sun_sphere.material.phong = {1.0f, 0.0f, 0.0f, 1.0f};
	sun_sphere.model.scaling = 30.0f;

	// Aurora: large vertical quad at x=900, y in [-1000,1000], z in [100,500]
	aurora_drawable.initialize_data_on_gpu(mesh_primitive_quadrangle(
		{900, -1000, 100}, {900,  1000, 100},
		{900,  1000, 500}, {900, -1000, 500}));
	aurora_drawable.shader.load(
		project::path + "shaders/aurora/aurora.vert.glsl",
		project::path + "shaders/aurora/aurora.frag.glsl");

	was_day = cycle.is_day();

	std::cout << "End function scene_structure::initialize()" << std::endl;
}


void scene_structure::castle_display() {
	int rot_idx = 0;
	for (auto const& c : castles) {
		// Central keep (tallest tower)
		tower0.model.translation = c.center;
		tower0.model.scaling = 6.0f;
		draw(tower0, environment);
		roof0.model.set_rotation(rotation_axis_angle(vec3(0,0,1), random_rotation[rot_idx++ % nombre_rotations]));
		roof0.model.scaling = 1.05f; roof2.model.scaling = 1.0f; roof1.model.scaling = 1.0f;
		roof0.model.translation = c.center + vec3(0, 0, 45.0f);
		roof2.model.translation = c.center + vec3(0, 0, 45.0f);
		roof1.model.translation = c.center + vec3(0, 0, 45.0f);
		draw(roof0, environment); draw(roof2, environment); draw(roof1, environment);

		int n = (int)c.verts.size();
		for (int i = 0; i < n; i++) {
			// Vertex A (current)
			float angle_a = c.verts[i] * 2.0f * Pi / c.sides;
			float ax = c.center.x + c.radius * std::cos(angle_a);
			float ay = c.center.y + c.radius * std::sin(angle_a);
			float az = terrain_data.evaluate_height(ax, ay);

			// Corner tower at A
			tower0.model.translation = {ax, ay, az};
			tower0.model.scaling = 4.0f;
			draw(tower0, environment);
			roof0.model.set_rotation(rotation_axis_angle(vec3(0,0,1), random_rotation[rot_idx++ % nombre_rotations]));
			roof0.model.scaling = 0.78f; roof2.model.scaling = 0.75f; roof1.model.scaling = 0.75f;
			roof0.model.translation = {ax, ay, az + 31.0f};
			roof2.model.translation = {ax, ay, az + 31.0f};
			roof1.model.translation = {ax, ay, az + 31.0f};
			draw(roof0, environment); draw(roof2, environment); draw(roof1, environment);

			// Wall A -> B (next active vertex)
			float angle_b = c.verts[(i + 1) % n] * 2.0f * Pi / c.sides;
			float bx = c.center.x + c.radius * std::cos(angle_b);
			float by = c.center.y + c.radius * std::sin(angle_b);
			float bz = terrain_data.evaluate_height(bx, by);

			float wall_len   = std::sqrt((bx-ax)*(bx-ax) + (by-ay)*(by-ay));
			float wall_angle = std::atan2(by - ay, bx - ax);
			float wall_base  = std::max(az, bz) - 10.0f;

			// scaling_xyz is applied post-rotation (world axes), so Y must equal X
			// to correctly scale the wall along the rotated direction
			wall.model.scaling_xyz = {wall_len, wall_len, 30.0f};
			wall.model.set_rotation(rotation_axis_angle(vec3(0,0,1), wall_angle));
			wall.model.translation  = {ax, ay, wall_base};
			draw(wall, environment);
		}
	}
}

void scene_structure::tree_display() {
	for (int i = 0; i < tree_position.size(); i++) {
		vec3 a = tree_position[i];
		if (a[2] < 0.5f) {
			float r = random_rotation[i % nombre_rotations];
			cgp::rotation_transform redress = rotation_axis_angle(vec3(1.0, 0.0f, 0.0f), Pi / 2);
			cgp::rotation_transform turn = rotation_axis_angle(vec3(0.0f, 0.0f, 1.0f), r) * redress;
			vec3 p = vec3(a[0], a[1], terrain_data.evaluate_height(a[0], a[1]) - 0.4f);
			trunk.model.rotation = turn;
			trunk.model.translation = p;
			trunk.model.scaling = 5.0f;
			draw(trunk, environment);
			branches.model.rotation = turn;
			branches.model.translation = p;
			branches.model.scaling = 5.0f;
			draw(branches, environment);
			foliage.model.rotation = turn;
			foliage.model.translation = p;
			foliage.model.scaling = 5.0f;
			draw(foliage, environment);
		}
	}
}

void scene_structure::rock_display() {
	for (auto const& r : rock_instances) {
		rock.model.translation = r.pos;
		rock.model.scaling_xyz = r.scale;
		rock.model.set_rotation(rotation_axis_angle({0,0,1}, r.rotation));
		draw(rock, environment);
	}
}

void scene_structure::aurora_display() {
	uniform_generic_structure aurora_uniforms;
	aurora_uniforms.uniform_float["aurora_time"] = cycle.time * 2.0f * Pi;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE); // additive blending for light emission
	glDepthMask(GL_FALSE);
	draw(aurora_drawable, environment, 1, false, aurora_uniforms);
	glDepthMask(GL_TRUE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // restore normal blending
}

void scene_structure::load_skybox(bool day) {
	std::string folder = day ? "assets/sky_day/" : "assets/sky_night/";
	image_structure sky_front  = image_load_png(folder + "front.png");
	image_structure sky_back   = image_load_png(folder + "back.png").mirror_horizontal().mirror_vertical();
	image_structure sky_right  = image_load_png(folder + "right.png").rotate_90_degrees_clockwise();
	image_structure sky_left   = image_load_png(folder + "left.png").rotate_90_degrees_counterclockwise();
	image_structure sky_top    = image_load_png(folder + "top.png");
	image_structure sky_bottom = image_load_png(folder + "bottom.png").mirror_horizontal().mirror_vertical();
	skybox.texture.initialize_cubemap_on_gpu(sky_right, sky_left, sky_front, sky_back, sky_bottom, sky_top);
}

void scene_structure::lake_store() {
	//draw(lake, environment);
	lake0.start_pass_1();
	//store the initial state of the camera
	auto store = environment.camera_view;
	//set camera at the opposite of the lake
	
	vec3 tr = -vec3(0.0f, 0.0f, -2 * (player_camera.camera_model.position().z - lake_height));
	environment.camera_view = environment.camera_view.apply_translation(vec3(0.0f , 0.0f ,- lake_height)) ;
	environment.camera_view = environment.camera_view * mat4::build_diagonal(1.0f, 1.0f, -1.0f, 1.0f);
	environment.camera_view = environment.camera_view.apply_translation(vec3(0.0f, 0.0f, lake_height));
	environment.light = player_camera.camera_model.position() + tr;
	/*environment.camera_view = player_camera.camera_model.matrix_view();
	environment.light = player_camera.camera_model.position();*/
	

	// display everything that should be reflected in the lake
	
	glDepthMask(GL_FALSE); // disable depth-buffer writing
	draw(skybox, environment);
	glDepthMask(GL_TRUE);
	draw(terrain, environment);
	castle_display();


	environment.camera_view = store;
	lake0.end_pass_1();
	lake0.update_screen_size(window.width,window.height);
	lake0.start_pass_2();
	
}

void scene_structure::lake_display() {
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	lake0.draw_pass_2(environment);
	lake0.end_pass_2();
}
// This function is called permanently at every new frame
// Note that you should avoid having costly computation and large allocation defined there. This function is mostly used to call the draw() functions on pre-existing data.
void scene_structure::display_frame()
{
	auto apply_gravity = [&](float g, float epsilon){
		auto curpos = player_camera.camera_model.position();
		float terrain_height = terrain_data.evaluate_height(curpos.x, curpos.y);
		if (curpos.z > terrain_height + epsilon/2.f){
			player_camera.camera_model.position_camera.z -= g;
		}
		if (curpos.z < terrain_height + epsilon/2.f){
			player_camera.camera_model.position_camera.z = terrain_height + epsilon/2.f;
		}
		return;
	};
	apply_gravity(0.f, 10.f);

	

	// Set the light to the current position of the camera
    camera_projection.aspect_ratio = window.aspect_ratio();
	environment.camera_projection = camera_projection.matrix();
	//environment.camera_view = camera_control.camera_model.matrix_view();
	environment.camera_view = player_camera.camera_model.matrix_view();
	environment.light = cycle.is_day() ? cycle.sun_direction() * 800.0f : vec3(0, 0, 500);
	// Sun intensity drives global scene brightness [0=night, 1=noon]
	environment.uniform_generic.uniform_float["light_intensity"] = cycle.is_day() ? cycle.sun_intensity() : 0.0f;
	

	// Draw the 3D reference frame axes if enabled
	if (gui.display_frame)
		draw(global_frame, environment);

	// Update time
	float dt = timer.update();
	cycle.update(dt);

	// Swap skybox on day/night transition
	bool now_day = cycle.is_day();
	if (now_day != was_day) {
		load_skybox(now_day);
		was_day = now_day;
	}

	lake_store();
	

	glDepthMask(GL_FALSE); // disable depth-buffer writing
	draw(skybox, environment);
	glDepthMask(GL_TRUE);
	
	lake_display();

	// Sun sphere visible during the day
	if (cycle.is_day()) {
		vec3 sun_pos = cycle.sun_direction() * 800.0f;
		sun_pos.z = std::max(sun_pos.z, 60.0f); // keep sun above terrain
		sun_sphere.model.translation = sun_pos;
		draw(sun_sphere, environment);
	}

	// Draw all the shapes
	draw(terrain, environment);
	
	draw(tree, environment);
	draw(cube1, environment);
	
	castle_display();
	tree_display();
	rock_display();

	// Aurora borealis at night (additive blending)
	if (!cycle.is_day()) {
		aurora_display();
	}

	// Animate the second cube in the water
	cube2.model.translation = { -1.0f, 6.0f+0.1*sin(0.5f*timer.t), -0.8f + 0.1f * cos(0.5f * timer.t)};
	cube2.model.rotation = rotation_transform::from_axis_angle({1,-0.2,0},Pi/12.0f*sin(0.5f*timer.t));
	draw(cube2, environment);

	if (gui.display_wireframe) {
		draw_wireframe(terrain, environment);
		draw_wireframe(tree, environment);
		draw_wireframe(cube1, environment);
		draw_wireframe(cube2, environment);
	}


}


void scene_structure::display_gui()
{
	ImGui::Checkbox("Frame", &gui.display_frame);
	ImGui::Checkbox("Wireframe", &gui.display_wireframe);
	ImGui::SliderFloat("Time of day", &cycle.time, 0.0f, 1.0f);
}




void scene_structure::mouse_move_event()
{
	if (!inputs.keyboard.shift)
		camera_control.action_mouse_move();
		player_camera.action_mouse_move();
	
}
void scene_structure::mouse_click_event()
{
	camera_control.action_mouse_click();
	player_camera.action_mouse_click();
}
void scene_structure::keyboard_event()
{
	camera_control.action_keyboard();
	player_camera.action_keyboard();
}
void scene_structure::idle_frame()
{
	camera_control.idle_frame();
	player_camera.idle_frame();
	
}

void scene_structure::display_info()
{
	std::cout << "\nCAMERA CONTROL:" << std::endl;
	std::cout << "-----------------------------------------------" << std::endl;
	// std::cout << camera_control.doc_usage() << std::endl;
	std::cout << player_camera.doc_usage() << std::endl;
	std::cout << "-----------------------------------------------\n" << std::endl;


	std::cout << "\nSCENE INFO:" << std::endl;
	std::cout << "-----------------------------------------------" << std::endl;
	std::cout << "Example of scene to start a project." << std::endl;
	std::cout << "-----------------------------------------------\n" << std::endl;
}