# PS2 performance notes

## Limits (source values, not measured FPS)
- W=16, H=12 (192 tiles); MAX_PAT=12, MAX_STAFF=8 per doctor/nurse role, MAX_JANITORS=4 (src/game.h).
- src/fx.c: MAX_FX=24 live effects, AMBIENT_FX_LIMIT=12 slots for ambient puffs. Cure/money effects can use all slots; effects are dropped if full. No gameplay state depends on particles.
- Simulation ticks every 12 frames (6 in fast mode); gameplay timers and FIFO are not skipped under load.
- BFS visits at most W*H tiles per route. Per-route reservation mask is built from active patients, preserving both current and target tile occupancy. Rebuilt for each patient so earlier FIFO moves are visible. No global stale path cache.
- Rendering skips offscreen rooms and actors using the existing generous projection bounds; patient feedback and accessory geometry are also skipped when offscreen. World geometry and GS draw calls remain potential bottlenecks.

## Cost estimates
- Pathfinding: at most 12 routes per simulation tick, each traversing at most 192 tiles and 4 neighbors. Occupancy lookups in BFS now use a tile mask instead of scanning patients at each neighbor. Queue ordering remains ticket-based; insertion sort is O(P^2).
- Staff: fixed arrays of 8 per role; janitors up to 4. Staff assignment and janitor movement can add work; measure with full hospital.
- Rendering: tile geometry, per-character boxes and text/queue feedback can dominate GS submission; offscreen culling is conservative. Camera zoom and full hospital change the workload.
- Effects: at most 24 active particles, ambient spawning restricted to first 12 slots. Effects are cosmetic; no simulation rate changes.

## Validation plan
1. Build the ELF via GitHub Actions; compile success does not prove frame rate.
2. Test on real PS2 or PCSX2 with normal speed, no turbo, no frame skipping, default EE cycle settings; use the same video mode across comparisons. Record FPS and frame time if available, distinguish emulation speed from game frame rate.
3. Fill the hospital with 12 patients, busy Clinic/Ward queues, maximum staff and janitors, cure bursts, events and zoomed-out view. Compare normal and fast mode.
4. Check FIFO order, no overlapping reservations, blocked corridors, patience, staff assignments, janitor cleaning, research and save/load. Check camera edges for popping.
5. Target stable input and roughly 30 FPS as a practical goal, not a measured result. If slow, measure rendering vs simulation before lowering cosmetic detail further. Do not skip critical queue or treatment updates.
