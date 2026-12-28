# HOSPITAL-PS2 Performance Guardrails

## Phase 1 foundation

This phase adds Q16.16 math, bounded static pools, compile-time size contracts,
a rolling 60-frame profiler data model, draw-call counter API and host tests.
It does not yet migrate live gameplay objects into pools or convert the renderer.
The save layout is unchanged.

## Requested performance budget

| Subsystem | RAM budget | Per-frame ops |
|---|---:|---:|
| World grid | 9 KB | minimal |
| Zones | 512 B | cull test |
| Patients (40 target) | 5 KB | 2,000 |
| Staff (32 target) | 3 KB | 2,500 |
| Rooms (64 target) | 16 KB | 800 |
| Camera | 64 B | 200 |
| Animation | 1 KB ROM | 3,000 |
| Rendering | n/a | 8,000 |
| Audio | 2 KB | 1,000 |
| Profiler | 256 B | 200 |
| TOTALS (design target) | ~37 KB | ~17,700 (5%) |

This is a requested design budget, not measured current usage. The current game
still has 12 patient slots, 8 staff slots and a 16x12 grid.

## Static pool reservation

| Pool | Capacity | Block bytes | Total bytes |
|---|---:|---:|---:|
| Patient | 40 | 64 | 2,560 |
| Staff | 32 | 48 | 1,536 |
| Room | 64 | 128 | 8,192 |
| Item | 256 | 8 | 2,048 |
| Path | 64 | 8 | 512 |
| Announcer | 16 | 8 | 128 |
| **TOTAL** | | | **14,976 bytes** |

Pools are statically allocated and perform no heap allocation. Debug mode reports
pool occupancy and detects double-free/leaks. These pools are not yet wired into
the live gameplay objects; that integration is Phase 2.

## Profiler and draw calls

Eight profiler slots are defined: input, pathfinding, AI, physics, 3D rendering,
2D rendering, audio and idle. Each stores a rolling average over the last 60
samples; samples above 12 ms are flagged. The existing PS2 overlay uses L3
because libpad exposes DualShock 2 controls, not an F1 keyboard key.

The draw-call counter API is present but must be connected to all GS primitive
submission sites before its values can be considered complete. Fine-grained
pathfinding and physics instrumentation likewise requires hooks at the real
call sites; the current frame loop has broader simulation/render phases.

## Fixed-point and float migration

fixedmath provides Q16.16 multiply/divide, integer conversion and 256-entry
sine/cosine lookup tables. Division uses reciprocal constants for integer
divisors 1..16, otherwise a 64-bit fallback. Do not use float — use fix16_t.

Legacy float remains in render3d.c, focus.c and gfx.h. The CI script reports
these occurrences rather than failing the existing develop branch in Phase 1.
Phase 2 will migrate those sites and then enable the strict whole-src grep gate.

## Performance regression test

test_perf runs 600 deterministic host frames with 40 patients, 20 staff and
6 zones. The 500,000 threshold is an operation-count threshold, not EE cycles.
A real EE cycle limit must be measured on the PS2/PCSX2 target: 294.912 MHz
provides about 4.9 million cycles per 60-FPS frame, so 500,000 cycles across
600 frames is not a meaningful hardware budget.
