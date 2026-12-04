class_name CityBuilder
extends Node3D
## Builds meshes and collision for a CityLayout.
##
## Geometry is merged per block (one draw call per material per block) so the renderer can cull blocks outside
## the view, which keeps the city cheap enough for phones. Trees and lamps use MultiMesh instancing.

const ASPHALT := Color(0.16, 0.16, 0.17)
const SIDEWALK := Color(0.58, 0.57, 0.55)
const CURB := Color(0.70, 0.69, 0.66)
const GRASS := Color(0.24, 0.40, 0.18)
const LINE_WHITE := Color(0.92, 0.92, 0.88)
const LINE_YELLOW := Color(0.95, 0.75, 0.2)
const PARKING := Color(0.22, 0.22, 0.23)

const BUILDING_SHADER := preload("res://scripts/world/building.gdshader")

var building_material: ShaderMaterial
var _ground_material: StandardMaterial3D
var _layout: CityLayout


func build(layout: CityLayout) -> void:
	_layout = layout
	building_material = ShaderMaterial.new()
	building_material.shader = BUILDING_SHADER
	_ground_material = StandardMaterial3D.new()
	_ground_material.vertex_color_use_as_albedo = true
	_ground_material.roughness = 0.92

	_build_outskirts()
	_build_roads()
	for index in layout.blocks.size():
		_build_block(index)
	_build_trees()
	_build_lamps()


func _build_outskirts() -> void:
	var st := _begin()
	var ext := _layout.extent()
	MeshKit.add_flat(st, ext.grow(900.0), -0.02, GRASS.darkened(0.15))
	_commit(st, _ground_material, "Outskirts")

	var ground := StaticBody3D.new()
	ground.name = "Ground"
	var shape := CollisionShape3D.new()
	shape.shape = WorldBoundaryShape3D.new()
	ground.add_child(shape)
	add_child(ground)


func _build_roads() -> void:
	var st := _begin()
	var ext := _layout.extent()
	var half := CityLayout.ROAD_WIDTH * 0.5
	# Asphalt covers the whole city footprint; blocks sit on top of it.
	MeshKit.add_flat(st, ext, 0.0, ASPHALT)

	# Lane markings: double yellow centre line and dashed white lane dividers between intersections.
	for k in _layout.blocks_x + 1:
		var x := _layout.origin.x + k * _layout.pitch
		for bz in _layout.blocks_z:
			var z0 := _layout.origin.y + bz * _layout.pitch + half + 2.0
			var z1 := z0 + CityLayout.BLOCK_SIZE - 4.0
			_road_markings(st, Vector2(x, z0), Vector2(x, z1), true)
	for k in _layout.blocks_z + 1:
		var z := _layout.origin.y + k * _layout.pitch
		for bx in _layout.blocks_x:
			var x0 := _layout.origin.x + bx * _layout.pitch + half + 2.0
			var x1 := x0 + CityLayout.BLOCK_SIZE - 4.0
			_road_markings(st, Vector2(x0, z), Vector2(x1, z), false)
	_commit(st, _ground_material, "Roads")


func _road_markings(st: SurfaceTool, a: Vector2, b: Vector2, along_z: bool) -> void:
	var y := 0.01
	var w := 0.15
	var off := CityLayout.LANE_WIDTH
	for side in [-0.18, 0.18]:
		_strip(st, a, b, side, w, y, LINE_YELLOW, along_z)
	var length := a.distance_to(b)
	var dash := 3.0
	var gap := 6.0
	var t := 0.0
	while t + dash < length:
		var p0 := a.lerp(b, t / length)
		var p1 := a.lerp(b, (t + dash) / length)
		_strip(st, p0, p1, -off, w, y, LINE_WHITE, along_z)
		_strip(st, p0, p1, off, w, y, LINE_WHITE, along_z)
		t += dash + gap
	# Crosswalk stripes at both ends.
	for end_point in [a, b]:
		var toward := (b - a).normalized() if end_point == a else (a - b).normalized()
		var base: Vector2 = end_point - toward * 1.0
		for i in 7:
			var lateral := -CityLayout.ROAD_WIDTH * 0.5 + 1.0 + i * 2.0
			var c := base + (Vector2(lateral, 0.0) if along_z else Vector2(0.0, lateral))
			var size := Vector2(1.0, 2.6) if along_z else Vector2(2.6, 1.0)
			MeshKit.add_flat(st, Rect2(c - size * 0.5, size), y, LINE_WHITE)


