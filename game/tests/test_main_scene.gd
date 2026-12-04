extends RefCounted
## Loads the real main scene, lets it run, then drives the full gameplay loop: walk, enter car, drive, exit.

var runner
var _main: Node


func cleanup() -> void:
	if is_instance_valid(_main):
		_main.queue_free()
	_main = null
	Input.action_release("move_forward")


func _frames(n: int) -> void:
	for i in n:
		await (runner as SceneTree).physics_frame


func test_main_scene_gameplay_loop() -> void:
	var tree := runner as SceneTree
	_main = load("res://scenes/main.tscn").instantiate()
	tree.root.add_child(_main)
	await _frames(60)
	var player: Player = _main.player
	runner.check(player.is_on_floor(), "player not standing on the ground at %s" % player.global_position)
	runner.check(player.global_position.y > -1.0 and player.global_position.y < 2.0, "player height %.2f" % player.global_position.y)
	runner.check(_main.traffic.cars().size() == _main.TRAFFIC_COUNT, "traffic not spawned")

	# Traffic actually moves.
	var traffic_car: Node3D = _main.traffic.cars()[0].body
	var traffic_start := traffic_car.global_position
	await _frames(60)
	runner.check(traffic_car.global_position.distance_to(traffic_start) > 2.0 or not traffic_car.visible,
		"traffic car did not move")

	# Walk forward.
	var start := player.global_position
	Input.action_press("move_forward")
	await _frames(60)
	Input.action_release("move_forward")
	runner.check(player.global_position.distance_to(start) > 2.0, "player did not walk (%.2f m)" % player.global_position.distance_to(start))

	# Teleport next to a car, enter, drive, exit.
	var car: Car = _main.cars[0]
	player.global_position = car.global_position + car.global_transform.basis.x * -2.2 + Vector3.UP * 0.3
	await _frames(10)
	runner.check(_main.nearest_car() == car, "car not detected as nearby")
	_main.toggle_car()
	runner.check(_main.current_car == car, "did not enter car")
	var car_start := car.global_position
	car.input_override = Vector2(0, 1)
	await _frames(120)
	car.input_override = null
	runner.check(car.global_position.distance_to(car_start) > 4.0, "car did not drive (%.2f m)" % car.global_position.distance_to(car_start))
	_main.toggle_car()
	runner.check(_main.current_car == null and player.visible, "did not exit car")
	await _frames(30)
	runner.check(player.global_position.distance_to(car.global_position) < 6.0, "player exited far from the car")
	runner.check(player.global_position.y > -1.0, "player fell through the world after exiting")
