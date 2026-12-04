class_name Hud
extends Control
## Heads-up display: clock, speedometer when driving, context prompt, and FPS.

var _clock := Label.new()
var _speed := Label.new()
var _prompt := Label.new()
var _fps := Label.new()


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	for label: Label in [_clock, _speed, _prompt, _fps]:
		label.add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.8))
		label.add_theme_constant_override("outline_size", 6)
		label.mouse_filter = Control.MOUSE_FILTER_IGNORE
		add_child(label)
	_clock.name = "Clock"
	_clock.add_theme_font_size_override("font_size", 30)
	_clock.set_anchors_and_offsets_preset(Control.PRESET_TOP_RIGHT, Control.PRESET_MODE_MINSIZE, 24)
	_clock.grow_horizontal = Control.GROW_DIRECTION_BEGIN
	_speed.name = "Speed"
	_speed.add_theme_font_size_override("font_size", 44)
	_speed.set_anchors_and_offsets_preset(Control.PRESET_CENTER_BOTTOM, Control.PRESET_MODE_MINSIZE, 24)
	_speed.grow_horizontal = Control.GROW_DIRECTION_BOTH
	_speed.grow_vertical = Control.GROW_DIRECTION_BEGIN
	_prompt.name = "Prompt"
	_prompt.add_theme_font_size_override("font_size", 28)
	_prompt.set_anchors_and_offsets_preset(Control.PRESET_CENTER, Control.PRESET_MODE_MINSIZE)
	_prompt.position.y += 120
	_prompt.grow_horizontal = Control.GROW_DIRECTION_BOTH
	_fps.name = "Fps"
	_fps.add_theme_font_size_override("font_size", 18)
	_fps.position = Vector2(16, 12)


func update_hud(clock_text: String, speed_kmh: float, driving: bool, prompt: String) -> void:
	_clock.text = clock_text
	_speed.visible = driving
	_speed.text = "%d km/h" % roundi(absf(speed_kmh))
	_prompt.text = prompt
	_prompt.visible = prompt != ""
	_fps.text = "%d FPS" % Engine.get_frames_per_second()
