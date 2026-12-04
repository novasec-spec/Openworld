# Architecture

## Principles

1. **A C++ core and a Blueprint layer.** Systems, simulation and anything performance-sensitive are in C++. Tuning,
   content wiring and one-off scripting are in Blueprints and Data Assets.
2. **One plugin per gameplay system.** Each system lives in its own plugin under `Plugins/Nova/` and depends
   only on `NovaCore` and engine modules, never on a sibling system.
3. **Event-driven integration.** Systems talk through the gameplay event bus (`UNovaEventSubsystem`) using
   hierarchical gameplay tags. The law system listens on `Nova.Event.Crime`; combat, vehicles and AI broadcast
   specific crimes. No system holds a hard reference to another. See [ADR 0002](ADR/0002-gameplay-event-bus.md).
4. **No unnecessary Tick.** Use timers, events and delegates instead. Components that must tick declare an
   interval and a reason.
5. **Level of detail for the simulation, not only the rendering.** Only actors near the player get full simulation.
   Distant crowds and traffic run as lightweight Mass entities. See [ADR 0003](ADR/0003-mass-for-crowds-and-traffic.md).
6. **Testable by construction.** Logic that doesn't need a world (rules, state machines, scoring) is written as
   plain C++ classes and covered by Automation Spec tests that run headless.

## Module map

| Module | Status | Responsibility | Key technology |
|---|---|---|---|
| `NovaCity` (game) | M1 | Game mode, bootstrapping | — |
| `NovaCore` | M1 | `LogNova`, native tags, event bus, `INovaInteractable` | GameplayTags, subsystems |
| `NovaCharacter` | M1 | Player character, gaits, camera, Enhanced Input, interaction | CharacterMovement, Enhanced Input |
| `NovaWorldSim` | M2 | Time of day, weather, wetness, wind | World subsystem, MPCs, Niagara |
| `NovaVehicles` | M3 | Driving, damage, lights, doors, audio hooks | Chaos Vehicles |
| `NovaAI` | M4 | Pedestrian and police behaviour near the player | StateTree, EQS, AI Perception, Smart Objects |
| `NovaCrowd` / `NovaTraffic` | M4–M5 | Large-scale pedestrians and traffic | Mass Entity, ZoneGraph, Mass LOD |
| `NovaLaw` | M1 core / M6 | Wanted model + subsystem (done); witnesses, dispatch, search (M6) | Event bus, DeveloperSettings, AI Perception |
| `NovaMissions` | Core done / M6 content | Data-driven missions: event-driven objectives, checkpoints, time limits, save state | Primary Data Assets, Asset Manager, event bus |
| `NovaInventory` | M6 | Item definitions, containers | Primary Data Assets |
| `NovaSave` | M6 | Save/load through a per-system serialisation interface | SaveGame |
| `NovaUI` | M6–M7 | HUD, menus, prompts | CommonUI, UMG |
| `NovaAudio` | M7 | Engines, footsteps, ambience, occlusion | MetaSounds, Audio Modulation |

## World

- World Partition with One File Per Actor, Data Layers for time and state variants, and HLODs for distant
  geometry.
- Buildings are Level Instances. Accessible interiors are streamed through Data Layers.
- The PCG framework drives forest and street dressing, so large areas stay editable.
- Nanite for static geometry and foliage that supports it, Lumen for global illumination and reflections, and
  Virtual Shadow Maps. Lower scalability tiers fall back to cheaper techniques, as set out in [Performance](Performance.md).

## Dependency rules

```
NovaCity ──► NovaCharacter ──► NovaCore ──► Engine
             NovaVehicles  ──► NovaCore
             NovaLaw       ──► NovaCore      (never ► NovaVehicles / NovaCharacter)
```

A module that needs to react to another system subscribes to events, or uses an interface defined in `NovaCore`.
