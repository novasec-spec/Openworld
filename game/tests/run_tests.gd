extends SceneTree
## Headless test runner: godot --headless --path game --script res://tests/run_tests.gd
## Exits with code 0 when every test passes, 1 otherwise. Prints one line per test.

var _failures := 0
var _passes := 0
var _current := ""
var _failed_tests := {}


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	for suite: Script in [
		load("res://tests/test_city_layout.gd"),
		load("res://tests/test_path_follower.gd"),
		load("res://tests/test_day_night.gd"),
		load("res://tests/test_car_physics.gd"),
		load("res://tests/test_main_scene.gd"),
	]:
		var instance: Object = suite.new()
		for method in instance.get_method_list():
			var test_name: String = method.name
			if not test_name.begins_with("test_"):
				continue
			_current = "%s.%s" % [suite.resource_path.get_file().get_basename(), test_name]
			var before := _failures
			instance.set("runner", self)
			await instance.call(test_name)  # awaits coroutine tests; returns immediately for plain ones
			if instance.has_method("cleanup"):
				instance.call("cleanup")
			print(("PASS " if _failures == before else "FAIL ") + _current)
			if _failures == before:
				_passes += 1
	print("\n%d passed, %d failed" % [_passes, _failed_tests.size()])
	quit(0 if _failures == 0 else 1)




func check(condition: bool, message: String) -> bool:
	if not condition:
		_failures += 1
		_failed_tests[_current] = true
		printerr("  [%s] %s" % [_current, message])
	return condition
