# HOSPITAL-PS2

A PlayStation 2 hospital-management homebrew game built with PS2SDK and gsKit. The `develop` branch combines the modular 3D renderer and research/upgrade foundation from `claude/3d-world` with the gameplay systems ported from `feature/independent-furniture`.

## Build

Every push is intended to run the repository's GitHub Actions build. Download the `HOSPITAL-ELF` artifact from a successful run.

With Docker:

```sh
docker run --rm -v "$PWD":/src -w /src ps2dev/ps2dev:latest sh -c "apk add --no-cache build-base && make"
```

With a local [ps2dev](https://github.com/ps2dev/ps2dev) toolchain (`PS2DEV`, `PS2SDK` and `GSKIT` set):

```sh
make
make clean
```

The output is `HOSPITAL.ELF`. Run it from a homebrew launcher, OPL-compatible setup, or PCSX2.

Run the host-side regression tests with:

```sh
make test
```

These tests cover map traversal, construction validation, FIFO ordering, save fixtures and source contracts. They complement (but do not replace) testing the ELF on PS2 hardware or PCSX2.

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move the world cursor (screen-relative to camera rotation) |
| L1 / R1 | Cycle the build selection: Reception, Clinic, Ward, Lounge, Plant, Bench or Lamp |
| L1 + R1 | Toggle 1×1 / 2×2 room size (Clinic and Ward only) |
| Cross | Build; repair a broken Clinic/Ward when selected |
| Circle | Start demolition confirmation on a room; Circle cancels |
| Cross after Circle | Confirm demolition |
| Square | Cycle 3D camera zoom |
| L2 + D-pad | Pan the 3D camera without moving the cursor |
| L2 / R2 | Rotate the camera when used without the D-pad |
| R3 | Enter / leave room-layout editing |
| Layout mode: L1 / R1 | Select furniture or door tool |
| Layout mode: L2 / R2 | Rotate the selected furniture or door |
| Layout mode: Cross / Circle | Place the selected item / exit layout mode |
| Triangle | Pause / resume simulation |
| Select | Toggle fast simulation |
| Start | Menu: save, load, hire/fire staff, upgrade, train, research, view goals and music |

## Hospital systems

### Patient journey and care

- **Reception → Clinic → Ward:** Reception registers arrivals only. Patients then travel to the Clinic for diagnosis and move to the Ward for treatment. Doctors diagnose; nurses treat. The Clinic is not a treatment room, and the Ward is not used for diagnosis.
- **Diagnosis feedback:** Doctors build a patient's diagnosis-confidence percentage over simulation ticks and complete the disease's required diagnostic steps. When both the confidence threshold and step requirement are met, the patient is marked ready and routed to the Ward. The 3D view shows a blue `DX` indicator and confidence bar/percentage during diagnosis, then a green `READY` indicator before treatment.
- **Forced treatment:** The Start menu can send the oldest patient in the diagnosis queue to treatment before the normal confidence/step requirements are complete. This is a deliberate risk: low-confidence forced cases have a higher treatment-failure chance and show an amber `RISK` indicator.
- **FIFO queues:** Patients receive an increasing ticket when entering each care stage. The oldest eligible patient is routed and served first; a patient already receiving service does not block the next ticket. Reservations prevent two patients from claiming the same waiting/service tile. Queue tickets are saved.
- **Routing and capacity:** BFS pathfinding traverses corridor and passable floor tiles. Rooms are destinations rather than corridor shortcuts. Patients wait on available adjacent floor tiles when a room or qualified staff member is unavailable. The HUD shows Clinic and Ward queue counts; the 3D view shows each waiting patient's queue position.
- **Diseases:** Six data-driven illnesses use the same diagnosis, treatment, satisfaction and reward flow: Routine, Eyebrow Rebellion, Retro Pixelitis, Critical Case, Bouncy Brain Syndrome and Moonlight Fever. Each defines symptoms, treatment text, diagnosis threshold/steps, treatment time, cost, fee, severity and patience drain. All six currently use the Ward for treatment. Research, reputation, room upgrades and the required diagnostic rooms govern which cases can appear.
- **Patient feedback:** Patients have satisfaction and mood states, visual reactions, short speech bubbles and disease-specific visual effects. Long waits, unavailable staff and dirty floors reduce satisfaction. Some angry departures briefly create an angry-scene animation; a departure can also rarely spawn the cute roaming ghost described below.
- **Treatment outcome:** Disease class, severity, staff skill/fatigue, room upgrade, diagnosis confidence and relevant specialty affect treatment time, reliability or reward. Failed treatment displays a retry warning/progress state; successful treatment produces a cash popup and a small bounded sparkle effect.

### Rooms, construction and comfort

- **Room types:** Reception, Clinic, Ward and Staff Lounge are buildable rooms. Plants, benches and lamps are separate decorative floor items.
- **Large rooms:** After earning the first hospital star, Clinics and Wards can be built as 2×2 rooms for four times the normal 1×1 construction cost. Reception and Lounge remain 1×1. Large clinical rooms have interior service stations, a door and passable interior floor tiles.
- **Room layout editing:** Use R3 to enter layout mode. Service stations, plants, benches, lamps and the door can be placed, removed or rotated independently inside a large Clinic/Ward. The layout validator prevents invalid door placement, blocked access and layouts without a usable service station. Occupied rooms cannot be edited or demolished.
- **Build safety and repairs:** A Clinic or Ward requires Reception; a Ward also requires a Clinic. The last Reception is protected while downstream rooms exist. Occupied/reserved tiles cannot be demolished. Demolition requires confirmation. Broken Clinic/Ward equipment is visibly marked and costs 100 cash to repair.
- **Cleanliness:** Patient traffic gradually adds dirt to floor tiles. Dirty waiting areas reduce patient satisfaction and care quality. Cleanliness is shown in the HUD. Hire up to four Janitors; they navigate passable floor tiles to clean dirt and can also remove the roaming ghost.
- **Comfort and prestige:** The HUD and menu show a hospital comfort score based on cleanliness, room upgrade levels and the number of Lounges (up to three contribute). Individual rooms show a prestige score influenced by their upgrade level, nearby decorative tiles, room size, dirt and equipment condition. Prestige near a Lounge improves staff recovery and happiness while resting there.
- **Cute ghost:** An angry patient departure has a small chance to create a friendly-looking roaming ghost. It is a temporary visual/environment event, not a playable character or a death system. While nearby, it can slightly reduce patient satisfaction and staff happiness. Janitors can chase it away.

### Staff and operations

- **Doctors and nurses:** Staff members are tracked individually with skill, fatigue, happiness, salary, training progress and current state (idle, treating, resting or training). The least-fatigued suitable idle worker is preferred. Treatment raises fatigue; idle time and Lounge breaks restore it. Staff at high fatigue automatically rest.
- **Specialties:** Doctors can be assigned General, Diagnosis or Research; nurses can be assigned General, Ward or Support. Diagnosis doctors increase diagnosis-confidence gain. Ward nurses can shorten treatment time. Support nurses recover fatigue faster while idle. Research is a selectable doctor specialty: a Research doctor earns 1 additional research point each time they complete a patient diagnosis.
- **Hiring limits:** Each profession starts with one staff member. The base staffing limit is four doctors and four nurses; permanent stars raise the limit to five, six and then eight per profession. Hiring costs 200 for a doctor and 150 for a nurse. Firing refunds 100 / 75 respectively.
- **Training and payroll:** Training selects the lowest-skilled idle worker, takes 30 simulation ticks and increases skill. The menu displays the same centralized costs charged by the simulation: 225 to train a doctor and 180 to train a nurse. Research-specialist doctors also generate 1 research point whenever they complete a patient diagnosis. Doctors receive 80 salary and nurses 60 per payroll period. Payroll is processed every 60 simulation ticks; a shortfall reduces staff happiness and reputation.
- **Staff Lounge:** Resting staff use corridor/floor routing to reach an available Lounge tile. They recover faster while at the Lounge; room prestige around the Lounge adds a recovery and happiness bonus. Without a reachable Lounge, staff recover more slowly.
- **Janitors:** Janitors are separate from doctors and nurses, cost 250 to hire and are limited to four. Their movement and cleaning are part of the environment simulation.

### Events, research and progression

- **Timed events:** Random events include temporary power outages, patient influxes, VIP arrivals, equipment failures and positive reputation events. Outages pause patient care until power returns. Event messages and distinct procedural audio cues communicate what happened.
- **Emergency influx challenge:** A sufficiently large influx can start a timed emergency objective. Treat three patients before the timer expires to complete it and receive 250 cash; otherwise the event expires. If patients cannot enter because the hospital has no free patient slot or reception space, the HUD reports `HOSPITAL FULL`.
- **Research:** Cures award research points. One research project runs at a time and consumes cash and simulation time. The 12 projects unlock additional diseases, diagnosis/treatment efficiency, room upgrades, machine improvements and staff training/wellness benefits. The Start menu shows project names, costs, duration and unlock descriptions.
- **Room upgrades:** Reception, Clinic and Ward can be upgraded to level 3. Upgrades cost cash and research; higher levels improve care performance and contribute to comfort/prestige.
- **Star progression:** The hospital can earn up to three permanent stars by completing cumulative goals:
  - Star 1: build a Reception, cure 5 patients and reach 60 reputation.
  - Star 2: cure 20 patients, complete 3 research projects and reach 75 reputation.
  - Star 3: cure 50 patients, complete 6 research projects and reach 90 reputation.
  Each star awards a one-time cash reward (300 / 600 / 1,000). Stars unlock larger Clinic/Ward rooms after the first star and increase the hiring limit for each profession.
- **Reputation and economy:** Reputation is bounded from 0–100. Successful cures, satisfaction and positive events can increase it; failed care, angry departures and payroll shortfalls can reduce it. Reputation affects patient arrival pressure, the chance of harder cases and funding. Every 60 simulation ticks the hospital receives funding of 80 + reputation / 2 + 15 per earned star, then pays staff wages. This is a simplified simulation period, not a calendar month. Treatment fees, supply costs, tips, construction, upgrades, hiring, training and repairs affect cash.
- **Queue advisor:** The HUD highlights busy Clinic/Ward queues and warns when queues become overloaded. Expand the relevant room capacity and hire/train staff to improve throughput.

### Audio and presentation

- **Procedural audio:** Music, ambient hospital hum and cues for building, demolition, hiring, arrivals, diagnosis-ready, treatment, curing, leaving, repair, save/load, upgrades, power and events are synthesised in code. No external WAV/ADP files are required.
- **3D presentation:** The world uses a perspective camera with smooth zoom, orbit and pan. Room upgrade levels, room prestige, broken equipment, patient queue positions, diagnosis/treatment feedback, animated patients/staff and environmental effects are rendered with low-cost gsKit primitives intended for the PS2 target.

### Save compatibility

Memory-card saves use a versioned format. The current patient data includes diagnosis confidence, completed diagnosis steps, in-step progress and forced-treatment state. Older patient layouts are migrated when loading supported earlier save versions. Keep serialization changes in `save.c` and update the save fixtures/tests when changing the format.

## Balance tuning

The current simulation balance constants are centralized in `src/balance.h`. Open Start → Hospital Goals → Right to view live session telemetry (patient arrivals/cures/departures, peak queues, staff fatigue, cash pressure, payroll shortfalls, ghost activity, research and stars). The metric definitions and full-session validation checklist are documented in [`docs/BALANCE-PASS.md`](docs/BALANCE-PASS.md).

## Source layout

| File | Responsibility |
| --- | --- |
| `src/main.c` | PS2 startup, graphics/pad initialization and the main frame loop |
| `src/game.c`, `src/game.h` | Shared `Game` state, initialization, public game API and ordered simulation tick orchestration |
| `src/map.c`, `src/map.h` | Room-anchor queries, room counting, floor checks, doorway rules and corridor/path traversal helpers |
| `src/construction.c`, `src/construction.h` | Build/sell/repair actions, 1×1/2×2 room footprints, furniture/door placement and layout validation |
| `src/patient.c`, `src/patient.h` | Patient spawning, disease data, FIFO-stage routing, diagnosis, treatment, satisfaction, mood and cure rewards |
| `src/patient_queue.c`, `src/patient_queue.h` | FIFO ordering helper for patients waiting at a service stage |
| `src/staff.c`, `src/staff.h` | Individual staff assignment, specialties, skill, fatigue, happiness, training and Lounge routing |
| `src/events.c`, `src/events.h` | Timed events, emergency objectives, power outages, influxes, VIP arrivals and event random sequence |
| `src/economy.c`, `src/economy.h` | Reputation, funding, payroll, research projects, room upgrades, star goals and progression rewards |
| `src/environment.c`, `src/environment.h` | Dirt/cleanliness, Janitor behavior, ghost lifecycle/effects, room comfort and prestige |
| `src/save.c`, `src/save.h` | Versioned memory-card save/load and migration of older save data |
| `src/render3d.c`, `src/render3d.h` | Perspective 3D world, camera, room/furniture geometry, characters and world-space feedback |
| `src/ui.c`, `src/ui.h` | HUD, menus, build/layout controls, status indicators and controller input |
| `src/audio.c`, `src/audio.h` | Procedural music, ambient audio and sound effects |
| `src/fx.c`, `src/fx.h` | Bounded visual effects, cure sparkles and floating money feedback |
| `src/gfx.c`, `src/gfx.h` | Shared GS drawing helpers, pixel font and UI primitives |
| `src/balance.h` | Centralized integer balance/tuning constants shared by simulation systems |
| `src/balance_telemetry.c`, `src/balance_telemetry.h` | Lightweight, non-save session metrics for balance review |
| `Makefile` | PS2 ELF build, source/object list and host-side `make test` targets |
| `tests/` | Host regression tests for map, construction, FIFO, save fixtures and source contracts |
| `docs/` | Balance notes, architecture guidance, testing notes, HUD notes and PS2 performance guidance |

The simulation modules operate on the shared state in `game.h`; rendering, UI, audio and PS2 startup remain separate. `game.c` coordinates the simulation tick, while each system owns its specific rules. See [`docs/CODE-ARCHITECTURE.md`](docs/CODE-ARCHITECTURE.md) for module boundaries and dependency guidance.
