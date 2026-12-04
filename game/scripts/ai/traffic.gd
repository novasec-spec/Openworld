class_name Traffic
extends Node3D
## Ambient traffic: cars drive clockwise around blocks in the kerb-side lane (right-hand traffic).
##
## Each car follows its own block loop, so loops never cross. Cars are AnimatableBody3D: they push and collide
## with the player's car physically. They slow down and stop for anything in front of them (another car,
## the player, the player's car) and only run their logic at full rate near the camera.

const CRUISE_SPEED := 11.0  ## m/s (about 40 km/h)
const ACCELERATION := 4.0
const BRAKE_DECEL := 9.0
const SENSE_DISTANCE := 12.0
const ACTIVE_RADIUS := 260.0

var _cars: Array[Dictionary] = []
var _observer: Node3D


func setup(layout: CityLayout, count: int, observer: Node3D) -> void:
	name = "Traffic"
	_observer = observer
	var rng := RandomNumberGenerator.new()
	rng.seed = layout.city_seed + 101
	var candidates: Array[int] = []
	for i in layout.blocks.size():
		if i != layout.spawn_block:
			candidates.append(i)
	for n in count:
		var block := candidates[rng.randi_range(0, candidates.size() - 1)]
		var follower := PathFollower.new(layout.traffic_loop(block), rng.randf() * 200.0)
		var body := AnimatableBody3D.new()
		body.name = "TrafficCar%d" % n
		body.collision_layer = Layers.VEHICLES
		body.collision_mask = 0
		body.sync_to_physics = false
		var shape := BoxShape3D.new()
		shape.size = Vector3(1.8, 1.3, 4.3)
		var collision := CollisionShape3D.new()
		collision.shape = shape
		collision.position = Vector3(0, 0.85, 0)
		body.add_child(collision)
		body.add_child(CarModel.make_static_car(CarModel.PAINTS[rng.randi_range(0, CarModel.PAINTS.size() - 1)]))
		add_child(body)
		var car := {"body": body, "path": follower, "speed": CRUISE_SPEED * rng.randf_range(0.8, 1.1), "current": 0.0}
		_place(car, 1.0)
		_cars.append(car)


func cars() -> Array[Dictionary]:
	return _cars


func _physics_process(delta: float) -> void:
	var observer_pos := _observer.global_position if is_instance_valid(_observer) else Vector3.ZERO
	var space := get_world_3d().direct_space_state
	for car in _cars:
		var body: AnimatableBody3D = car.body
		var far := body.global_position.distance_to(observer_pos) > ACTIVE_RADIUS
		body.visible = not far
		var target_speed: float = car.speed
		if not far and _obstacle_ahead(space, body):
			target_speed = 0.0
		var current: float = car.current
		var rate := ACCELERATION if target_speed > current else BRAKE_DECEL
		car.current = move_toward(current, target_speed, rate * delta)
		(car.path as PathFollower).advance(car.current * delta)
		_place(car, delta)


func _place(car: Dictionary, delta: float) -> void:
	var path: PathFollower = car.path
	var body: AnimatableBody3D = car.body
	var heading := path.heading(5.0)
	var target_basis := Basis.looking_at(heading, Vector3.UP)
	var basis := body.global_transform.basis.orthonormalized().slerp(target_basis, clampf(delta * 6.0, 0.0, 1.0))
	body.global_transform = Transform3D(basis, path.position())


func _obstacle_ahead(space: PhysicsDirectSpaceState3D, body: AnimatableBody3D) -> bool:
	var forward := -body.global_transform.basis.z
	var origin := body.global_position + Vector3.UP * 0.8 + forward * 2.4
	var query := PhysicsRayQueryParameters3D.create(origin, origin + forward * SENSE_DISTANCE,
		Layers.VEHICLES | Layers.PLAYER | Layers.PEDESTRIANS)
	query.exclude = [body.get_rid()]
	return not space.intersect_ray(query).is_empty()
