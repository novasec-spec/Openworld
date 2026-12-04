# ADR 0003: Mass Entity for distant crowds and traffic

**Status:** Proposed (to be validated in M4 against the performance budget)

## Context
A believable city needs hundreds of pedestrians and vehicles. Running a full AI controller and a skeletal mesh
actor per agent does not scale.

## Decision
Use Mass Entity, MassCrowd, MassTraffic patterns and ZoneGraph lanes for distant agents, as Epic's City Sample
does. Agents near the player are promoted to full actors driven by StateTree / Behavior Tree, and demoted when
they leave the area. Police and mission-critical NPCs are always full actors.

## Consequences
- AI cost scales with nearby agents, not total agents.
- Promotion and demotion must preserve state (destination, schedule step, alert level).
- Mass is still evolving between engine versions, so its APIs must be checked on each engine upgrade.
