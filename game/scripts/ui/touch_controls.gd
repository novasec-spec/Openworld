class_name TouchControls
extends Control
## On-screen phone controls: a floating joystick on the left of the screen, drag-to-look on the right,
## and round buttons. Everything goes through the normal input actions, so keyboard and touch share one path.

const JOYSTICK_RADIUS := 110.0
const LOOK_SCALE := 1.3  ## Touch drag pixels -> look units (same units as mouse pixels).

var _buttons: Array[Dictionary] = [
	{"action": "jump", "label": "JUMP", "anchor": Vector2(-120, -130), "radius": 62.0},
	{"action": "sprint", "label": "RUN", "anchor": Vector2(-250, -90), "radius": 52.0},
	{"action": "interact", "label": "CAR", "anchor": Vector2(-110, -280), "radius": 52.0},
]
var _stick_finger := -1
var _stick_origin := Vector2.ZERO
var _stick_vector := Vector2.ZERO
var _look_finger := -1
var _look_last := Vector2.ZERO
var _button_fingers := {}  ## finger index -> action
var _font: Font
var driving := false  ## Relabels buttons while in a car.


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_font = ThemeDB.fallback_font


func _button_center(button: Dictionary) -> Vector2:
	return size + (button.anchor as Vector2)


func _button_at(position: Vector2) -> Dictionary:
	for button in _buttons:
		if position.distance_to(_button_center(button)) <= float(button.radius) * 1.15:
			return button
	return {}


func _input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		_on_touch(event as InputEventScreenTouch)
	elif event is InputEventScreenDrag:
		_on_drag(event as InputEventScreenDrag)


func _on_touch(touch: InputEventScreenTouch) -> void:
	if touch.pressed:
		var button := _button_at(touch.position)
		if not button.is_empty():
			_button_fingers[touch.index] = button.action
			Input.action_press(button.action)
		elif touch.position.x < size.x * 0.4 and _stick_finger == -1:
			_stick_finger = touch.index
			_stick_origin = touch.position
			_set_stick(Vector2.ZERO)
		elif _look_finger == -1:
			_look_finger = touch.index
			_look_last = touch.position
	else:
		if _button_fingers.has(touch.index):
			Input.action_release(_button_fingers[touch.index])
			_button_fingers.erase(touch.index)
		if touch.index == _stick_finger:
			_stick_finger = -1
			_set_stick(Vector2.ZERO)
		if touch.index == _look_finger:
			_look_finger = -1
	queue_redraw()


func _on_drag(drag: InputEventScreenDrag) -> void:
	if drag.index == _stick_finger:
		var offset := drag.position - _stick_origin
		if offset.length() > JOYSTICK_RADIUS:  # drag the base along so the stick never "sticks" at the edge
			_stick_origin = drag.position - offset.normalized() * JOYSTICK_RADIUS
			offset = drag.position - _stick_origin
		_set_stick(offset / JOYSTICK_RADIUS)
		queue_redraw()
	elif drag.index == _look_finger:
		GameInput.add_look((drag.position - _look_last) * LOOK_SCALE)
		_look_last = drag.position


func _set_stick(v: Vector2) -> void:
	_stick_vector = v.limit_length(1.0)
	_set_axis("move_left", "move_right", _stick_vector.x)
	_set_axis("move_forward", "move_back", _stick_vector.y)
	# Pushing the stick all the way out runs when on foot.
	if not driving and not _button_fingers.values().has("sprint"):
		if _stick_vector.length() > 0.95:
			Input.action_press("sprint")
		else:
			Input.action_release("sprint")


func _set_axis(negative: String, positive: String, value: float) -> void:
	if value < -0.15:
		Input.action_press(negative, -value)
		Input.action_release(positive)
	elif value > 0.15:
		Input.action_press(positive, value)
		Input.action_release(negative)
	else:
		Input.action_release(negative)
		Input.action_release(positive)


func _draw() -> void:
	if _stick_finger != -1:
		draw_circle(_stick_origin, JOYSTICK_RADIUS, Color(1, 1, 1, 0.12))
		draw_arc(_stick_origin, JOYSTICK_RADIUS, 0.0, TAU, 48, Color(1, 1, 1, 0.35), 3.0)
		draw_circle(_stick_origin + _stick_vector * JOYSTICK_RADIUS, 44.0, Color(1, 1, 1, 0.45))
	else:
		var hint := Vector2(size.x * 0.17, size.y - 170.0)
		draw_arc(hint, JOYSTICK_RADIUS * 0.7, 0.0, TAU, 48, Color(1, 1, 1, 0.18), 3.0)
	for button in _buttons:
		var center := _button_center(button)
		var pressed: bool = _button_fingers.values().has(button.action)
		draw_circle(center, button.radius, Color(0.05, 0.08, 0.12, 0.55 if pressed else 0.35))
		draw_arc(center, button.radius, 0.0, TAU, 40, Color(1, 1, 1, 0.7 if pressed else 0.4), 3.0)
		var label := _label(button)
		var text_size := _font.get_string_size(label, HORIZONTAL_ALIGNMENT_CENTER, -1, 24)
		draw_string(_font, center + Vector2(-text_size.x * 0.5, 9), label, HORIZONTAL_ALIGNMENT_CENTER, -1, 24,
			Color(1, 1, 1, 0.9))


func _label(button: Dictionary) -> String:
	if driving:
		match button.action:
			"jump": return "BRAKE"
			"sprint": return "BOOST"
			"interact": return "EXIT"
	return button.label


func _notification(what: int) -> void:
	if what == NOTIFICATION_RESIZED:
		queue_redraw()
