extends Node
## Registers the game's input actions and collects camera "look" input from mouse and touch.
##
## Movement uses standard input actions, so keyboard, gamepad and the on-screen touch controls all drive the
## same code paths. Touch controls press these actions with analog strength.

const ACTIONS := {
	"move_forward": [KEY_W, KEY_UP],
	"move_back": [KEY_S, KEY_DOWN],
	"move_left": [KEY_A, KEY_LEFT],
	"move_right": [KEY_D, KEY_RIGHT],
	"jump": [KEY_SPACE],
	"sprint": [KEY_SHIFT],
	"interact": [KEY_E, KEY_F],
}

## Camera rotation input accumulated since the last consume_look(), in screen pixels.
var _look_delta := Vector2.ZERO


func _ready() -> void:
	for action: String in ACTIONS:
		if not InputMap.has_action(action):
			InputMap.add_action(action, 0.15)
		for key: int in ACTIONS[action]:
			var event := InputEventKey.new()
			event.physical_keycode = key
			InputMap.action_add_event(action, event)


func add_look(delta: Vector2) -> void:
	_look_delta += delta


func consume_look() -> Vector2:
	var delta := _look_delta
	_look_delta = Vector2.ZERO
	return delta


func _unhandled_input(event: InputEvent) -> void:
	# Desktop: hold the right mouse button and move to look around.
	if event is InputEventMouseMotion and Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT):
		_look_delta += (event as InputEventMouseMotion).relative
