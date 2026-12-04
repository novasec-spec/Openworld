class_name CityLayout
extends RefCounted
## Deterministic city plan: a grid of blocks separated by four-lane roads.
##
## Produces pure data (rectangles, transforms, colours) with no nodes, so it can be unit-tested and the same seed
## always yields the same city. CityBuilder turns this data into meshes and collision.
##
## Coordinates: X/Z ground plane, Y up. Road centre lines lie at x = origin.x + k * pitch (and likewise for z).

const ROAD_WIDTH := 14.0  ## 4 lanes of 3.5 m.
const LANE_WIDTH := 3.5
const BLOCK_SIZE := 64.0  ## Block including its sidewalk.
const SIDEWALK := 3.5
const CURB_HEIGHT := 0.15
const FLOOR_HEIGHT := 3.2

enum Kind { BUILDINGS, PARK, PARKING }

const FACADE_COLORS: Array[Color] = [
	Color(0.78, 0.74, 0.66),  # sandstone
	Color(0.62, 0.62, 0.64),  # concrete
	Color(0.55, 0.30, 0.24),  # brick
	Color(0.85, 0.84, 0.80),  # white render
	Color(0.42, 0.50, 0.58),  # blue-grey cladding
	Color(0.70, 0.58, 0.44),  # tan
	Color(0.36, 0.38, 0.42),  # dark glass tower
]

var city_seed := 0
var blocks_x := 0
var blocks_z := 0
var pitch := BLOCK_SIZE + ROAD_WIDTH
var origin := Vector2.ZERO  ## World XZ of the first road centre line intersection.

## {rect: Rect2 (x, z), kind: Kind, district: float 0..1 (1 = downtown)}
var blocks: Array[Dictionary] = []
## {center: Vector3 (base centre, at curb height), size: Vector3, color: Color, block: int}
var buildings: Array[Dictionary] = []
var trees: Array[Transform3D] = []
var lamps: Array[Transform3D] = []
var parked_cars: Array[Transform3D] = []
## Drivable cars waiting for the player, in the parking block next to the spawn point.
var car_spawns: Array[Transform3D] = []
var player_spawn := Vector3.ZERO
var spawn_block := -1


func generate(p_seed: int, p_blocks_x: int, p_blocks_z: int) -> void:
	city_seed = p_seed
	blocks_x = p_blocks_x
	blocks_z = p_blocks_z
	origin = Vector2(-blocks_x * pitch * 0.5, -blocks_z * pitch * 0.5)
	blocks.clear()
	buildings.clear()
	trees.clear()
	lamps.clear()
	parked_cars.clear()
	car_spawns.clear()

	var rng := RandomNumberGenerator.new()
	rng.seed = p_seed

	var center_block := Vector2i(blocks_x / 2, blocks_z / 2)
	var max_dist := Vector2(blocks_x, blocks_z).length() * 0.5
	for bz in blocks_z:
		for bx in blocks_x:
			var rect := block_rect(bx, bz)
			var district := clampf(1.0 - Vector2(bx - center_block.x, bz - center_block.y).length() / max_dist, 0.0, 1.0)
			var kind := Kind.BUILDINGS
			if bx == center_block.x - 1 and bz == center_block.y:
				kind = Kind.PARKING  # Always a car park beside downtown: the player starts here.
			elif bx == center_block.x + 1 and bz == center_block.y - 1:
				kind = Kind.PARK  # Guaranteed central park.
			elif rng.randf() < 0.1:
				kind = Kind.PARK
			blocks.append({"rect": rect, "kind": kind, "district": district})

	for index in blocks.size():
		var block: Dictionary = blocks[index]
		match block.kind:
			Kind.BUILDINGS:
				_place_buildings(index, rng)
			Kind.PARK:
				_place_park(block.rect, rng)
			Kind.PARKING:
				_place_parking(index, rng)
		_place_street_furniture(block, rng)


