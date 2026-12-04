extends RefCounted

var runner


func _square() -> PathFollower:
	return PathFollower.new(PackedVector3Array([Vector3(0, 0, 0), Vector3(10, 0, 0), Vector3(10, 0, 10), Vector3(0, 0, 10)]))


func test_length_and_positions() -> void:
	var p := _square()
	runner.check(is_equal_approx(p.total_length, 40.0), "length %f" % p.total_length)
	runner.check(p.position_at(5.0).is_equal_approx(Vector3(5, 0, 0)), "pos 5: %s" % p.position_at(5.0))
	runner.check(p.position_at(15.0).is_equal_approx(Vector3(10, 0, 5)), "pos 15: %s" % p.position_at(15.0))
	runner.check(p.position_at(45.0).is_equal_approx(Vector3(5, 0, 0)), "wrap: %s" % p.position_at(45.0))
	runner.check(p.position_at(-5.0).is_equal_approx(Vector3(0, 0, 5)), "negative: %s" % p.position_at(-5.0))


func test_advance_wraps_both_ways() -> void:
	var p := _square()
	p.advance(38.0)
	p.advance(4.0)
	runner.check(is_equal_approx(p.distance, 2.0), "forward wrap %f" % p.distance)
	p.advance(-5.0)
	runner.check(is_equal_approx(p.distance, 37.0), "backward wrap %f" % p.distance)


func test_heading_follows_path() -> void:
	var p := _square()
	p.distance = 3.0
	runner.check(p.heading(1.0).dot(Vector3.RIGHT) > 0.99, "heading %s" % p.heading(1.0))
	p.distance = 13.0
	runner.check(p.heading(1.0).dot(Vector3.BACK) > 0.99, "heading %s" % p.heading(1.0))
