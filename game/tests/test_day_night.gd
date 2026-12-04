extends RefCounted

var runner


func test_night_and_day() -> void:
	runner.check(DayNight.night_factor_at(12.0) < 0.01, "noon should be day")
	runner.check(DayNight.night_factor_at(0.0) > 0.99, "midnight should be night")
	runner.check(DayNight.sun_elevation_at(12.0) > 0.99, "sun should be high at noon")
	runner.check(DayNight.sun_elevation_at(0.0) < -0.99, "sun should be below at midnight")
	var previous := DayNight.night_factor_at(12.0)
	for h in range(12, 24):
		var n := DayNight.night_factor_at(float(h))
		runner.check(n >= previous - 0.0001, "night factor should grow through the evening (%d h)" % h)
		previous = n
