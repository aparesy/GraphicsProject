#pragma once


#include "cgp/cgp.hpp"

#include "environment.hpp"
#include "terrain.hpp"
#include "lakeframebuffer.hpp"
#include "objects.hpp"
#include "day_night_cycle.hpp"

using cgp::mesh_drawable;



struct gui_parameters {
	bool display_frame = false;
	bool display_wireframe = false;
};



// The structure of the custom scene
struct scene_structure : cgp::scene_inputs_generic {
	
	// ****************************** //
	// Standard Functions
	// ****************************** //

	void initialize();  // Standard initialization to be called before the animation loop
	void display_frame();     // The frame display to be called within the animation loop
	void display_gui(); // The display of the GUI, also called within the animation loop

	// ****************************** //
	// Context
	// ****************************** //

	// Environment controller (background color, )
	environment_structure environment; 
	// Window where the scene is displayed
	window_structure window; 
	// Storage for inputs status (mouse, keyboard, window dimension)
	input_devices inputs; 
	// Standard GUI element storage
	gui_parameters gui; 

	// Display information at the start of the program
	void display_info();

	// ****************************** //
	// Camera controller
	// ****************************** //

	// Controller of the camera (extrinsic parameters: position/orientation) -- to be adapted to the desired model and behavior
	camera_controller_orbit_euler camera_control; 
	camera_controller_first_person player_camera;

	// The model of camera projection (intrinsic parameters)
	camera_projection_perspective camera_projection;

	
	
	// ****************************** //
	// Elements and shapes of the scene
	// ****************************** //

	mesh_drawable global_frame;          // The standard global frame

	timer_basic timer;
	bool on_floor;
	float cam_zspeed;
	bool creative_mode = false;

	terrain_structure terrain_data;
	mesh_drawable terrain;
	mesh_drawable tree;
	mesh_drawable cube1;
	mesh_drawable cube2;
	mesh_drawable tower0;
	mesh_drawable roof0;
	mesh_drawable roof1;
	mesh_drawable wall;
	mesh_drawable roof2;
	mesh_drawable trunk;
	mesh_drawable branches;
	mesh_drawable foliage;
	mesh_drawable lake;
	lakeframebuffer lake0;
	skybox_drawable skybox;
	float lake_height;
	std::vector<cgp::vec3> castle_position;
	struct castle_t {
		cgp::vec3 center;
		float radius;
		int sides;
		std::vector<int> verts;
	};
	std::vector<castle_t> castles;
	std::vector<cgp::vec3> tree_position;
	std::vector<float> random_rotation;
	struct rock_instance { cgp::vec3 pos; cgp::vec3 scale; float rotation; };
	std::vector<rock_instance> rock_instances;
	mesh_drawable rock;

	day_night_cycle cycle;
	mesh_drawable sun_sphere;
	mesh_drawable moon1;
	mesh_drawable moon2;
	mesh_drawable aurora_drawable;
	std::vector<cgp::mesh_drawable> clouds;
	bool was_day = true;
	float sky_rotation_angle = 0.0f;
	float fog_density = 0.001f;

	mesh_drawable dragon_body;
	mesh_drawable dragon_wings;
	mesh_drawable dragon_wingbone_l;
	mesh_drawable dragon_wingbone_r;

	void rock_display();
	void aurora_display();
	void load_skybox(bool day);
	void castle_display();
	void tree_display();
	void lake_display();
	void lake_store();
	void draw_reflet();

	// ****************************** //
	// Callback functions
	// ****************************** //
	void jump();
	void mouse_move_event();
	void mouse_click_event();
	void keyboard_event();
	void idle_frame();

};





