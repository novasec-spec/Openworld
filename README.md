# Nova City

An original open-world city game for Android phones, made with [Godot 4](https://godotengine.org) (free,
open source). Walk the streets, jump into a car and drive through a living city with traffic, pedestrians and a
full day/night cycle. All characters, places and art are original.

## Play it on your phone

1. On your Android phone, open
   **https://github.com/novasec-spec/openworld/releases/latest/download/NovaCity.apk**
   (or the [Releases page](https://github.com/novasec-spec/openworld/releases) and tap `NovaCity.apk`).
2. Open the downloaded file. Android asks once to allow installs from your browser: allow it, then tap
   **Install**.
3. New versions install over the old one the same way; your phone keeps the game up to date only when you
   download the newer APK.

Needs Android 7.0 or newer on a 64-bit phone (almost every phone since 2017).

### Controls

| Touch | Keyboard | Action |
| --- | --- | --- |
| Left side of the screen: drag | W A S D / arrows | Walk, or drive and steer |
| Right side of the screen: drag | Right mouse drag | Look around |
| Push the stick all the way, or **RUN** | Shift | Run (on foot) / boost (in a car) |
| **JUMP** / **BRAKE** | Space | Jump / handbrake |
| **CAR** / **EXIT** | E or F | Get in the nearest car, or get out |

## What is in v0.1

- A procedurally built 7x7-block downtown: towers in the centre, lower buildings further out, a park, a
  parking lot, roads with lane markings and crosswalks, sidewalks, street lamps and trees.
- Third-person character with walk, run and jump, and a collision-aware camera.
- Drivable cars with real suspension physics, steering, braking, handbrake and reverse.
- Traffic that drives in lanes on the right and stops for obstacles, and pedestrians who walk the
  sidewalks and jump out of the way of speeding cars.
- A 12-minute day/night cycle: sunsets, moonlight, and lit office windows and shop fronts at night.
- On-screen touch controls and a HUD with clock and speedometer.

## How it is built

Everything is built and tested by GitHub Actions ([`android.yml`](.github/workflows/android.yml)) on every
push:

1. **Tests**: headless Godot runs [`game/tests`](game/tests): city generation rules, path maths, day/night,
   real car physics (forward, steering, reverse, parking brake) and a full gameplay loop on the real scene
   (walk, enter a car, drive, exit).
2. **Screenshots**: the game is rendered in software and the images are attached to the run and the release.
3. **APK**: Godot exports a signed arm64 APK. Pushes to `main` publish it as a GitHub Release.

The game is generated from code ([`game/scripts`](game/scripts)), so there are no binary assets to download
or license. The earlier Unreal Engine 5 prototype is kept on the
[`archive/unreal-5`](https://github.com/novasec-spec/openworld/tree/archive/unreal-5) branch.

### Run it on a computer (optional)

Install Godot 4.7 and open `game/project.godot`, or from a terminal:

```sh
godot --path game                                               # play
godot --headless --path game --script res://tests/run_tests.gd  # run the tests
```

### Signing

APKs are signed with a public sideload key so updates install over older builds; see
[`game/android/README.md`](game/android/README.md). It is not suitable for the Play Store.
