class_name CarModel
extends RefCounted
## Builds a low-poly sedan mesh. The car faces -Z (Godot's forward), is about 4.4 m long, and its origin is on
## the ground between the axles. Two surfaces: painted body (vertex colours) and lights (emissive).

const PAINTS: Array[Color] = [
	Color(0.75, 0.08, 0.08), Color(0.08, 0.2, 0.55), Color(0.85, 0.85, 0.83), Color(0.1, 0.1, 0.11),
	Color(0.45, 0.47, 0.5), Color(0.9, 0.6, 0.1), Color(0.12, 0.38, 0.22), Color(0.55, 0.12, 0.35),
]
const WHEEL_RADIUS := 0.36
const WHEEL_POSITIONS: Array[Vector3] = [
	Vector3(-0.82, WHEEL_RADIUS, -1.35), Vector3(0.82, WHEEL_RADIUS, -1.35),
	Vector3(-0.82, WHEEL_RADIUS, 1.35), Vector3(0.82, WHEEL_RADIUS, 1.35),
]

static var _body_cache: Dictionary = {}
static var _paint_material: StandardMaterial3D
static var _light_material: StandardMaterial3D
static var _wheel_mesh: CylinderMesh


## Car body without wheels; cached per paint colour.
static func body_mesh(paint: Color) -> ArrayMesh:
	var key := paint.to_html()
	if _body_cache.has(key):
		return _body_cache[key]

	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var glass := Color(0.08, 0.1, 0.13)
	var trim := Color(0.06, 0.06, 0.06)
	# Lower body, hood and trunk.
	MeshKit.add_box(st, Vector3(0, 0.62, 0), Vector3(1.82, 0.5, 4.3), paint, Basis.IDENTITY, false)
	MeshKit.add_box(st, Vector3(0, 0.9, -1.55), Vector3(1.78, 0.08, 1.15), paint)  # hood top
	MeshKit.add_box(st, Vector3(0, 0.9, 1.75), Vector3(1.78, 0.08, 0.75), paint)  # trunk lid
	# Cabin: glass greenhouse with painted pillars and roof.
	MeshKit.add_box(st, Vector3(0, 1.17, 0.15), Vector3(1.6, 0.5, 2.15), glass)
	MeshKit.add_box(st, Vector3(0, 1.45, 0.2), Vector3(1.56, 0.07, 1.75), paint)  # roof
	for x in [-0.79, 0.79]:
		for z in [-0.9, 0.2, 1.2]:
			MeshKit.add_box(st, Vector3(x, 1.17, z), Vector3(0.05, 0.52, 0.12), paint)
	# Bumpers, sills and wheel arches.
	MeshKit.add_box(st, Vector3(0, 0.45, -2.17), Vector3(1.84, 0.28, 0.12), trim)
	MeshKit.add_box(st, Vector3(0, 0.45, 2.17), Vector3(1.84, 0.28, 0.12), trim)
	MeshKit.add_box(st, Vector3(-0.92, 0.42, 0), Vector3(0.04, 0.12, 1.9), trim)
	MeshKit.add_box(st, Vector3(0.92, 0.42, 0), Vector3(0.04, 0.12, 1.9), trim)
	for wheel in WHEEL_POSITIONS:
		MeshKit.add_box(st, Vector3(signf(wheel.x) * 0.915, 0.62, wheel.z), Vector3(0.02, 0.5, 0.95), Color(0.03, 0.03, 0.03))
	var body := st.commit()
	body.surface_set_material(0, paint_material())

	# Lights: white headlights at the front (-Z), red tail lights at the back.
	var lights := SurfaceTool.new()
	lights.begin(Mesh.PRIMITIVE_TRIANGLES)
	for x in [-0.62, 0.62]:
		MeshKit.add_box(lights, Vector3(x, 0.72, -2.16), Vector3(0.38, 0.12, 0.04), Color(1.0, 0.97, 0.88))
		MeshKit.add_box(lights, Vector3(x, 0.74, 2.16), Vector3(0.36, 0.1, 0.04), Color(0.9, 0.05, 0.04))
	lights.commit(body)
	body.surface_set_material(1, light_material())

	_body_cache[key] = body
	return body


static func wheel_mesh() -> CylinderMesh:
	if _wheel_mesh == null:
		_wheel_mesh = CylinderMesh.new()
		_wheel_mesh.top_radius = WHEEL_RADIUS
		_wheel_mesh.bottom_radius = WHEEL_RADIUS
		_wheel_mesh.height = 0.24
		_wheel_mesh.radial_segments = 14
		_wheel_mesh.rings = 1
		var rubber := StandardMaterial3D.new()
		rubber.albedo_color = Color(0.07, 0.07, 0.07)
		rubber.roughness = 0.9
		_wheel_mesh.material = rubber
	return _wheel_mesh


## A wheel visual oriented for a wheel whose axle is the X axis.
static func make_wheel_instance() -> MeshInstance3D:
	var wheel := MeshInstance3D.new()
	wheel.mesh = wheel_mesh()
	wheel.rotation.z = PI * 0.5
	return wheel


static func paint_material() -> StandardMaterial3D:
	if _paint_material == null:
		_paint_material = StandardMaterial3D.new()
		_paint_material.vertex_color_use_as_albedo = true
		_paint_material.metallic = 0.45
		_paint_material.roughness = 0.32
	return _paint_material


static func light_material() -> StandardMaterial3D:
	if _light_material == null:
		_light_material = StandardMaterial3D.new()
		_light_material.vertex_color_use_as_albedo = true
		_light_material.emission_enabled = true
		_light_material.emission = Color(1, 1, 1)
		_light_material.emission_energy_multiplier = 0.6
		_light_material.emission_operator = BaseMaterial3D.EMISSION_OP_MULTIPLY
	return _light_material


## Static (non-physics) car: mesh plus wheels. Used for parked and traffic cars.
static func make_static_car(paint: Color) -> Node3D:
	var root := Node3D.new()
	var body := MeshInstance3D.new()
	body.mesh = body_mesh(paint)
	root.add_child(body)
	for pos in WHEEL_POSITIONS:
		var wheel := make_wheel_instance()
		wheel.position = pos
		root.add_child(wheel)
	return root
