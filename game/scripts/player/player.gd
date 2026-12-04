class_name Player
extends CharacterBody3D
## Third-person player on foot: walk / run / sprint, jump, camera-relative movement.

const WALK_SPEED := 2.0
const RUN_SPEED := 4.8
const SPRINT_SPEED := 7.6
const JUMP_VELOCITY := 4.8
const ACCELERATION := 12.0
const AIR_CONTROL := 0.3

## Camera rig used to make movement camera-relative. Set by the game.
var camera_rig: Node3D
var model: HumanModel
var input_enabled := true
var collision: CollisionShape3D

var _gravity: float = ProjectSettings.get_setting("physics/3d/default_gravity", 9.8)


func _ready() -> void:
	name = "Player"
	collision_layer = Layers.PLAYER
	collision_mask = Layers.WORLD | Layers.VEHICLES
	floor_snap_length = 0.3
	floor_max_angle = deg_to_rad(50.0)

	var shape := CapsuleShape3D.new()
	shape.radius = 0.35
	shape.height = 1.8
	collision = CollisionShape3D.new()
	collision.shape = shape
	collision.position = Vector3(0, 0.9, 0)
	add_child(collision)

	model = HumanModel.new()
	add_child(model)


func horizontal_speed() -> float:
	return Vector2(velocity.x, velocity.z).length()


func _physics_process(delta: float) -> void:
	if not is_on_floor():
		velocity.y -= _gravity * delta

	var input := Vector2.ZERO
	if input_enabled:
		input = Input.get_vector("move_left", "move_right", "move_forward", "move_back")
		if Input.is_action_just_pressed("jump") and is_on_floor():
			velocity.y = JUMP_VELOCITY

	var yaw := camera_rig.global_rotation.y if camera_rig else 0.0
	var forward := Vector3.FORWARD.rotated(Vector3.UP, yaw)
	var right := Vector3.RIGHT.rotated(Vector3.UP, yaw)
	var direction := forward * -input.y + right * input.x
	var strength := clampf(input.length(), 0.0, 1.0)
	if direction.length() > 0.001:
		direction = direction.normalized()

	var top_speed := RUN_SPEED
	if Input.is_action_pressed("sprint") and input_enabled:
		top_speed = SPRINT_SPEED
	elif strength < 0.5:
		top_speed = lerpf(WALK_SPEED, RUN_SPEED, strength * 2.0)
	var target := direction * top_speed * (1.0 if strength > 0.0 else 0.0)

	var control := 1.0 if is_on_floor() else AIR_CONTROL
	var weight := 1.0 - exp(-ACCELERATION * control * delta)
	velocity.x = lerpf(velocity.x, target.x, weight)
	velocity.z = lerpf(velocity.z, target.z, weight)

	move_and_slide()

	var speed := horizontal_speed()
	if speed > 0.3:
		var facing := atan2(velocity.x, velocity.z)
		model.rotation.y = lerp_angle(model.rotation.y, facing, 1.0 - exp(-12.0 * delta))
	model.animate(speed if is_on_floor() else 0.0, delta)
