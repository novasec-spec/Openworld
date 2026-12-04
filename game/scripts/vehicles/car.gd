class_name Car
extends VehicleBody3D
## Drivable car on Godot's raycast vehicle physics.
##
## While `driver` is null the car holds its handbrake. Throttle, brake and steering come from the same input
## actions as walking: forward = accelerate, back = brake then reverse, left/right = steer, jump = handbrake.

const MAX_ENGINE_FORCE := 4200.0
const MAX_REVERSE_FORCE := 2000.0
const MAX_BRAKE := 60.0
const HANDBRAKE := 120.0
const MAX_STEER := 0.55  ## radians at low speed
const STEER_SPEED := 2.4  ## radians per second
const TOP_SPEED_KMH := 160.0

var driver: Node3D = null
var paint := Color.RED
## Test hook: when set (x = steer -1..1, y = throttle -1..1), overrides player input.
var input_override: Variant = null

var _steer := 0.0


func _init(p_paint := Color.RED) -> void:
	paint = p_paint


func _ready() -> void:
	mass = 1250.0
	collision_layer = Layers.VEHICLES
	collision_mask = Layers.WORLD | Layers.VEHICLES | Layers.PLAYER
	center_of_mass_mode = RigidBody3D.CENTER_OF_MASS_MODE_CUSTOM
	center_of_mass = Vector3(0, 0.45, 0)
	angular_damp = 1.0
	continuous_cd = true

	var shape := BoxShape3D.new()
	shape.size = Vector3(1.8, 0.75, 4.3)
	var collision := CollisionShape3D.new()
	collision.shape = shape
	collision.position = Vector3(0, 0.82, 0)
	add_child(collision)
	var cabin_shape := BoxShape3D.new()
	cabin_shape.size = Vector3(1.55, 0.5, 2.1)
	var cabin := CollisionShape3D.new()
	cabin.shape = cabin_shape
	cabin.position = Vector3(0, 1.42, 0.15)
	add_child(cabin)

	var body := MeshInstance3D.new()
	body.name = "Body"
	body.mesh = CarModel.body_mesh(paint)
	add_child(body)

	for i in CarModel.WHEEL_POSITIONS.size():
		var wheel := VehicleWheel3D.new()
		var front := i < 2
		wheel.position = CarModel.WHEEL_POSITIONS[i] + Vector3(0, 0.25, 0)
		wheel.wheel_radius = CarModel.WHEEL_RADIUS
		wheel.wheel_rest_length = 0.28
		wheel.suspension_travel = 0.25
		wheel.suspension_stiffness = 45.0
		wheel.suspension_max_force = 9000.0
		wheel.damping_compression = 0.85
		wheel.damping_relaxation = 1.1
		wheel.wheel_friction_slip = 2.6 if front else 2.4
		wheel.wheel_roll_influence = 0.12
		wheel.use_as_steering = front
		wheel.use_as_traction = not front
		wheel.add_child(CarModel.make_wheel_instance())
		add_child(wheel)


func speed_kmh() -> float:
	return linear_velocity.length() * 3.6


## Signed speed along the car's forward (-Z) axis, in m/s.
func forward_speed() -> float:
	return linear_velocity.dot(-global_transform.basis.z)


func _physics_process(delta: float) -> void:
	var steer_input := 0.0
	var throttle := 0.0
	var handbrake := false
	if input_override != null:
		var v: Vector2 = input_override
		steer_input = v.x
		throttle = v.y
	elif driver != null:
		var input := Input.get_vector("move_left", "move_right", "move_back", "move_forward")
		steer_input = input.x
		throttle = input.y
		handbrake = Input.is_action_pressed("jump")

	# Less steering at speed for stability.
	var speed_factor := clampf(1.0 - absf(forward_speed()) / 45.0, 0.35, 1.0)
	_steer = move_toward(_steer, -steer_input * MAX_STEER * speed_factor, STEER_SPEED * delta)
	steering = _steer

	var fwd := forward_speed()
	engine_force = 0.0
	brake = 0.0
	if driver == null and input_override == null:
		brake = HANDBRAKE
		return

	if throttle > 0.05:
		if fwd < -0.5:
			brake = MAX_BRAKE * throttle
		elif speed_kmh() < TOP_SPEED_KMH:
			# Godot's raycast vehicle drives along +Z for positive engine force; our forward is -Z.
			engine_force = -MAX_ENGINE_FORCE * throttle
	elif throttle < -0.05:
		if fwd > 0.5:
			brake = MAX_BRAKE * -throttle
		else:
			engine_force = MAX_REVERSE_FORCE * -throttle
	else:
		brake = 2.0  # rolling resistance
	if handbrake:
		brake = HANDBRAKE
