class_name Pedestrians
extends Node3D
## Ambient pedestrians walking around blocks on the sidewalk, in both directions, with short pauses.
## They step away from fast vehicles that come close, and are hidden when far from the camera.

const ACTIVE_RADIUS := 140.0
const DODGE_SPEED_KMH := 15.0

var _people: Array[Dictionary] = []
var _observer: Node3D
var _vehicles: Callable


## `vehicles` returns an Array of Node3D vehicles to react to.
func setup(layout: CityLayout, count: int, observer: Node3D, vehicles: Callable) -> void:
	name = "Pedestrians"
	_observer = observer
	_vehicles = vehicles
	var rng := RandomNumberGenerator.new()
	rng.seed = layout.city_seed + 202
	for n in count:
		var block := rng.randi_range(0, layout.blocks.size() - 1)
		var loop := layout.sidewalk_loop(block)
		var path := PathFollower.new(loop, rng.randf() * 240.0)
		var body := CharacterBody3D.new()
		body.name = "Pedestrian%d" % n
		body.collision_layer = Layers.PEDESTRIANS
		body.collision_mask = 0
		var shape := CapsuleShape3D.new()
		shape.radius = 0.3
		shape.height = 1.75
		var collision := CollisionShape3D.new()
		collision.shape = shape
		collision.position = Vector3(0, 0.9, 0)
		body.add_child(collision)
		var model := HumanModel.new(HumanModel.random_look(rng))
		body.add_child(model)
		add_child(body)
		_people.append({
			"body": body, "model": model, "path": path,
			"direction": 1.0 if rng.randf() < 0.5 else -1.0,
			"speed": rng.randf_range(1.1, 1.6), "pause": 0.0, "dodge": Vector3.ZERO,
			"rng_seed": rng.randi(),
		})
		_update_transform(_people[-1], 1.0, 0.0)


func _physics_process(delta: float) -> void:
	var observer_pos := _observer.global_position if is_instance_valid(_observer) else Vector3.ZERO
	var vehicles: Array = _vehicles.call() if _vehicles.is_valid() else []
	for person in _people:
		var body: CharacterBody3D = person.body
		var far := body.global_position.distance_to(observer_pos) > ACTIVE_RADIUS
		body.visible = not far
		var speed := 0.0
		if person.pause > 0.0:
			person.pause -= delta
		else:
			speed = person.speed
			(person.path as PathFollower).advance(speed * delta * person.direction)
			if not far and randf() < delta * 0.03:
				person.pause = randf_range(1.5, 5.0)  # stop to look at a shop window

		var dodge: Vector3 = person.dodge
		if not far:
			var threat := _threat(body.global_position, vehicles)
			if threat != Vector3.ZERO:
				dodge = dodge.lerp(threat * 2.5, 1.0 - exp(-8.0 * delta))
				speed = 4.0
			else:
				dodge = dodge.lerp(Vector3.ZERO, 1.0 - exp(-1.5 * delta))
		person.dodge = dodge
		_update_transform(person, delta, speed)


## Direction to step away from the nearest fast vehicle approaching within 9 m, or zero.
func _threat(position: Vector3, vehicles: Array) -> Vector3:
	for vehicle: Node3D in vehicles:
		if not is_instance_valid(vehicle) or not (vehicle is Car):
			continue
		var car := vehicle as Car
		if car.speed_kmh() < DODGE_SPEED_KMH:
			continue
		var offset := position - car.global_position
		offset.y = 0.0
		if offset.length() < 9.0 and car.linear_velocity.dot(-offset) < 0.0:
			# Step sideways relative to the car's direction of travel.
			var side := car.linear_velocity.cross(Vector3.UP).normalized()
			return side if side.dot(offset) > 0.0 else -side
	return Vector3.ZERO


func _update_transform(person: Dictionary, delta: float, speed: float) -> void:
	var path: PathFollower = person.path
	var body: CharacterBody3D = person.body
	var dodge: Vector3 = person.dodge
	body.global_position = path.position() + dodge
	var heading := path.heading(1.5) * float(person.direction)
	var model: HumanModel = person.model
	model.rotation.y = lerp_angle(model.rotation.y, atan2(heading.x, heading.z), 1.0 - exp(-8.0 * delta))
	model.animate(speed, delta)
