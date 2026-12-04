shader_type spatial;
// Procedural facades: wall colour from vertex colour, a window grid from world position, and lit windows at night.
// Works in the Compatibility renderer (OpenGL ES 3), which Nova City uses for broad phone support.

uniform vec3 glass_color : source_color = vec3(0.16, 0.22, 0.28);
uniform vec3 window_light : source_color = vec3(1.0, 0.82, 0.55);
uniform float floor_height = 3.2;
uniform float bay_width = 2.6;
uniform float night_factor : hint_range(0.0, 1.0) = 0.0;

varying vec3 world_pos;
varying vec3 world_normal;

void vertex() {
	world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
}

// Sine-free hash: stays stable at the reduced float precision of mobile GPUs.
float hash(vec2 p) {
	vec3 p3 = fract(vec3(p.xyx) * 0.1031);
	p3 += dot(p3, p3.yzx + 33.33);
	return fract((p3.x + p3.y) * p3.z);
}

void fragment() {
	vec3 wall = COLOR.rgb;
	bool wall_face = abs(world_normal.y) < 0.5;
	float along = abs(world_normal.x) > 0.5 ? world_pos.z : world_pos.x;
	vec2 cell = vec2(along / bay_width, (world_pos.y - 0.15) / floor_height);
	vec2 f = fract(cell);
	float window = 0.0;
	if (wall_face && world_pos.y > 3.0) {
		window = step(0.16, f.x) * step(f.x, 0.84) * step(0.28, f.y) * step(f.y, 0.86);
	}
	// Ground floor: shop fronts with large glazing.
	float shop = 0.0;
	if (wall_face && world_pos.y < 3.0 && world_pos.y > 0.5) {
		shop = step(0.08, fract(along / 6.0)) * step(fract(along / 6.0), 0.92) * step(world_pos.y, 2.7);
	}
	float glass = max(window, shop);
	// Subtle floor bands to break up large walls.
	float band = wall_face ? step(0.94, f.y) * 0.08 : 0.0;
	vec3 albedo = mix(wall * (1.0 - band), glass_color, glass);
	ALBEDO = albedo;
	ROUGHNESS = mix(0.85, 0.12, glass);
	METALLIC = glass * 0.25;
	SPECULAR = mix(0.4, 0.7, glass);

	float lit = step(0.62, hash(floor(cell) + floor(world_pos.xz / 40.0) * 17.0));
	EMISSION = glass * night_factor * window_light * (window * lit * 1.6 + shop * 2.2);
}
