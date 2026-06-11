#version 330 core 

// Fragment shader - this code is executed for every pixel/fragment that belongs to a displayed shape
//
// Compute the color using Phong illumination (ambient, diffuse, specular) 
//  There is 3 possible input colors:
//    - fragment_data.color: the per-vertex color defined in the mesh
//    - material.color: the uniform color (constant for the whole shape)
//    - image_texture: color coming from the texture image
//  The color considered is the product of: fragment_data.color x material.color x image_texture
//  The alpha (/transparent) channel is obtained as the product of: material.alpha x image_texture.a
// 

// Inputs coming from the vertex shader
in struct fragment_data
{
    vec3 position; // position in the world space
    vec3 normal;   // normal in the world space
    vec3 color;    // current color on the fragment
    vec2 uv;       // current uv-texture on the fragment

} fragment;

// Output of the fragment shader - output color
layout(location=0) out vec4 FragColor;


// Uniform values that must be send from the C++ code
// ***************************************************** //

uniform sampler2D image_texture;   // rocky texture near mountain
uniform sampler2D snow;
uniform sampler2D rock_terrain;    // flat terrain texture away from mountain


uniform mat4 view;       // View matrix (rigid transform) of the camera - to compute the camera position

uniform vec3 light; // position of the light


// Coefficients of phong illumination model
struct phong_structure {
	float ambient;      
	float diffuse;
	float specular;
	float specular_exponent;
};

// Settings for texture display
struct texture_settings_structure {

	bool use_texture;       // Switch the use of texture on/off
	bool texture_inverse_v; // Reverse the texture in the v component (1-v)
	bool two_sided;         // Display a two-sided illuminated surface (doesn't work on Mac)
};

// Material of the mesh (using a Phong model)
struct material_structure
{
	vec3 color;  // Uniform color of the object
	float alpha; // alpha coefficient

	phong_structure phong;                       // Phong coefficients
	texture_settings_structure texture_settings; // Additional settings for the texture
}; 

uniform material_structure material;
uniform float light_intensity; // [0,1] sun brightness: 0=night, 1=noon
uniform float fog_density;

//function to blend textures
vec4 blendTextures(sampler2D t1, sampler2D t2, vec2 uv, float h, float edge, float range) {
    float blend = smoothstep(edge - range, edge + range, h);
    return mix(texture(t1, uv), texture(t2, uv), blend);
}


void main()
{
	// Compute the position of the center of the camera
	mat3 O = transpose(mat3(view));                   // get the orientation matrix
	vec3 last_col = vec3(view*vec4(0.0, 0.0, 0.0, 1.0)); // get the last column
	vec3 camera_position = -O*last_col;


	// Renormalize normal
	vec3 N = normalize(fragment.normal);

	// Inverse the normal if it is viewed from its back (two-sided surface)
	//  (note: gl_FrontFacing doesn't work on Mac)
	if (material.texture_settings.two_sided && gl_FrontFacing == false) {
		N = -N;
	}

	// Phong coefficient (diffuse, specular)
	// *************************************** //

	// Unit direction toward the light
	vec3 L = normalize(light-fragment.position);

	// Diffuse coefficient
	float diffuse_component = max(dot(N,L),0.0);

	// Specular coefficient
	float specular_component = 0.0;
	if(diffuse_component>0.0){
		vec3 R = reflect(-L,N); // reflection of light vector relative to the normal.
		vec3 V = normalize(camera_position-fragment.position);
		specular_component = pow( max(dot(R,V),0.0), material.phong.specular_exponent );
	}

	// Texture
	// *************************************** //

	// Current uv coordinates
	vec2 uv_image = 4.0f * vec2(fragment.uv.x, fragment.uv.y);
	if(material.texture_settings.texture_inverse_v) {
		uv_image.y = 1.0-uv_image.y;
	}

	// Get the current texture color
	
	vec4 color_image_texture = texture(image_texture, uv_image);
	
	if(material.texture_settings.use_texture == false) {
		color_image_texture=vec4(1.0,1.0,1.0,1.0);
	}

	// Blend base texture: rock_terrain (flat) → image_texture (rocky) near mountain at x=600
	float mountain_dist = abs(fragment.position.x - 600.0);
	float mountain_blend = smoothstep(150.0, 400.0, mountain_dist); // 0=near, 1=far
	vec4 base_tex = mix(texture(image_texture, uv_image), texture(rock_terrain, uv_image), mountain_blend);

	float height = fragment.position[2];
	if (height < -45.0) {
		color_image_texture = base_tex;
	} else if (height < -10.0) {
		float t = smoothstep(-45.0, -10.0, height);
		color_image_texture = mix(base_tex, texture(snow, uv_image), t);
	} else {
		color_image_texture = texture(snow, uv_image);
	}
	/*
	if (material.texture_settings.use_supplementary_texture == false){
		color_image_texture = texture(image_texture, uv_image);
	}
	*/
	
	// Compute Shading
	// *************************************** //

	// Compute the base color of the object based on: vertex color, uniform color, and texture
	vec3 color_object  = fragment.color * material.color * color_image_texture.rgb;

	// Compute the final shaded color using Phong model
	float Ka = material.phong.ambient;
	float Kd = material.phong.diffuse;
	float Ks = material.phong.specular;
	vec3 color_shading = (Ka + Kd * diffuse_component) * color_object + Ks * specular_component * vec3(1.0, 1.0, 1.0);

	// Scale brightness by sun intensity (night=0.08, noon=1.0)
	color_shading *= mix(0.35, 1.0, light_intensity);

	// Exponential distance fog
	float fog_dist = length(camera_position - fragment.position);
	float fog_factor = clamp(exp(-fog_density * fog_dist), 0.0, 1.0);
	vec3 fog_color = mix(vec3(0.05, 0.07, 0.12), vec3(0.72, 0.80, 0.88), light_intensity);
	color_shading = mix(fog_color, color_shading, fog_factor);

	// Cloud-zone fog: dissolve mountain geometry inside the cloud band
	float c_dist   = length(fragment.position.xy - vec2(600.0, 0.0));
	float c_radius = 1.0 - smoothstep(150.0, 310.0, c_dist);
	float c_height = smoothstep(120.0, 158.0, fragment.position.z)
	               * (1.0 - smoothstep(225.0, 258.0, fragment.position.z));
	float cloud_fog = c_radius * c_height;
	vec3  cloud_col = mix(vec3(0.48, 0.50, 0.58), vec3(0.90, 0.92, 0.97), light_intensity);
	cloud_col *= mix(0.35, 1.0, light_intensity);
	color_shading = mix(color_shading, cloud_col, cloud_fog);

	// Output color, with the alpha component
	FragColor = vec4(color_shading, material.alpha * color_image_texture.a);
}