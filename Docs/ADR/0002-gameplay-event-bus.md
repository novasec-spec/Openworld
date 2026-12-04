# ADR 0002: Gameplay event bus keyed by gameplay tags

**Status:** Accepted (M1)

## Context
The law system must react to crimes that come from many places: melee, firearms, vehicles, trespass. Missions
must react to interactions, arrivals and kills. Direct references between these systems would couple every
module to every other.

## Decision
`UNovaEventSubsystem` (a game instance subsystem) wraps `FNovaEventBus`, a publish/subscribe bus keyed by
hierarchical gameplay tags. An event on `Nova.Event.Crime.Assault` reaches listeners on that tag and on all of its
parents. Listeners registered with an owner object are dropped automatically when the owner is destroyed.

Alternatives considered: Lyra's GameplayMessageRouter (a sample-project plugin, not an engine module, so it would
mean copying sample code), and direct multicast delegates (coupling).

## Consequences
- Producers and consumers are decoupled, and the core bus is unit-tested without a world.
- Events are synchronous and run on the game thread. If high-frequency producers appear, they will need batching.