func _strip(st: SurfaceTool, a: Vector2, b: Vector2, lateral: float, width: float, y: float, color: Color, along_z: bool) -> void:
	var rect: Rect2
	if along_z:
		rect = Rect2(Vector2(a.x + lateral - width * 0.5, minf(a.y, b.y)), Vector2(width, absf(b.y - a.y)))
	else:
		rect = Rect2(Vector2(minf(a.x, b.x), a.y + lateral - width * 0.5), Vector2(absf(b.x - a.x), width))
	MeshKit.add_flat(st, rect, y, color)


func _build_block(index: int) -> void:
	var block: Dictionary = _layout.blocks[index]
	var rect: Rect2 = block.rect
	var h := CityLayout.CURB_HEIGHT
	var block_node := Node3D.new()
	block_node.name = "Block%d" % index
	add_child(block_node)

	# Raised block: sidewalk ring, curb faces, and an interior surface depending on block kind.
	var st := _begin()
	MeshKit.add_box(st, Vector3(rect.get_center().x, h * 0.5, rect.get_center().y), Vector3(rect.size.x, h, rect.size.y), CURB)
	var inner := CityLayout.lot_area(rect)
	match block.kind:
		CityLayout.Kind.PARK:
			MeshKit.add_flat(st, inner, h + 0.005, GRASS)
		CityLayout.Kind.PARKING:
			MeshKit.add_flat(st, inner, h + 0.005, PARKING)
			_parking_lines(st, index)
		_:
			MeshKit.add_flat(st, inner, h + 0.005, SIDEWALK.darkened(0.1))
	MeshKit.add_flat(st, rect, h + 0.002, SIDEWALK)
	_commit(st, _ground_material, "Ground", block_node)

	# Sidewalk collision with sloped edges, so characters walk up the curb and cars can mount it.
	var body := StaticBody3D.new()
	body.name = "Collision"
	block_node.add_child(body)
	var curb_shape := ConvexPolygonShape3D.new()
	var outer := rect.grow(0.35)
	curb_shape.points = PackedVector3Array([
		Vector3(outer.position.x, 0.0, outer.position.y), Vector3(outer.end.x, 0.0, outer.position.y),
		Vector3(outer.end.x, 0.0, outer.end.y), Vector3(outer.position.x, 0.0, outer.end.y),
		Vector3(rect.position.x, h, rect.position.y), Vector3(rect.end.x, h, rect.position.y),
		Vector3(rect.end.x, h, rect.end.y), Vector3(rect.position.x, h, rect.end.y),
	])
	var curb_collision := CollisionShape3D.new()
	curb_collision.shape = curb_shape
	body.add_child(curb_collision)

	# Buildings: one merged mesh for the block, one box collider each, plus rooftop details.
	var bst := _begin()
	var roof := _begin()
	var any_building := false
	for building in _layout.buildings:
		if building.block != index:
			continue
		any_building = true
		var size: Vector3 = building.size
		var base: Vector3 = building.center
		MeshKit.add_box(bst, base + Vector3.UP * size.y * 0.5, size, building.color)
		_rooftop(roof, base + Vector3.UP * size.y, size)
		var shape := BoxShape3D.new()
		shape.size = size
		var collision := CollisionShape3D.new()
		collision.shape = shape
		collision.position = base + Vector3.UP * size.y * 0.5
		body.add_child(collision)
	if any_building:
		_commit(bst, building_material, "Buildings", block_node)
		_commit(roof, _ground_material, "Rooftops", block_node)