## The block between road lines bx..bx+1 and bz..bz+1, excluding the road.
func block_rect(bx: int, bz: int) -> Rect2:
	var half_road := ROAD_WIDTH * 0.5
	var x0 := origin.x + bx * pitch + half_road
	var z0 := origin.y + bz * pitch + half_road
	return Rect2(x0, z0, BLOCK_SIZE, BLOCK_SIZE)


## Whole city including the outer ring road.
func extent() -> Rect2:
	var half_road := ROAD_WIDTH * 0.5
	return Rect2(origin.x - half_road, origin.y - half_road, blocks_x * pitch + ROAD_WIDTH, blocks_z * pitch + ROAD_WIDTH)


## Inner area of a block, inside its sidewalk.
static func lot_area(rect: Rect2) -> Rect2:
	return rect.grow(-SIDEWALK)


## Closed loop (clockwise when seen from above, block on the driver's right) along the lane next to a block.
func traffic_loop(block_index: int) -> PackedVector3Array:
	return _loop_around(blocks[block_index].rect.grow(LANE_WIDTH * 0.5), 0.0)


## Closed loop along a block's sidewalk, for pedestrians.
func sidewalk_loop(block_index: int) -> PackedVector3Array:
	return _loop_around(blocks[block_index].rect.grow(-1.7), CURB_HEIGHT)


func _loop_around(rect: Rect2, height: float) -> PackedVector3Array:
	# Order chosen so that the rectangle's centre is on the right of every segment for a -Z-forward heading.
	var p := PackedVector3Array()
	p.append(Vector3(rect.position.x, height, rect.position.y))
	p.append(Vector3(rect.end.x, height, rect.position.y))
	p.append(Vector3(rect.end.x, height, rect.end.y))
	p.append(Vector3(rect.position.x, height, rect.end.y))
	var center := Vector3(rect.get_center().x, height, rect.get_center().y)
	var forward := (p[1] - p[0]).normalized()
	var right := forward.cross(Vector3.UP)
	if right.dot(center - (p[0] + p[1]) * 0.5) < 0.0:
		p.reverse()
	return p


func _place_buildings(block_index: int, rng: RandomNumberGenerator) -> void:
	var block: Dictionary = blocks[block_index]
	var area := lot_area(block.rect)
	var district: float = block.district

	# Downtown blocks sometimes hold a single tower on a plaza.
	if district > 0.75 and rng.randf() < 0.35:
		var size := Vector3(rng.randf_range(24.0, 34.0), 0.0, rng.randf_range(24.0, 34.0))
		size.y = _snap_height(rng.randf_range(70.0, 120.0))
		_add_building(block_index, area.get_center(), size, FACADE_COLORS[6], rng)
		return

	var lots_x := rng.randi_range(2, 3)
	var lots_z := rng.randi_range(2, 3)
	var lot_size := Vector2(area.size.x / lots_x, area.size.y / lots_z)
	for lz in lots_z:
		for lx in lots_x:
			var lot := Rect2(area.position + Vector2(lx * lot_size.x, lz * lot_size.y), lot_size)
			var margin := rng.randf_range(0.8, 2.5)
			var footprint := lot.grow(-margin)
			if footprint.size.x < 6.0 or footprint.size.y < 6.0:
				continue
			var base_height := lerpf(9.0, 55.0, district * district)
			var height := _snap_height(base_height * rng.randf_range(0.6, 1.4))
			var color := FACADE_COLORS[rng.randi_range(0, FACADE_COLORS.size() - 2)]
			_add_building(block_index, footprint.get_center(), Vector3(footprint.size.x, height, footprint.size.y), color, rng)


func _add_building(block_index: int, center_xz: Vector2, size: Vector3, color: Color, rng: RandomNumberGenerator) -> void:
	var tint := rng.randf_range(-0.05, 0.05)
	buildings.append({
		"center": Vector3(center_xz.x, CURB_HEIGHT, center_xz.y),
		"size": size,
		"color": Color(color.r + tint, color.g + tint, color.b + tint),
		"block": block_index,
	})


