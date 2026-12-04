extends SceneTree
## Renders a few gameplay screenshots (needs a display; use xvfb-run in CI):
## godot --path game --rendering-driver opengl3 --script res://tools/screenshots.gd -- <out_dir>

var _out := "user://screenshots"


func _initialize() -> void:
	var args := OS.get_cmdline_user_args()
	if args.size() > 0:
		_out = args[0]
	DirAccess.make_dir_recursive_absolute(_out)
	_run.call_deferred()


func _frames(n: int) -> void:
	for i in n:
		await process_frame


func _shot(file: String) -> void:
	await RenderingServer.frame_post_draw
	var image := root.get_texture().get_image()
	image.save_png(_out.path_join(file))
	print("saved ", _out.path_join(file))


func _run() -> void:
	root.size = Vector2i(1280, 720)
	var main: Node = load("res://scenes/main.tscn").instantiate()
	root.add_child(main)
	await _frames(90)
	await _shot("01_street_on_foot.png")

	# Look back along the street.
	root.get_node("GameInput").add_look(Vector2(420, 0))
	await _frames(40)
	await _shot("02_street_other_way.png")
	main.day_night.paused = true
	main.day_night.time_of_day = 17.4
	main.day_night.apply()
	await _frames(30)
	await _shot("04_sunset.png")
	main.day_night.time_of_day = 22.5
	main.day_night.apply()
	await _frames(30)
	await _shot("05_night.png")
	main.day_night.time_of_day = 10.0
	main.day_night.apply()

	# Put a car in a traffic lane, pointing along the road, then drive it.
	var car: Car = main.cars[0]
	var lane: PackedVector3Array = main.layout.traffic_loop(main.layout.spawn_block)
	var heading := (lane[1] - lane[0]).normalized()
	car.global_transform = Transform3D(Basis.looking_at(heading, Vector3.UP), lane[0] + heading * 6.0 + Vector3.UP * 0.8)
	car.linear_velocity = Vector3.ZERO
	await _frames(10)
	main.player.global_position = car.global_position - car.global_transform.basis.x * 2.2 + Vector3.UP * 0.3
	await _frames(5)
	main.toggle_car()
	car.input_override = Vector2(0, 1)
	await _frames(25)
	await _shot("03_driving.png")

	quit(0)
