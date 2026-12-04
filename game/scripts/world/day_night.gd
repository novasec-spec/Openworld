class_name DayNight
extends Node3D
## Day/night cycle: sun direction and colour, sky, fog, ambient light and the city's lit windows.

const DAY_LENGTH_SECONDS := 720.0  ## A full 24 h day takes 12 real minutes.

## Hour of day, 0..24.
var time_of_day := 9.0
var paused := false
var sun: DirectionalLight3D
var environment: Environment
## Building shader whose `night_factor` follows the time of day.
var city_material: ShaderMaterial

var _sky_material: ProceduralSkyMaterial


func _ready() -> void:
	name = "DayNight"
	_sky_material = ProceduralSkyMaterial.new()
	_sky_material.sun_angle_max = 25.0
	var sky := Sky.new()
	sky.sky_material = _sky_material

	environment = Environment.new()
	environment.background_mode = Environment.BG_SKY
	environment.sky = sky
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	environment.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	environment.tonemap_white = 6.0
	environment.fog_enabled = true
	environment.fog_density = 0.0018
	environment.fog_sky_affect = 0.25
	environment.glow_enabled = true
	environment.glow_intensity = 0.6
	environment.glow_bloom = 0.05
	var world_env := WorldEnvironment.new()
	world_env.environment = environment
	add_child(world_env)

	sun = DirectionalLight3D.new()
	sun.name = "Sun"
	sun.shadow_enabled = true
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	sun.directional_shadow_max_distance = 90.0
	sun.shadow_blur = 1.2
	add_child(sun)
	apply()


## 0 in full daylight, 1 at night.
static func night_factor_at(hour: float) -> float:
	var elevation := sun_elevation_at(hour)
	return clampf(1.0 - (elevation + 0.12) / 0.3, 0.0, 1.0)


## Sine of the sun's elevation: 1 at noon, -1 at midnight.
static func sun_elevation_at(hour: float) -> float:
	return sin((hour - 6.0) / 24.0 * TAU)


func _process(delta: float) -> void:
	if paused:
		return
	time_of_day = fmod(time_of_day + delta * 24.0 / DAY_LENGTH_SECONDS, 24.0)
	apply()


func apply() -> void:
	var elevation := sun_elevation_at(time_of_day)
	var night := night_factor_at(time_of_day)
	var angle := asin(clampf(elevation, -1.0, 1.0))
	# Sun travels east -> west, tilted towards the south.
	var azimuth := (time_of_day / 24.0) * TAU
	# At night the same light becomes a dim, bluish moon on the opposite side of the sky.
	var moon := clampf((night - 0.5) * 2.0, 0.0, 1.0)
	if elevation >= 0.0:
		sun.rotation = Vector3(-maxf(angle, 0.05), azimuth + PI * 0.5, 0.0)
	else:
		sun.rotation = Vector3(-maxf(-angle, 0.35), azimuth - PI * 0.5, 0.0)

	var golden := clampf(1.0 - elevation / 0.45, 0.0, 1.0)
	var day_color := Color(1.0, 0.97, 0.9).lerp(Color(1.0, 0.62, 0.35), golden)
	sun.light_color = day_color if elevation >= 0.0 else Color(0.55, 0.65, 0.95)
	sun.light_energy = lerpf(1.25, 0.0, night) if elevation >= 0.0 else 0.28 * moon
	sun.shadow_enabled = sun.light_energy > 0.05

	var top_day := Color(0.28, 0.5, 0.85)
	var horizon_day := Color(0.68, 0.78, 0.9).lerp(Color(0.95, 0.62, 0.42), golden * 0.8)
	var top_night := Color(0.02, 0.03, 0.08)
	var horizon_night := Color(0.1, 0.12, 0.2)
	_sky_material.sky_top_color = top_day.lerp(top_night, night)
	_sky_material.sky_horizon_color = horizon_day.lerp(horizon_night, night)
	_sky_material.ground_horizon_color = _sky_material.sky_horizon_color
	_sky_material.ground_bottom_color = Color(0.1, 0.1, 0.1).lerp(Color(0.01, 0.01, 0.02), night)
	_sky_material.sun_angle_max = 25.0

	environment.ambient_light_energy = lerpf(1.0, 1.6, night)
	environment.fog_light_color = _sky_material.sky_horizon_color
	if city_material:
		city_material.set_shader_parameter("night_factor", night)


## Text clock, e.g. "18:45".
func clock_text() -> String:
	var hours := int(time_of_day)
	var minutes := int((time_of_day - hours) * 60.0)
	return "%02d:%02d" % [hours, minutes]
