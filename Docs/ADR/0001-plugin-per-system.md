# ADR 0001: One plugin per gameplay system

**Status:** Accepted (M1)

## Context
An open-world game grows a large number of systems. A single game module leads to long compile times,
accidental coupling and "god classes".

## Decision
Each gameplay system is a runtime plugin under `Plugins/Nova/<System>`, with its own `Build.cs`, public API
folder and tests. Plugins depend on `NovaCore` and engine modules only. The primary game module stays thin.

## Consequences
- Clear ownership and dependency direction, enforced by `Build.cs`.
- Systems can be disabled or tested in isolation.
- Slightly more boilerplate per system (one `.uplugin` and one module file).
