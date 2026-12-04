extends RefCounted

var runner


func _layout(seed := 1337) -> CityLayout:
	var layout := CityLayout.new()
	layout.generate(seed, 7, 7)
	return layout


func test_generation_is_deterministic() -> void:
	var a := _layout()
	var b := _layout()
	runner.check(a.buildings.size() == b.buildings.size(), "building count differs")
	for i in mini(a.buildings.size(), b.buildings.size()):
		if not runner.check(a.buildings[i].center == b.buildings[i].center and a.buildings[i].size == b.buildings[i].size,
				"building %d differs" % i):
			return
	runner.check(_layout(99).buildings.size() > 0, "other seed produced no buildings")


func test_city_has_content() -> void:
	var layout := _layout()
	runner.check(layout.blocks.size() == 49, "expected 49 blocks, got %d" % layout.blocks.size())
	runner.check(layout.buildings.size() > 60, "too few buildings: %d" % layout.buildings.size())
	runner.check(layout.trees.size() > 20, "too few trees: %d" % layout.trees.size())
	runner.check(layout.lamps.size() > 50, "too few lamps: %d" % layout.lamps.size())
	runner.check(layout.parked_cars.size() > 5, "too few parked cars: %d" % layout.parked_cars.size())
	runner.check(layout.car_spawns.size() == 3, "expected 3 drivable car spawns")
	var kinds := {}
	for block in layout.blocks:
		kinds[block.kind] = true
	runner.check(kinds.has(CityLayout.Kind.PARK), "no park block")
	runner.check(kinds.has(CityLayout.Kind.PARKING), "no parking block")


func test_buildings_stay_inside_lots_and_do_not_overlap() -> void:
	for seed in [1337, 7, 2024]:
		var layout := _layout(seed)
		for i in layout.buildings.size():
			var b: Dictionary = layout.buildings[i]
			var rect := Rect2(b.center.x - b.size.x * 0.5, b.center.z - b.size.z * 0.5, b.size.x, b.size.z)
			var lot := CityLayout.lot_area(layout.blocks[b.block].rect).grow(0.01)
			if not runner.check(lot.encloses(rect), "seed %d building %d leaves its lot" % [seed, i]):
				return
			runner.check(b.size.y >= CityLayout.FLOOR_HEIGHT * 2.0, "building %d too short" % i)
			for j in range(i + 1, layout.buildings.size()):
				var o: Dictionary = layout.buildings[j]
				var other := Rect2(o.center.x - o.size.x * 0.5, o.center.z - o.size.z * 0.5, o.size.x, o.size.z)
				if not runner.check(not rect.grow(-0.01).intersects(other.grow(-0.01)),
						"seed %d buildings %d and %d overlap" % [seed, i, j]):
					return


func test_spawn_points_are_clear() -> void:
	var layout := _layout()
	var points: Array[Vector3] = [layout.player_spawn]
	for t in layout.car_spawns:
		points.append(t.origin)
	for p in points:
		for b in layout.buildings:
			var rect := Rect2(b.center.x - b.size.x * 0.5, b.center.z - b.size.z * 0.5, b.size.x, b.size.z).grow(1.0)
			if not runner.check(not rect.has_point(Vector2(p.x, p.z)), "spawn %s inside a building" % p):
				return
	runner.check(layout.extent().has_point(Vector2(layout.player_spawn.x, layout.player_spawn.z)), "player spawn outside city")


func test_traffic_drives_on_the_right() -> void:
	var layout := _layout()
	for i in [0, 10, 24, 48]:
		var loop := layout.traffic_loop(i)
		var rect: Rect2 = layout.blocks[i].rect
		var center := Vector3(rect.get_center().x, 0, rect.get_center().y)
		for k in loop.size():
			var a := loop[k]
			var b := loop[(k + 1) % loop.size()]
			var forward := (b - a).normalized()
			var right := forward.cross(Vector3.UP)
			var to_block := (center - (a + b) * 0.5).normalized()
			if not runner.check(right.dot(to_block) > 0.5, "block %d segment %d: block is not on the right" % [i, k]):
				return
			# Lane centre sits on the road, outside the kerb, inside the right-hand half of the road.
			var mid := (a + b) * 0.5
			runner.check(not rect.has_point(Vector2(mid.x, mid.z)), "block %d lane is inside the block" % i)
