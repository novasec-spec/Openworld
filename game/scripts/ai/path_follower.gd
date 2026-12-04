class_name PathFollower
extends RefCounted
## Position along a closed polyline, measured in metres. Pure maths, unit-tested.

var points: PackedVector3Array
var lengths: PackedFloat32Array  ## Cumulative length at the start of each segment.
var total_length := 0.0
var distance := 0.0


func _init(loop: PackedVector3Array, start_distance := 0.0) -> void:
	points = loop
	lengths.resize(points.size())
	total_length = 0.0
	for i in points.size():
		lengths[i] = total_length
		total_length += points[i].distance_to(points[(i + 1) % points.size()])
	distance = fposmod(start_distance, total_length) if total_length > 0.0 else 0.0


func advance(metres: float) -> void:
	if total_length > 0.0:
		distance = fposmod(distance + metres, total_length)


func position_at(d: float) -> Vector3:
	if points.is_empty():
		return Vector3.ZERO
	d = fposmod(d, total_length)
	var i := points.size() - 1
	while i > 0 and lengths[i] > d:
		i -= 1
	var a := points[i]
	var b := points[(i + 1) % points.size()]
	var segment := a.distance_to(b)
	return a if segment <= 0.0 else a.lerp(b, (d - lengths[i]) / segment)


func position() -> Vector3:
	return position_at(distance)


## Smoothed heading: direction towards a point `look_ahead` metres further along, which rounds corners.
func heading(look_ahead: float) -> Vector3:
	var ahead := position_at(distance + look_ahead) - position_at(distance - look_ahead * 0.3)
	ahead.y = 0.0
	return ahead.normalized() if ahead.length() > 0.001 else Vector3.FORWARD
