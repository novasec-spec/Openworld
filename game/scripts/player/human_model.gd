class_name HumanModel
extends Node3D
## Low-poly human (about 1.8 m) built from primitives, with a procedural walk/run cycle.
## Shared by the player and pedestrians; colours vary per person.

const SKIN_TONES: Array[Color] = [
	Color(0.96, 0.80, 0.69), Color(0.87, 0.67, 0.52), Color(0.72, 0.52, 0.38), Color(0.55, 0.38, 0.26), Color(0.36, 0.24, 0.17),
]
const CLOTHES: Array[Color] = [
	Color(0.15, 0.25, 0.45), Color(0.6, 0.12, 0.12), Color(0.2, 0.2, 0.22), Color(0.85, 0.85, 0.82), Color(0.25, 0.45, 0.3),
	Color(0.75, 0.55, 0.2), Color(0.4, 0.3, 0.5), Color(0.1, 0.35, 0.45),
]

var _left_leg: Node3D
var _right_leg: Node3D
var _left_arm: Node3D
var _right_arm: Node3D
var _torso: Node3D
var _phase := 0.0
var _blend := 0.0

static var _material_cache: Dictionary = {}


static func random_look(rng: RandomNumberGenerator) -> Dictionary:
	return {
		"skin": SKIN_TONES[rng.randi_range(0, SKIN_TONES.size() - 1)],
		"shirt": CLOTHES[rng.randi_range(0, CLOTHES.size() - 1)],
		"pants": CLOTHES[rng.randi_range(0, CLOTHES.size() - 1)].darkened(0.35),
		"hair": Color(0.08, 0.06, 0.05).lerp(Color(0.55, 0.4, 0.2), rng.randf() * 0.6),
	}


func _init(look: Dictionary = {}) -> void:
	if look.is_empty():
		look = {"skin": SKIN_TONES[1], "shirt": Color(0.12, 0.3, 0.55), "pants": Color(0.15, 0.15, 0.18), "hair": Color(0.1, 0.07, 0.05)}
	var skin: Color = look.skin
	var shirt: Color = look.shirt
	var pants: Color = look.pants
	var shoes := Color(0.08, 0.08, 0.08)

	_torso = Node3D.new()
	_torso.position = Vector3(0, 0.95, 0)
	add_child(_torso)
	_part(_torso, _capsule(0.2, 0.62), Vector3(0, 0.3, 0), shirt, Vector3(1.05, 1.0, 0.72))
	_part(_torso, _sphere(0.13), Vector3(0, 0.78, 0), skin)  # head
	_part(_torso, _sphere(0.135), Vector3(0, 0.83, -0.015), look.hair, Vector3(1.0, 0.7, 1.0))  # hair cap
	_part(_torso, _capsule(0.05, 0.12), Vector3(0, 0.64, 0), skin)  # neck

	_left_leg = _limb(Vector3(-0.1, 0.95, 0), pants, shoes, 0.085, 0.9, true)
	_right_leg = _limb(Vector3(0.1, 0.95, 0), pants, shoes, 0.085, 0.9, true)
	_left_arm = _limb(Vector3(-0.27, 1.5, 0), shirt, skin, 0.06, 0.66, false)
	_right_arm = _limb(Vector3(0.27, 1.5, 0), shirt, skin, 0.06, 0.66, false)


## Updates the walk cycle. `speed` in m/s.
func animate(speed: float, delta: float) -> void:
	var target_blend := clampf(speed / 4.0, 0.0, 1.0)
	_blend = lerpf(_blend, target_blend, 1.0 - exp(-10.0 * delta))
	_phase = fmod(_phase + delta * (4.0 + speed * 1.6), TAU)
	var swing := sin(_phase) * lerpf(0.0, 0.75, _blend)
	_left_leg.rotation.x = swing
	_right_leg.rotation.x = -swing
	_left_arm.rotation.x = -swing * 0.8
	_right_arm.rotation.x = swing * 0.8
	_torso.position.y = 0.95 + absf(cos(_phase)) * 0.04 * _blend
	_torso.rotation.x = -0.12 * clampf((speed - 4.0) / 4.0, 0.0, 1.0)  # lean into sprints


func _limb(pivot: Vector3, cloth: Color, end_color: Color, radius: float, length: float, is_leg: bool) -> Node3D:
	var joint := Node3D.new()
	joint.position = pivot
	add_child(joint)
	_part(joint, _capsule(radius, length), Vector3(0, -length * 0.5, 0), cloth)
	if is_leg:
		_part(joint, _box(Vector3(0.12, 0.08, 0.26)), Vector3(0, -length - 0.02, 0.05), end_color)
	else:
		_part(joint, _sphere(radius * 1.15), Vector3(0, -length - 0.02, 0), end_color)
	return joint


func _part(parent: Node3D, mesh: Mesh, offset: Vector3, color: Color, scale_factor := Vector3.ONE) -> void:
	var instance := MeshInstance3D.new()
	instance.mesh = mesh
	instance.position = offset
	instance.scale = scale_factor
	instance.material_override = _material(color)
	parent.add_child(instance)


static func _material(color: Color) -> StandardMaterial3D:
	var key := color.to_html()
	if not _material_cache.has(key):
		var m := StandardMaterial3D.new()
		m.albedo_color = color
		m.roughness = 0.8
		_material_cache[key] = m
	return _material_cache[key]


static func _capsule(radius: float, height: float) -> CapsuleMesh:
	var m := CapsuleMesh.new()
	m.radius = radius
	m.height = maxf(height, radius * 2.0)
	m.radial_segments = 8
	m.rings = 2
	return m


static func _sphere(radius: float) -> SphereMesh:
	var m := SphereMesh.new()
	m.radius = radius
	m.height = radius * 2.0
	m.radial_segments = 10
	m.rings = 6
	return m


static func _box(size: Vector3) -> BoxMesh:
	var m := BoxMesh.new()
	m.size = size
	return m
