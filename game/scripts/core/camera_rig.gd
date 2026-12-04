class_name CameraRig
extends Node3D
## Third-person orbit camera with collision (SpringArm3D). Drag on the right side of the screen, or hold the
## right mouse button, to look around. When driving it eases back behind the car after a moment.

const LOOK_SENSITIVITY := 0.006
const MIN_PITCH := -1.2
const MAX_PITCH := 0.35

var target: Node3D
var yaw := 0.0
var pitch := -0.22
var follow_height := 1.6
var camera: Camera3D

var _arm: SpringArm3D
var _time_since_look := 10.0
var _auto_align := false


func _ready() -> void:
	name = "CameraRig"
	top_level = true
	_arm = SpringArm3D.new()
	_arm.collision_mask = Layers.WORLD
	_arm.margin = 0.25
	var probe := SphereShape3D.new()
	probe.radius = 0.25
	_arm.shape = probe
	add_child(_arm)
	camera = Camera3D.new()
	camera.fov = 72.0
	camera.near = 0.1
	camera.far = 800.0
	camera.current = true
	_arm.add_child(camera)


## Follow a new target. `distance` is the arm length; `auto_align` re-centres behind the target (vehicles).
func set_target(new_target: Node3D, distance: float, height: float, auto_align: bool) -> void:
	target = new_target
	_arm.spring_length = distance
	follow_height = height
	_auto_align = auto_align
	_arm.clear_excluded_objects()
	if new_target is CollisionObject3D:
		_arm.add_excluded_object((new_target as CollisionObject3D).get_rid())
	if target:
		global_position = target.global_position + Vector3.UP * follow_height


func _process(delta: float) -> void:
	if target == null:
		return
	var look := GameInput.consume_look()
	if look.length_squared() > 0.0:
		_time_since_look = 0.0
		yaw -= look.x * LOOK_SENSITIVITY
		pitch = clampf(pitch - look.y * LOOK_SENSITIVITY, MIN_PITCH, MAX_PITCH)
	else:
		_time_since_look += delta

	if _auto_align and _time_since_look > 1.5:
		# Car forward is -Z; the camera sits behind it when its yaw equals the car's yaw.
		var behind := target.global_rotation.y
		yaw = lerp_angle(yaw, behind, 1.0 - exp(-2.5 * delta))
		pitch = lerpf(pitch, -0.18, 1.0 - exp(-2.0 * delta))

	var goal := target.global_position + Vector3.UP * follow_height
	global_position = global_position.lerp(goal, 1.0 - exp(-14.0 * delta))
	rotation = Vector3(pitch, yaw, 0.0)
