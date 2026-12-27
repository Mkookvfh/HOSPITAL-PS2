# Balance Pass — December 2026

This pass tunes the existing simulation only. It does not add rooms, staff roles,
diseases, progression tracks, save fields, or new simulation subsystems.

## Main decisions

### Patient demand and capacity
- Arrival interval is now `12 - reputation * 4 / 100 - reception level`, bounded
  to a minimum of 6 simulation ticks.
- Compared with the previous 10-tick baseline and 4-tick floor, early demand is
  less likely to overwhelm a one-clinic/one-ward hospital. Reputation and reception
  upgrades still increase demand, so expansion remains necessary later.
- Event influxes and VIP arrivals remain separate pressure spikes.

### Disease, staff skill, and specialties
- Existing disease severity and diagnosis confidence thresholds remain the
  difficulty drivers.
- Doctor DIAGNOSIS and nurse WARD specialties retain their existing throughput
  benefits. WARD specialty now also reduces treatment failure risk by 3 points.
- Staff happiness now contributes a small amount to assignment priority; skill,
  fatigue, and specialty remain the stronger factors.

### Treatment time, reliability, and rewards
- Existing treatment-time scaling remains intact: disease/severity, room level,
  skill, fatigue, and completed research all matter.
- Failure chance now uses a gentler skill and confidence curve, a slightly higher
  base risk, smaller room-level reduction, and a 30% cap. High fatigue and forced
  low-confidence treatment remain meaningfully risky.
- Skilled staff and room upgrades still improve revenue, but the scaling is
  reduced to avoid runaway income from stacking skill and room levels.
- Cleanliness continues to affect treatment quality, with a softer global swing.

### Staff costs, fatigue, happiness, and training
- Training costs are now 225 for doctors and 180 for nurses (previously 250/200).
- A standard completed training session grants 7 skill (previously 5); research
  upgrades still grant their existing +10/+15 skill.
- Fatigue, rest, support specialty recovery, and the 60-tick payroll cadence are
  unchanged. Happiness now helps determine which idle worker is selected.

### Research and upgrades
- Cure research generation now scales as 1 + ceil(disease index / 2), producing
  1–4 points per cure instead of 1–6. Harder cases remain more valuable, while
  repeated easy cures no longer accelerate room upgrades as quickly.
- Existing project costs, durations, unlock order, and room-upgrade cash/research
  costs are deliberately unchanged. This preserves the established progression
  gates while the demand and reward curves are adjusted around them.

### Comfort, prestige, ghosts, and cleanliness
- Global comfort now gains 6 points per room-upgrade level instead of 8; lounges
  and cleanliness still contribute. This prevents room upgrades alone from
  dominating satisfaction.
- Room prestige continues to reward nearby decor, room size, upgrades, and clean
  condition. The dirty-room penalty now starts at the same dirt threshold used
  for patient dissatisfaction (50 rather than 35).
- Ghost appearance chance is reduced from 20% to 12%, lifetime from 90 to 60
  ticks, and its nearby morale effect occurs every 18 ticks instead of every 12.
- Janitor movement and cleaning strength are unchanged; cleanliness remains a
  meaningful hospital-wide quality factor without being the only determinant.

### Funding and payroll
- Periodic funding is now `80 + reputation / 2 + 15 per earned star`
  (previously `20 + reputation / 2 + 10 per star`).
- Funding remains a baseline contribution, not enough to pay a fully expanded
  payroll by itself. Patient-care income is still required to support expansion.
- Payroll still runs every 60 simulation ticks. A shortfall still consumes the
  available cash and applies the existing staff-happiness and reputation penalty.

## Central tuning
Values shared across systems are in `src/balance.h`. Disease profiles, research
tables, existing event timing, FIFO routing, and save format remain data-compatible.

## Validation checklist
- Build with the repository's normal GitHub Actions workflow.
- Test a fresh hospital through its first 2–3 payroll cycles.
- Test a one-room bottleneck, then expand Clinic/Ward and hire a second worker.
- Compare Routine and Critical cases with low/high skill and matching/non-matching
  nurse specialties.
- Test high dirt with/without a Janitor, decorated/undecorated rooms, and a ghost.
- Test late-game maximum room levels and trained staff to ensure treatment does
  not collapse to zero-time or guaranteed success.
- Confirm old save files load unchanged.
