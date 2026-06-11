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
	player_camera.translation_speed=15;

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

	on_floor = false;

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

	// Sun billboard (gradient shader, faces camera each frame)
	sun_sphere.initialize_data_on_gpu(mesh_primitive_quadrangle(
		{-0.5f,-0.5f,0.0f},{0.5f,-0.5f,0.0f},{0.5f,0.5f,0.0f},{-0.5f,0.5f,0.0f}));
	sun_sphere.shader.load(project::path + "shaders/sun/sun.vert.glsl",
	                       project::path + "shaders/sun/sun.frag.glsl");
	sun_sphere.material.phong = {1.0f, 0.0f, 0.0f, 1.0f};
	sun_sphere.model.scaling = 120.0f;

	// Moon billboards — circular disc via custom shader, no sphere seam
	moon1.initialize_data_on_gpu(mesh_primitive_quadrangle(
		{-0.5f,-0.5f,0.0f},{0.5f,-0.5f,0.0f},{0.5f,0.5f,0.0f},{-0.5f,0.5f,0.0f}));
	moon1.shader.load(project::path + "shaders/moon/moon.vert.glsl",
	                  project::path + "shaders/moon/moon.frag.glsl");
	moon1.texture.load_and_initialize_texture_2d_on_gpu(
		project::path + "assets/moon.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
	moon1.material.color = {1.0f, 0.90f, 0.82f};
	moon1.material.phong = {1.0f, 0.0f, 0.0f, 1.0f};
	moon1.model.scaling = 80.0f;

	moon2.initialize_data_on_gpu(mesh_primitive_quadrangle(
		{-0.5f,-0.5f,0.0f},{0.5f,-0.5f,0.0f},{0.5f,0.5f,0.0f},{-0.5f,0.5f,0.0f}));
	moon2.shader.load(project::path + "shaders/moon/moon.vert.glsl",
	                  project::path + "shaders/moon/moon.frag.glsl");
	moon2.texture.load_and_initialize_texture_2d_on_gpu(
		project::path + "assets/moon.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
	moon2.material.color = {1.0f, 0.97f, 0.85f};
	moon2.material.phong = {1.0f, 0.0f, 0.0f, 1.0f};
	moon2.model.scaling = 30.0f;

	// Aurora borealis
	aurora_drawable.initialize_data_on_gpu(mesh_primitive_quadrangle(
		{900, -1000,   0}, {900,  1000,   0},
		{900,  1000, 500}, {900, -1000, 500}));
	aurora_drawable.shader.load(
		project::path + "shaders/aurora/aurora.vert.glsl",
		project::path + "shaders/aurora/aurora.frag.glsl");

	// Dragon — four separate mesh parts, vertex-colored, no texture
	{
		std::string dp  = project::path + "assets/dragon/";
		std::string tp  = dp + "textures/";
		auto load_part = [&](mesh_drawable& d, std::string const& obj, std::string const& tex) {
			d.initialize_data_on_gpu(mesh_load_file_obj(dp + obj + ".obj"));
			d.texture.load_and_initialize_texture_2d_on_gpu(tp + tex + "_baseColor.jpeg");
			d.material.color = {1.0f, 1.0f, 1.0f};
			d.material.phong = {0.3f, 0.7f, 0.15f, 48.0f};
		};
		load_part(dragon_body,       "body",          "material0");
		load_part(dragon_wings,      "wings",         "material01");
		load_part(dragon_wingbone_l, "wingboneL",     "material0");
		load_part(dragon_wingbone_r, "wingboneLRobj", "material0");
		dragon_wings.shader.load(
			project::path + "shaders/dragon/dragon_wings.vert.glsl",
			project::path + "shaders/mesh/mesh.frag.glsl");
	}

	// Cloud layers over mountain peak (600, 0), peak ~z=220-280
	struct cloud_def { float cx,cy,z,sx,sy,alpha; };
	for (auto const& d : std::vector<cloud_def>{
		{600,   0, 145, 420, 380, 1.00f},
		{600,  30, 190, 320, 350, 1.00f},
		{600, -20, 230, 240, 260, 0.96f},
		{600,  10, 165, 360, 330, 0.94f},
	}) {
		mesh_drawable c;
		c.initialize_data_on_gpu(mesh_primitive_quadrangle(
			{d.cx-d.sx, d.cy-d.sy, d.z}, {d.cx+d.sx, d.cy-d.sy, d.z},
			{d.cx+d.sx, d.cy+d.sy, d.z}, {d.cx-d.sx, d.cy+d.sy, d.z}));
		c.shader.load(project::path + "shaders/clouds/clouds.vert.glsl",
		              project::path + "shaders/clouds/clouds.frag.glsl");
		c.material.alpha = d.alpha;
		c.material.phong = {1.0f, 0.0f, 0.0f, 1.0f};
		clouds.push_back(std::move(c));
	}

	was_day = cycle.is_day();

	std::cout << "End function scene_structure::initialize()" << std::endl;
}


void scene_structure::castle_display() {
	int rot_idx = 0;
	for (auto const& c : castles) {
		// Central keep — ground it at actual terrain height
		float center_z = terrain_data.evaluate_height(c.center.x, c.center.y);
		tower0.model.scaling = 6.0f;
		tower0.model.scaling_xyz = {1.0f, 1.0f, 1.0f};
		tower0.model.translation = {c.center.x, c.center.y, center_z};
		draw(tower0, environment);
		roof0.model.set_rotation(rotation_axis_angle(vec3(0,0,1), random_rotation[rot_idx++ % nombre_rotations]));
		roof0.model.scaling = 1.05f; roof2.model.scaling = 1.0f; roof1.model.scaling = 1.0f;
		roof0.model.translation = {c.center.x, c.center.y, center_z + 45.0f};
		roof2.model.translation = {c.center.x, c.center.y, center_z + 45.0f};
		roof1.model.translation = {c.center.x, c.center.y, center_z + 45.0f};
		draw(roof0, environment); draw(roof2, environment); draw(roof1, environment);

		int n = (int)c.verts.size();

		// Pre-compute terrain heights for all vertices
		std::vector<float> vx(n), vy(n), vz(n);
		for (int i = 0; i < n; i++) {
			float angle = c.verts[i] * 2.0f * Pi / c.sides;
			vx[i] = c.center.x + c.radius * std::cos(angle);
			vy[i] = c.center.y + c.radius * std::sin(angle);
			vz[i] = terrain_data.evaluate_height(vx[i], vy[i]);
		}

		// Compute each tower's needed top: reach the highest adjacent terrain + 20 (at least az+28)
		std::vector<float> tower_tops(n);
		for (int i = 0; i < n; i++) {
			int prev = (i - 1 + n) % n, next = (i + 1) % n;
			float needed = std::max(vz[i], std::max(vz[prev], vz[next])) + 20.0f;
			tower_tops[i] = std::max(needed, vz[i] + 28.0f);
		}

		for (int i = 0; i < n; i++) {
			float ax = vx[i], ay = vy[i], az = vz[i];
			float th = tower_tops[i] - az; // world-space tower height

			// Corner tower: radius=4, height stretched to reach adjacent wall top
			tower0.model.translation = {ax, ay, az};
			tower0.model.scaling = 1.0f;
			tower0.model.scaling_xyz = {4.0f, 4.0f, th / 7.0f};
			draw(tower0, environment);
			roof0.model.set_rotation(rotation_axis_angle(vec3(0,0,1), random_rotation[rot_idx++ % nombre_rotations]));
			roof0.model.scaling = 0.78f; roof2.model.scaling = 0.75f; roof1.model.scaling = 0.75f;
			roof0.model.translation = {ax, ay, tower_tops[i] + 3.0f};
			roof2.model.translation = {ax, ay, tower_tops[i] + 3.0f};
			roof1.model.translation = {ax, ay, tower_tops[i] + 3.0f};
			draw(roof0, environment); draw(roof2, environment); draw(roof1, environment);

			// Wall A -> B (next active vertex)
			int j = (i + 1) % n;
			float bx = vx[j], by = vy[j], bz = vz[j];

			float wall_len    = std::sqrt((bx-ax)*(bx-ax) + (by-ay)*(by-ay));
			float wall_angle  = std::atan2(by - ay, bx - ax);
			float wall_bottom = std::min(az, bz) - 10.0f;  // grounded at the lower endpoint
			float wall_height = std::max(az, bz) + 20.0f - wall_bottom;

			// scaling_xyz is applied post-rotation (world axes), so Y must equal X
			wall.model.scaling_xyz = {wall_len, wall_len, wall_height};
			wall.model.set_rotation(rotation_axis_angle(vec3(0,0,1), wall_angle));
			wall.model.translation  = {ax, ay, wall_bottom};
			// Tile bricks by wall dimensions; GL_REPEAT already set on the texture
			float u_tile = wall_len   / 30.0f;
			float v_tile = wall_height / 30.0f;
			wall.vbo_uv.update(numarray<vec2>{{0,0},{u_tile,0},{u_tile,v_tile},{0,v_tile}});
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
	aurora_uniforms.uniform_float["aurora_time"] = timer.t * 0.15f;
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

void scene_structure::jump() {
	cam_zspeed = 1.5f;
}



// This function is called permanently at every new frame
// Note that you should avoid having costly computation and large allocation defined there. This function is mostly used to call the draw() functions on pre-existing data.
void scene_structure::display_frame()
{
	auto apply_gravity = [&](float g, float epsilon){
		auto curpos = player_camera.camera_model.position();
		float floor_z = terrain_data.evaluate_height(curpos.x, curpos.y) + epsilon / 2.f;
		cam_zspeed -= g;
		float new_z = curpos.z + cam_zspeed;
		if (new_z <= floor_z) {
			player_camera.camera_model.position_camera.z = floor_z;
			on_floor = true;
			cam_zspeed = 0.f;
		} else {
			player_camera.camera_model.position_camera.z = new_z;
			on_floor = false;
		}
	};
	// Per-mode speed and physics
	player_camera.translation_speed = creative_mode ? 80.0f : 8.0f;
	if (!creative_mode) {
		apply_gravity(0.15f, 7.f);
	} else {
		cam_zspeed = 0.0f; // no carried velocity in creative
	}

	glfwPollEvents();

	

	// Set the light to the current position of the camera
    camera_projection.aspect_ratio = window.aspect_ratio();
	environment.camera_projection = camera_projection.matrix();
	//environment.camera_view = camera_control.camera_model.matrix_view();
	environment.camera_view = player_camera.camera_model.matrix_view();
	environment.light = cycle.is_day() ? cycle.sun_direction() * 800.0f : vec3(0, 0, 500);
	// Sun intensity drives global scene brightness [0=night, 1=noon]
	environment.uniform_generic.uniform_float["light_intensity"] = cycle.is_day() ? cycle.sun_intensity() : 0.0f;
	environment.uniform_generic.uniform_float["fog_density"] = fog_density;
	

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

	// Darken day skybox gradually as sun intensity drops (night skybox is already dark)
	{
		float li = environment.uniform_generic.uniform_float["light_intensity"];
		skybox.alpha_color_blending = was_day ? (1.0f - li) * 0.55f : 0.0f;
		skybox.color_blending = {0.01f, 0.01f, 0.05f};
	}
	// Slow Z rotation, twice as fast at night — accumulate so speed change is seamless
	sky_rotation_angle += dt * (cycle.is_day() ? 0.003f : 0.006f);
	skybox.skybox_rotation = rotation_transform::from_axis_angle({0,0,1}, sky_rotation_angle).matrix();

	lake_store();


	glDepthMask(GL_FALSE); // disable depth-buffer writing
	draw(skybox, environment);
	glDepthMask(GL_TRUE);
	
	lake_display();

	// Celestial bodies are self-lit — pin light_intensity=1 so they aren't dimmed at night
	environment.uniform_generic.uniform_float["light_intensity"] = 1.0f;

	// Camera position needed for billboard orientation
	vec3 cam_pos = player_camera.camera_model.position();

	// Sun: gradient billboard facing camera
	{
		vec3 sun_pos = cycle.sun_direction() * 800.0f;
		sun_sphere.model.translation = sun_pos;
		sun_sphere.model.set_rotation(rotation_transform::from_vector_transform(
			{0.0f,0.0f,1.0f}, normalize(cam_pos - sun_pos)));
		uniform_generic_structure sun_uniforms;
		sun_uniforms.uniform_float["sun_elevation"] = cycle.sun_intensity();
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE);
		glDepthMask(GL_FALSE);
		draw(sun_sphere, environment, 1, false, sun_uniforms);
		glDepthMask(GL_TRUE);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDisable(GL_BLEND);
	}

	// Moons: fade out at dawn, fade in at dusk
	{
		auto sm = [](float e0, float e1, float x) {
			float t = std::max(0.0f, std::min(1.0f, (x - e0) / (e1 - e0)));
			return t * t * (3.0f - 2.0f * t);
		};
		float t = cycle.time;
		float moon_alpha = std::max(1.0f - sm(0.18f, 0.25f, t), sm(0.75f, 0.82f, t));

		if (moon_alpha > 0.01f) {
			float base = 2.0f * Pi * (t - 0.25f) + Pi;
			vec3 moon1_pos = normalize(vec3{1.0f, std::cos(base),        std::sin(base)})        * 750.0f;
			vec3 moon2_pos = normalize(vec3{0.7f, std::cos(base + 0.9f), std::sin(base + 0.9f)}) * 680.0f;
			// Fade via color scale; saturated tints so the moon isn't just white
			moon1.material.color = vec3{1.0f, 0.65f, 0.40f} * moon_alpha; // Masser: warm reddish-orange
			moon2.material.color = vec3{1.0f, 0.95f, 0.50f} * moon_alpha; // Secunda: yellow
			moon1.model.translation = moon1_pos;
			moon2.model.translation = moon2_pos;
			moon1.model.set_rotation(rotation_transform::from_vector_transform(
				{0.0f,0.0f,1.0f}, normalize(cam_pos - moon1_pos)));
			moon2.model.set_rotation(rotation_transform::from_vector_transform(
				{0.0f,0.0f,1.0f}, normalize(cam_pos - moon2_pos)));
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE);
			glDepthMask(GL_FALSE);
			draw(moon1, environment);
			draw(moon2, environment);
			glDepthMask(GL_TRUE);
			glDisable(GL_BLEND);
		}
	}

	// Restore scene light_intensity for terrain/objects
	environment.uniform_generic.uniform_float["light_intensity"] = cycle.is_day() ? cycle.sun_intensity() : 0.0f;

	// Draw all the shapes
	draw(terrain, environment);
	castle_display();
	tree_display();
	rock_display();

	// Dragon — elliptical orbit around the mountain peak (600, 0)
	{
		// Pi offset → starts at x≈230 (near side, visible from spawn)
		// Non-uniform speed: slower on the near side so the dragon lingers in front
		float raw   = timer.t * 0.038f + Pi;
		float angle = raw + 0.42f * std::sin(raw);
		float a = 370.0f, b = 270.0f;

		vec3 pos = {
			600.0f + a * std::cos(angle),
			         b * std::sin(angle),
			155.0f + 14.0f * std::sin(timer.t * 0.21f)
		};

		// Body orientation: pure Z-axis yaw; +Pi because mesh head faces -X in model space
		vec3 fwd = normalize(vec3(-a * std::sin(angle), b * std::cos(angle), 0.0f));
		rotation_transform body_rot = rotation_transform::from_axis_angle({0,0,1}, std::atan2(fwd.y, fwd.x) + Pi);

		float flap = 0.22f * std::sin(timer.t * 2.6f);
		rotation_transform flap_pos = rotation_transform::from_axis_angle({1,0,0},  flap);
		rotation_transform flap_neg = rotation_transform::from_axis_angle({1,0,0}, -flap);

		auto set_and_draw = [&](mesh_drawable& d, rotation_transform const& rot, float scale = 35.0f) {
			d.model.translation = pos;
			d.model.scaling     = scale;
			d.model.rotation    = rot;
			draw(d, environment);
		};
		set_and_draw(dragon_body,       body_rot, 38.0f);
		set_and_draw(dragon_wingbone_l, body_rot * flap_pos);
		set_and_draw(dragon_wingbone_r, body_rot * flap_neg);

		// Wings membrane: tent deformation via custom vertex shader lifts both ±Y tips together
		dragon_wings.model.translation = pos;
		dragon_wings.model.scaling     = 35.0f;
		dragon_wings.model.rotation    = body_rot;
		{
			uniform_generic_structure wu;
			wu.uniform_float["wing_flap"] = flap;
			draw(dragon_wings, environment, 1, false, wu);
		}
	}

	// Mountain clouds
	{
		uniform_generic_structure u;
		u.uniform_float["cloud_time"] = timer.t * 0.1f;
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
		for (auto& c : clouds)
			draw(c, environment, 1, false, u);
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
	}

	// Aurora borealis at night (additive blending)
	if (!cycle.is_day()) {
		aurora_display();
	}

	if (gui.display_wireframe) {
		draw_wireframe(terrain, environment);
	}

}


void scene_structure::display_gui()
{
	if (ImGui::Button(creative_mode ? "Mode: Creative" : "Mode: Normal"))
		creative_mode = !creative_mode;
	ImGui::Checkbox("Frame", &gui.display_frame);
	ImGui::Checkbox("Wireframe", &gui.display_wireframe);
	char tod_fmt[8];
	snprintf(tod_fmt, sizeof(tod_fmt), "%02d:%02d",
	         (int)(cycle.time * 24.0f) % 24,
	         (int)(cycle.time * 1440.0f) % 60);
	ImGui::SliderFloat("Time", &cycle.time, 0.0f, 1.0f, tod_fmt);
	ImGui::SliderFloat("Time speed", &cycle.speed, 0.0f, 5.0f);
	ImGui::SliderFloat("Fog", &fog_density, 0.0f, 0.005f, "%.4f");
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
	if (!creative_mode && on_floor && glfwGetKey(window.glfw_window, GLFW_KEY_SPACE) == GLFW_PRESS)
		jump();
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