class_name MeshKit
extends RefCounted
## Helpers that append geometry with vertex colours to a SurfaceTool.
## Godot treats clockwise triangles as front faces; every helper here emits clockwise winding.

## Face normal -> (u, v) tangents with u.cross(v) == normal.
const _FACES := [
	[Vector3.RIGHT, Vector3.UP, Vector3.BACK],
	[Vector3.LEFT, Vector3.BACK, Vector3.UP],
	[Vector3.UP, Vector3.BACK, Vector3.RIGHT],
	[Vector3.DOWN, Vector3.RIGHT, Vector3.BACK],
	[Vector3.BACK, Vector3.RIGHT, Vector3.UP],
	[Vector3.FORWARD, Vector3.UP, Vector3.RIGHT],
]


## Axis-aligned (optionally rotated) box. `skip_bottom` omits the hidden underside.
static func add_box(st: SurfaceTool, center: Vector3, size: Vector3, color: Color, basis := Basis.IDENTITY, skip_bottom := true) -> void:
	var half := size * 0.5
	for face in _FACES:
		var n: Vector3 = face[0]
		if skip_bottom and n == Vector3.DOWN:
			continue
		var u: Vector3 = face[1] * absf((face[1] as Vector3).dot(half))
		var v: Vector3 = face[2] * absf((face[2] as Vector3).dot(half))
		var c := center + basis * (n * absf(n.dot(half)))
		var a := c + basis * (-u - v)
		var b := c + basis * (u - v)
		var d := c + basis * (u + v)
		var e := c + basis * (-u + v)
		add_quad(st, a, b, d, e, basis * n, color)


## Quad from corners listed counter-clockwise as seen from the front (the side `normal` points to).
static func add_quad(st: SurfaceTool, a: Vector3, b: Vector3, c: Vector3, d: Vector3, normal: Vector3, color: Color) -> void:
	st.set_color(color)
	st.set_normal(normal)
	for p in [a, c, b, a, d, c]:
		st.set_uv(Vector2(p.x + p.z, p.y))
		st.add_vertex(p)


## Horizontal rectangle facing up at height y.
static func add_flat(st: SurfaceTool, rect: Rect2, y: float, color: Color) -> void:
	add_quad(st,
		Vector3(rect.position.x, y, rect.end.y),
		Vector3(rect.end.x, y, rect.end.y),
		Vector3(rect.end.x, y, rect.position.y),
		Vector3(rect.position.x, y, rect.position.y),
		Vector3.UP, color)


## Vertical cylinder (open bottom) with `segments` sides.
static func add_cylinder(st: SurfaceTool, base: Vector3, radius: float, height: float, color: Color, segments := 8) -> void:
	for i in segments:
		var a0 := TAU * i / segments
		var a1 := TAU * (i + 1) / segments
		var p0 := Vector3(cos(a0), 0.0, sin(a0)) * radius
		var p1 := Vector3(cos(a1), 0.0, sin(a1)) * radius
		var n := Vector3(cos((a0 + a1) * 0.5), 0.0, sin((a0 + a1) * 0.5))
		var up := Vector3.UP * height
		add_quad(st, base + p1, base + p0, base + p0 + up, base + p1 + up, n, color)
		# Top cap triangle.
		st.set_color(color)
		st.set_normal(Vector3.UP)
		for p in [base + up, base + p1 + up, base + p0 + up]:
			st.set_uv(Vector2(p.x, p.z))
			st.add_vertex(p)
