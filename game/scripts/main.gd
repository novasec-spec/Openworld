extends Node3D
## Game bootstrap: builds the city, spawns the player, cars, traffic and pedestrians, and handles entering
## and leaving cars. Everything is generated from code so the whole game is reviewable as text.

const CITY_SEED := 1337
const BLOCKS := Vector2i(7, 7)
const ENTER_DISTANCE := 3.5
const TRAFFIC_COUNT := 26
const PEDESTRIAN_COUNT := 60

var layout := CityLayout.new()
var day_night: DayNight
var city: CityBuilder
var player: Player
var camera_rig: CameraRig
var traffic: Traffic
var pedestrians: Pedestrians
var cars: Array[Car] = []
var current_car: Car
var hud: Hud
var touch: TouchControls


func _ready() -> void:
	layout.generate(CITY_SEED, BLOCKS.x, BLOCKS.y)

	city = CityBuilder.new()
	add_child(city)
	city.build(layout)

	day_night = DayNight.new()
	day_night.city_material = city.building_material
	add_child(day_night)

	player = Player.new()
	player.name = "Player"
	add_child(player)
	player.global_position = layout.player_spawn

	for i in layout.car_spawns.size():
		var car := Car.new(CarModel.PAINTS[(i * 3 + 1) % CarModel.PAINTS.size()])
		car.name = "Car%d" % i
		add_child(car)
		car.global_transform = layout.car_spawns[i]
		cars.append(car)

	var parked := Node3D.new()
	parked.name = "ParkedCars"
	add_child(parked)
	for i in layout.parked_cars.size():
		var body := StaticBody3D.new()
		body.collision_layer = Layers.VEHICLES
		var shape := BoxShape3D.new()
		shape.size = Vector3(1.8, 1.3, 4.3)
		var collision := CollisionShape3D.new()
		collision.shape = shape
		collision.position.y = 0.65
		body.add_child(collision)
		body.add_child(CarModel.make_static_car(CarModel.PAINTS[(i * 5) % CarModel.PAINTS.size()]))
		parked.add_child(body)
		body.global_transform = layout.parked_cars[i]

	camera_rig = CameraRig.new()
	add_child(camera_rig)
	camera_rig.set_target(player, 4.2, 1.6, false)

	traffic = Traffic.new()
	add_child(traffic)
	traffic.setup(layout, TRAFFIC_COUNT, camera_rig)

	pedestrians = Pedestrians.new()
	add_child(pedestrians)
	pedestrians.setup(layout, PEDESTRIAN_COUNT, camera_rig, func() -> Array: return cars)

	var ui := CanvasLayer.new()
	ui.name = "UI"
	add_child(ui)
	hud = Hud.new()
	hud.name = "Hud"
	ui.add_child(hud)
	touch = TouchControls.new()
	touch.name = "TouchControls"
	ui.add_child(touch)


func _process(_delta: float) -> void:
	var prompt := ""
	if current_car == null and nearest_car() != null:
		prompt = "Tap CAR (or press E) to drive"
	var speed := current_car.speed_kmh() if current_car else 0.0
	hud.update_hud(day_night.clock_text(), speed, current_car != null, prompt)


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("interact"):
		toggle_car()


func nearest_car() -> Car:
	var best: Car = null
	var best_distance := ENTER_DISTANCE
	for car in cars:
		var d := car.global_position.distance_to(player.global_position)
		if d < best_distance:
			best = car
			best_distance = d
	return best


func toggle_car() -> void:
	if current_car:
		exit_car()
	else:
		var car := nearest_car()
		if car:
			enter_car(car)


func enter_car(car: Car) -> void:
	current_car = car
	car.driver = player
	player.input_enabled = false
	player.visible = false
	player.process_mode = Node.PROCESS_MODE_DISABLED
	player.collision.disabled = true
	camera_rig.set_target(car, 7.0, 2.4, true)
	touch.driving = true
	touch.queue_redraw()


func exit_car() -> void:
	var car := current_car
	current_car = null
	car.driver = null
	# Step out on the driver's (left) side; fall back to the roof if something is in the way.
	var left := -car.global_transform.basis.x
	var exit_position := car.global_position + left * 1.9 + Vector3.UP * 0.2
	var space := get_world_3d().direct_space_state
	var query := PhysicsRayQueryParameters3D.create(car.global_position + Vector3.UP * 0.6, exit_position + Vector3.UP * 0.4)
	query.exclude = [car.get_rid()]
	if not space.intersect_ray(query).is_empty():
		exit_position = car.global_position + Vector3.UP * 2.0
	player.process_mode = Node.PROCESS_MODE_INHERIT
	player.collision.disabled = false
	player.global_position = exit_position
	player.velocity = Vector3.ZERO
	player.visible = true
	player.input_enabled = true
	camera_rig.set_target(player, 4.2, 1.6, false)
	touch.driving = false
	touch.queue_redraw()