func _rooftop(st: SurfaceTool, top: Vector3, size: Vector3) -> void:
	# Parapet and a couple of plant boxes so roofs are not flat slabs.
	var parapet := Color(0.45, 0.45, 0.46)
	var t := 0.35
	MeshKit.add_box(st, top + Vector3(0, 0.45, -size.z * 0.5 + t * 0.5), Vector3(size.x, 0.9, t), parapet)
	MeshKit.add_box(st, top + Vector3(0, 0.45, size.z * 0.5 - t * 0.5), Vector3(size.x, 0.9, t), parapet)
	MeshKit.add_box(st, top + Vector3(-size.x * 0.5 + t * 0.5, 0.45, 0), Vector3(t, 0.9, size.z), parapet)
	MeshKit.add_box(st, top + Vector3(size.x * 0.5 - t * 0.5, 0.45, 0), Vector3(t, 0.9, size.z), parapet)
	var unit := Color(0.66, 0.67, 0.68)
	MeshKit.add_box(st, top + Vector3(size.x * 0.18, 0.9, size.z * 0.12), Vector3(3.0, 1.8, 2.2), unit)
	if size.x > 14.0:
		MeshKit.add_box(st, top + Vector3(-size.x * 0.22, 1.4, -size.z * 0.2), Vector3(2.4, 2.8, 2.4), unit.darkened(0.2))


func _parking_lines(st: SurfaceTool, index: int) -> void:
	var y := CityLayout.CURB_HEIGHT + 0.012
	var area := CityLayout.lot_area(_layout.blocks[index].rect)
	for row_z in [area.position.y + 6.0, area.position.y + 20.0, area.end.y - 20.0, area.end.y - 6.0]:
		var x := area.position.x + 3.0 - 1.4
		while x < area.end.x - 0.6:
			MeshKit.add_flat(st, Rect2(x - 0.06, row_z - 2.6, 0.12, 5.2), y, LINE_WHITE)
			x += 2.8


func _build_trees() -> void:
	if _layout.trees.is_empty():
		return
	var trunk_st := _begin()
	MeshKit.add_cylinder(trunk_st, Vector3.ZERO, 0.18, 2.6, Color(0.33, 0.24, 0.16), 6)
	var trunk_mesh := trunk_st.commit()

	var crown := SphereMesh.new()
	crown.radius = 1.9
	crown.height = 3.4
	crown.radial_segments = 10
	crown.rings = 6
	var leaves := StandardMaterial3D.new()
	leaves.albedo_color = Color(0.20, 0.42, 0.16)
	leaves.roughness = 0.95
	leaves.vertex_color_use_as_albedo = true
	crown.material = leaves

	var crown_transforms: Array[Transform3D] = []
	var rng := RandomNumberGenerator.new()
	rng.seed = _layout.city_seed + 7
	for t in _layout.trees:
		crown_transforms.append(t * Transform3D(Basis.IDENTITY.scaled(Vector3(1.0, rng.randf_range(0.9, 1.25), 1.0)), Vector3(0, 3.6, 0)))
	_multimesh("Trunks", trunk_mesh, _layout.trees, _ground_material)
	var crowns := _multimesh("Crowns", crown, crown_transforms, null, true)
	for i in crown_transforms.size():
		var shade := rng.randf_range(0.75, 1.15)
		crowns.multimesh.set_instance_color(i, Color(shade, shade * rng.randf_range(0.95, 1.08), shade * 0.9))


func _build_lamps() -> void:
	var st := _begin()
	var pole := Color(0.18, 0.19, 0.2)
	MeshKit.add_cylinder(st, Vector3.ZERO, 0.08, 6.0, pole, 6)
	MeshKit.add_box(st, Vector3(0, 5.95, 0.9), Vector3(0.12, 0.12, 1.8), pole)
	MeshKit.add_box(st, Vector3(0, 5.85, 1.75), Vector3(0.35, 0.12, 0.6), Color(0.95, 0.9, 0.75))
	_multimesh("Lamps", st.commit(), _layout.lamps, _ground_material)


func _multimesh(node_name: String, mesh: Mesh, transforms: Array[Transform3D], material: Material, use_colors := false) -> MultiMeshInstance3D:
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_colors = use_colors
	mm.mesh = mesh
	mm.instance_count = transforms.size()
	for i in transforms.size():
		mm.set_instance_transform(i, transforms[i])
	var instance := MultiMeshInstance3D.new()
	instance.name = node_name
	instance.multimesh = mm
	if material:
		instance.material_override = material
	add_child(instance)
	return instance


func _begin() -> SurfaceTool:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	return st


func _commit(st: SurfaceTool, material: Material, node_name: String, parent: Node = self) -> MeshInstance3D:
	var mesh_instance := MeshInstance3D.new()
	mesh_instance.name = node_name
	mesh_instance.mesh = st.commit()
	mesh_instance.material_override = material
	parent.add_child(mesh_instance)
	return mesh_instance
