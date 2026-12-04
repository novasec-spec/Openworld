extends RefCounted
## Drives a real Car on a flat floor in the running physics world and checks it actually goes where the
## controls say: throttle moves it forward (-Z of its own basis), steering right turns it right.

var runner
var _root: Node3D


func _world() -> Node3D:
	_root = Node3D.new()
	var floor_body := StaticBody3D.new()
	var shape := CollisionShape3D.new()
	shape.shape = WorldBoundaryShape3D.new()
	floor_body.add_child(shape)
	_root.add_child(floor_body)
	(runner as SceneTree).root.add_child(_root)
	return _root


func cleanup() -> void:
	if is_instance_valid(_root):
		_root.queue_free()
	_root = null


func _spawn_car(world: Node3D) -> Car:
	var car := Car.new(CarModel.PAINTS[0])
	world.add_child(car)
	car.global_position = Vector3(0, 0.8, 0)
	car.driver = world  # anything non-null releases the handbrake
	return car


func _frames(n: int) -> void:
	for i in n:
		await (runner as SceneTree).physics_frame


func test_throttle_moves_forward() -> void:
	var car := _spawn_car(_world())
	car.input_override = Vector2.ZERO
	await _frames(30)
	var start := car.global_position
	car.input_override = Vector2(0, 1)  # full throttle, no steering
	await _frames(180)
	var moved := car.global_position - start
	var forward := -car.global_transform.basis.z
	runner.check(moved.length() > 5.0, "car barely moved: %.2f m" % moved.length())
	runner.check(moved.normalized().dot(forward) > 0.9, "car moved %s but faces %s" % [moved, forward])
	runner.check(car.forward_speed() > 3.0, "forward_speed %.2f" % car.forward_speed())
	runner.check(car.speed_kmh() > 10.0, "speed %.1f km/h" % car.speed_kmh())


func test_steering_right_turns_right() -> void:
	var car := _spawn_car(_world())
	car.input_override = Vector2.ZERO
	await _frames(30)
	var start_forward := -car.global_transform.basis.z
	car.input_override = Vector2(1, 0.6)  # steer right with throttle
	await _frames(150)
	var forward := -car.global_transform.basis.z
	# Turning right (clockwise seen from above) means the new forward lies to the right of the old one.
	var right := start_forward.cross(Vector3.UP)
	runner.check(forward.dot(right) > 0.2, "steering right turned towards %s (right is %s)" % [forward, right])


func test_reverse_moves_backward() -> void:
	var car := _spawn_car(_world())
	car.input_override = Vector2.ZERO
	await _frames(30)
	var start := car.global_position
	car.input_override = Vector2(0, -1)
	await _frames(150)
	var moved := car.global_position - start
	runner.check(moved.dot(-car.global_transform.basis.z) < -1.0, "reverse moved %s" % moved)
	runner.check(car.forward_speed() < 0.0, "forward_speed in reverse %.2f" % car.forward_speed())


func test_parked_car_holds_still() -> void:
	var car := _spawn_car(_world())
	car.driver = null
	await _frames(120)
	runner.check(car.linear_velocity.length() < 0.3, "parked car drifting %.2f m/s" % car.linear_velocity.length())