func _snap_height(height: float) -> float:
	return maxf(2.0, roundf(height / FLOOR_HEIGHT)) * FLOOR_HEIGHT


func _place_park(rect: Rect2, rng: RandomNumberGenerator) -> void:
	var area := lot_area(rect).grow(-2.0)
	var spacing := 9.0
	var x := area.position.x
	while x < area.end.x:
		var z := area.position.y
		while z < area.end.y:
			if rng.randf() < 0.75:
				var pos := Vector3(x + rng.randf_range(-3.0, 3.0), CURB_HEIGHT, z + rng.randf_range(-3.0, 3.0))
				var scale := rng.randf_range(0.8, 1.5)
				trees.append(Transform3D(Basis(Vector3.UP, rng.randf() * TAU).scaled(Vector3.ONE * scale), pos))
			z += spacing
		x += spacing


func _place_parking(block_index: int, rng: RandomNumberGenerator) -> void:
	var area := lot_area(blocks[block_index].rect)
	# Rows of bays facing north/south; cars point along +Z/-Z.
	var bay_width := 2.8
	var rows := [area.position.y + 6.0, area.position.y + 20.0, area.end.y - 20.0, area.end.y - 6.0]
	var free_bays: Array[Transform3D] = []
	for row_index in rows.size():
		var z: float = rows[row_index]
		var facing := 0.0 if row_index % 2 == 0 else PI
		var x := area.position.x + 3.0
		while x < area.end.x - 2.0:
			var bay := Transform3D(Basis(Vector3.UP, facing), Vector3(x, CURB_HEIGHT, z))
			if rng.randf() < 0.55:
				parked_cars.append(bay)
			else:
				free_bays.append(bay)
			x += bay_width

	# Player starts on the sidewalk on the east edge of the car park; drivable cars wait in the middle lane.
	spawn_block = block_index
	var rect: Rect2 = blocks[block_index].rect
	player_spawn = Vector3(rect.end.x - 1.8, CURB_HEIGHT + 0.1, rect.get_center().y)
	var lane_z := area.get_center().y
	for i in 3:
		var pos := Vector3(area.end.x - 8.0 - i * 9.0, CURB_HEIGHT + 0.6, lane_z - 4.0 + i * 4.0)
		car_spawns.append(Transform3D(Basis(Vector3.UP, PI * 0.5), pos))


func _place_street_furniture(block: Dictionary, rng: RandomNumberGenerator) -> void:
	# Street lamps every ~24 m and trees between them, along the curb edge of each sidewalk.
	var rect: Rect2 = block.rect
	var curb := rect.grow(-0.6)
	var edges := [
		[Vector2(curb.position.x, curb.position.y), Vector2(curb.end.x, curb.position.y), PI],
		[Vector2(curb.end.x, curb.position.y), Vector2(curb.end.x, curb.end.y), PI * 0.5],
		[Vector2(curb.end.x, curb.end.y), Vector2(curb.position.x, curb.end.y), 0.0],
		[Vector2(curb.position.x, curb.end.y), Vector2(curb.position.x, curb.position.y), -PI * 0.5],
	]
	var plant_trees: bool = block.kind == Kind.BUILDINGS and block.district < 0.85
	for edge in edges:
		var a: Vector2 = edge[0]
		var b: Vector2 = edge[1]
		var length := a.distance_to(b)
		var steps := int(length / 24.0)
		for i in range(1, steps + 1):
			var t := float(i) / float(steps + 1)
			var p := a.lerp(b, t)
			lamps.append(Transform3D(Basis(Vector3.UP, edge[2]), Vector3(p.x, CURB_HEIGHT, p.y)))
			if plant_trees:
				var tp := a.lerp(b, t + 0.5 / float(steps + 1))
				var scale := rng.randf_range(0.7, 1.0)
				trees.append(Transform3D(Basis(Vector3.UP, rng.randf() * TAU).scaled(Vector3.ONE * scale), Vector3(tp.x, CURB_HEIGHT, tp.y)))
