# Codebase module boundaries

This pass separates responsibilities without changing the shared save-state layout or gameplay rules.

## Core and orchestration
- `game.c`: owns the global `Game` instance, initialization, room-anchor lookup, room counting, and the ordered simulation tick.
- `game.h`: remains the shared state and public game API. Its data structures are unchanged.

## Simulation systems
- `patient.c/.h`: patient arrivals, FIFO queues, diagnosis, treatment, satisfaction and disease data.
- `staff.c/.h`: staff assignment, lounge routing, fatigue, training and specialties.
- `events.c/.h`: timed events, emergencies, outages and deterministic random sequence.
- `economy.c/.h`: research, payroll, reputation, funding, progression and rewards.
- `environment.c/.h`: ghost lifecycle/effects, cleanliness, room comfort/prestige, dirt accumulation and janitor behavior.
- `construction.c/.h`: room footprints, furniture/door validation, map traversal and build/sell/repair actions.

## Dependency guidance
- Keep shared persistent simulation state in `Game`; do not duplicate it in module globals.
- Keep module headers focused on functions consumed by other systems.
- The order inside `game_step` is deliberate; preserve it when changing tick behavior.
- Save serialization remains in `save.c`; save version, fields and serialization order are unchanged.

## Validation checklist
- Build the PS2 ELF with GitHub Actions.
- Confirm FIFO and diagnosis/treatment progression.
- Confirm staff routing/resting and janitor movement.
- Confirm ghost effects and room comfort/prestige.
- Confirm construction validation and existing save/load compatibility.
