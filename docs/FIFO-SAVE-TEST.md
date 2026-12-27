# FIFO and save/load regression checks

Run on the PS2 build (or emulator) after building the develop branch.

## Queue under load
- Build one reception, one clinic and one ward; hire one doctor and one nurse.
- Let patients accumulate up to MAX_PAT (12). Check that arrivals are not stacked on the same tile and that tickets are served in ascending order within each stage.
- While the first patient is being served, later patients should wait; check that a newly arriving patient does not overtake an older waiting patient.
- Add a second room and staff member. Check that different patients can use separate stations, including while walking.
- Block a room, remove staff, or trigger an outage. Verify waiting patients do not enter broken rooms or get stuck permanently. Check recovery after repair or hiring.

## Save/load
- Save with patients walking, queued, being diagnosed and being treated. Reload and check patient count, tickets, diagnosis confidence, money, reputation, staff and room layout.
- Resume simulation: staff must be assigned again, queues must rebuild, and patients must continue through diagnosis and treatment.
- Repeat with a full hospital and after a room repair. Check for duplicate positions, stuck patients and incorrect queue order.
- Test an older supported save and a corrupted save (keep a backup). A corrupted save should be rejected.

These are manual regression checks, not automated test results.
