# Roadmap and acceptance criteria

Status values: **Not started**, **In progress**, **Written, unverified** (code exists but has not yet been
compiled or tested on a UE machine), **Verified** (compiled, tests pass, evidence attached).

## M1: Foundation

| Item | Status | Acceptance criteria |
|---|---|---|
| Repository hygiene (`.gitignore`, LFS `.gitattributes`, `.editorconfig`, `.clang-format`) | Done | `check_repo.py` passes in CI |
| Project descriptor, targets, game module | Editor target compiles on Linux CI (UE 5.8); game target and warning audit pending | Editor and game targets compile with 0 errors and 0 new warnings |
| NovaCore: log, native tags, event bus, interactable interface | Verified on Linux CI (UE 5.8) | Compiles; `Nova.Core.*` tests pass |
| NovaCharacter: character, gaits, camera, input, interaction | Compiles + tests pass on Linux CI; manual play test pending | Compiles; `Nova.Character.*` tests pass; manual PIE: move, look, jump, sprint, crouch, walk |
| Build, test and package scripts | Written, unverified | `Build.ps1`, `RunTests.ps1` and `Package.ps1` succeed on the dev machine |
| CI: Lint (hosted) | Written | Green on GitHub |
| CI: Build and Test, Package (self-hosted Windows) | Written, manual-only | Green run once a Windows `unreal` runner exists |
| Docs: architecture, ADRs, standards, testing, licences | Done | Reviewed by the project owner |
| CI: Build and Test (Linux container) | Working: compiles and runs all 38 tests | Green run: compile + all `Nova.` tests |
| NovaLaw core: wanted model, settings, subsystem | Verified on Linux CI (UE 5.8) | Compiles; `Nova.Law.*` tests pass |
| NovaMissions core: definitions, run state machine, subsystem, save data | Verified on Linux CI (UE 5.8) | Compiles; `Nova.Missions.*` tests pass |
| Windows dev or build machine | Not available | Needed from M2 for the editor, visuals and packaging (see BuildEnvironment.md) |

## M2: Visual vertical slice
A forest region of about 1 km² (World Partition, PCG vegetation, Megascans terrain materials, river), one
detailed building with an interior, time of day plus a first weather pass, and the third-person character with
Motion Matching locomotion. **Exit criteria:** the performance budget in `Performance.md` is met on High, a
screenshot and video set establishes the visual target, and the functional tests for traversal pass.

## M3: Vehicles
One fully featured car (Chaos Vehicles: suspension, damage, lights, doors, engine audio), entering and exiting
through `INovaInteractable`, and a road section. **Exit:** handling tests on a test track, collision tests, and no
physics explosions over 30 minutes of soak driving.

## M4: Human life
Pedestrians (StateTree, Smart Objects, schedules) near the player and Mass crowds at a distance. **Exit:** 200
agents within the AI budget, and agents cross roads safely in the functional test.

## M5: City
The first city district with streets, traffic (ZoneGraph lanes, signals, parking) and interiors.
**Exit:** streaming has no hitches over 50 ms during a 120 km/h drive.

## M6: Gameplay
Missions (data-driven), law and wanted levels (event-driven, witnesses), inventory, save/load. **Exit:** a
mission plays from start to finish, a crime is witnessed and reported, escape works, and a save/load round trip
passes automated tests.

## M7: Polish
Audio, animation refinement, UI, optimisation, and packaged release builds.

## Missing assets (to be acquired; see AssetLicenses.md)
- Character meshes and animation (MetaHuman, Game Animation Sample): M2
- Terrain, rock, foliage scans (Megascans): M2
- Hero vehicle model with interior (commissioned or licensed, original design): M3
- Vehicle and ambience audio libraries: M3–M7
