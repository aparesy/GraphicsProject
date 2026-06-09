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
		1000            // Depth max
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
	castle_position = terrain_data.generate_castle_position(1);
	tree_position = terrain_data.generate_tree_position(300 , castle_position);
	random_rotation = terrain_data.generate_random_rotation(nombre_rotations);

	gui.display_frame = true;

	mesh terrain_mesh = terrain_data.create_mesh();
	terrain.initialize_data_on_gpu(terrain_mesh);

	terrain.shader.load(project::path + "shaders/mesh_terrain/mesh_terrain.vert.glsl", project::path + "shaders/mesh_terrain/mesh_terrain.frag.glsl");
	terrain.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/rocks.jpg", GL_REPEAT, GL_REPEAT);
	terrain.supplementary_texture["snow"].load_and_initialize_texture_2d_on_gpu(project::path + "assets/snow.jpg", GL_MIRRORED_REPEAT,
		GL_MIRRORED_REPEAT);
	terrain.material.phong  = { 0.4f, 0.6f, 0, 1 };

	lake_height = -45.0f;

	lake.initialize_data_on_gpu(mesh_primitive_quadrangle(vec3(0.0f, 0.0f, 0.0f), vec3(1.0f, 0.0f, 0.0f), vec3(1.0f, 1.0f, 0.0f), vec3(0.0f, 1.0f, 0.0f)));
	lake.model.scaling = 100.0f;

	lake0.initialize(vec3(70.0f, -400.0f, -43.0f));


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
	wall.model.scaling = 30.0f;

	wall.material.phong = { 0.4f, 0.6f, 0, 1 };
	
	trunk.initialize_data_on_gpu(mesh_load_file_obj(project::path + "assets/tree/trunk.obj"));
	trunk.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/tree/trunk.png");

	branches.initialize_data_on_gpu(mesh_load_file_obj(project::path + "assets/tree/branches.obj"));
	branches.material.color = { 0.45f, 0.41f, 0.34f }; // no textures on branches

	foliage.initialize_data_on_gpu(mesh_load_file_obj(project::path + "assets/tree/foliage.obj"));
	foliage.texture.load_and_initialize_texture_2d_on_gpu(project::path + "assets/tree/pine.png");

	foliage.shader.load(project::path + "shaders/mesh_transparent/mesh_transparent.vert.glsl", project::path + "shaders/mesh_transparent/mesh_transparent.frag.glsl"); // set the shader handling transparency for the foliage
	foliage.material.phong = { 0.4f, 0.6f, 0, 1 };  // remove specular effect for the billboard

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

	std::cout << "End function scene_structure::initialize()" << std::endl;
}


void scene_structure::castle_display(int nombre_tours) {

	for (int i = 0; i < castle_position.size(); i++) {
		vec3 a = castle_position[i];
		tower0.model.translation = vec3(a[0], a[1], terrain_data.evaluate_height(a[0], a[1]));
		tower0.model.scaling = 6.0f;
		draw(tower0, environment);
		roof0.model.set_rotation(rotation_axis_angle(vec3(0.0f, 0.0f, 1.0f), random_rotation[i % nombre_rotations]));
		roof0.model.scaling = 1.05f;
		roof2.model.scaling = 1.0f;
		roof1.model.scaling = 1.0f;
		roof0.model.translation = vec3(a[0], a[1], 45.0f + terrain_data.evaluate_height(a[0], a[1]));
		roof2.model.translation = vec3(a[0], a[1], 45.0f + terrain_data.evaluate_height(a[0], a[1]));
		roof1.model.translation = vec3(a[0], a[1], 45.0f + terrain_data.evaluate_height(a[0], a[1]));
		draw(roof0, environment);
		draw(roof2, environment);
		draw(roof1, environment);
		tower0.model.scaling = 4.0f;
		roof0.model.scaling = 0.78f;
		roof2.model.scaling = 0.75f;
		roof1.model.scaling = 0.75f;
		float x = a[0] + 40.0f * cos(0);
		float y = a[1] + 40.0f * sin(0);
		float z = terrain_data.evaluate_height(x, y);
		float b;
		float c;
		for (int j = 0; j < nombre_tours; j++) {
			z = terrain_data.evaluate_height(x, y);
			tower0.model.translation = vec3(x, y, z);
			draw(tower0, environment);
			roof0.model.set_rotation(rotation_axis_angle(vec3(0.0f, 0.0f, 1.0f), random_rotation[(i + j) % nombre_rotations]));
			roof0.model.translation = vec3(x, y, z + 31.0f);
			roof2.model.translation = vec3(x, y, z + 31.0f);
			roof1.model.translation = vec3(x, y, z + 31.0f);
			draw(roof0, environment);
			draw(roof2, environment);
			draw(roof1, environment);
			wall.model.set_rotation(rotation_axis_angle(vec3(0.0f, 0.0f, 1.0f), j * 2 * Pi / nombre_tours + Pi / 2 + Pi / nombre_tours));
			b = a[0] + 40.0f * cos((j + 1) * 2 * Pi / nombre_tours);
			c = a[1] + 40.0f * sin((j + 1) * 2 * Pi / nombre_tours);
			z = std::max(z, terrain_data.evaluate_height(b, c));
			wall.model.translation = vec3(x, y, z - 10.0f);
			draw(wall, environment);
			x = b;
			y = c;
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

void scene_structure::lake_store() {
	//draw(lake, environment);
	lake0.start_pass_1();
	//store the initial state of the camera
	auto store = environment.camera_view;
	//set camera at the opposite of the lake
	
	vec3 tr = -vec3(0.0f, 0.0f, -2 * (camera_control.camera_model.position().z - lake_height));
	environment.camera_view = environment.camera_view.apply_translation(vec3(0.0f , 0.0f ,- lake_height)) ;
	environment.camera_view = environment.camera_view * mat4::build_diagonal(1.0f, 1.0f, -1.0f, 1.0f);
		environment.camera_view = environment.camera_view.apply_translation(vec3(0.0f, 0.0f, lake_height));
	environment.light = camera_control.camera_model.position() + tr;
	/*environment.camera_view = player_camera.camera_model.matrix_view();
	environment.light = player_camera.camera_model.position();*/
	

	// display everything that should be reflected in the lake
	
	glDepthMask(GL_FALSE); // disable depth-buffer writing
	draw(skybox, environment);
	glDepthMask(GL_TRUE);
	draw(terrain, environment);
	castle_display(8);


	environment.camera_view = store;
	lake0.end_pass_1();
	lake0.update_screen_size(window.width,window.height);
	lake0.start_pass_2();
	
}

void scene_structure::lake_display() {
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
	environment.camera_view = camera_control.camera_model.matrix_view();
	//environment.camera_view = player_camera.camera_model.matrix_view();
	environment.light = camera_control.camera_model.position();
	//environment.light = player_camera.camera_model.position();
	

	// Draw the 3D reference frame axes if enabled
	if (gui.display_frame)
		draw(global_frame, environment);

	// Update time
	timer.update();

	lake_store();
	

	glDepthMask(GL_FALSE); // disable depth-buffer writing
	draw(skybox, environment);
	glDepthMask(GL_TRUE);
	
	lake_display();

	// Draw all the shapes
	draw(terrain, environment);
	
	draw(tree, environment);
	draw(cube1, environment);
	
	int nombre_tours = 8;
	castle_display(nombre_tours);
	tree_display();
	
	
	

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