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

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move the world cursor (screen-relative to camera rotation) |
| L1 / R1 | Select reception, clinic, ward or corridor floor |
| Cross | Build; repair a broken clinic/ward when selected |
| Circle | Start demolition confirmation; Circle cancels |
| Cross after Circle | Confirm demolition |
| Square | Cycle 3D camera zoom |
| L2 + D-pad | Pan the 3D camera without moving the cursor |
| L2 / R2 | Rotate the camera when used without the D-pad |
| Triangle | Pause / resume simulation |
| Select | Toggle fast simulation |
| Start | Menu: save, load, hire, upgrade and music |

## Hospital systems

- **FIFO patient tickets:** patients receive a monotonically increasing ticket when entering each care stage. Older patients are routed and served first, even when their patient-array slots are reused.
- **Corridor routing and queues:** BFS travels through corridor/floor tiles only. Rooms are terminal destinations, and patients wait on reserved free adjacent floor tiles when a room or staff member is unavailable. Queue tickets persist through Memory Card saves; the 3D view shows each patient's FIFO position and the total waiting for that same room.
- **Timed events:** power outages temporarily pause care and announce when power returns; patient influxes and VIP arrivals affect demand; equipment can fail; positive reputation events can occur. Each event has a distinct procedural audio cue. If an influx or VIP cannot enter because no patient slot or reception space is available, the HUD reports `HOSPITAL FULL` instead of silently dropping the event.
- **Equipment repair:** failed clinic and ward equipment is marked in the 3D scene, triggers a dedicated failure cue, and can be repaired for 100 cash by selecting it and pressing Cross.
- **Build safety:** clinics and wards require a reception; wards also require a clinic. Occupied or reserved tiles cannot be demolished, and the last reception is protected while downstream rooms exist. Demolition requires confirmation.
- **Diagnosis and treatment flow:** every patient follows Reception → Clinic diagnosis → Ward treatment. Reception only registers patients. Doctors in the Clinic build diagnosis confidence, while nurses in the Ward perform treatment. The Clinic is no longer a treatment room, and the Ward is not used for diagnosis. Disease profiles define diagnosis confidence and the number of diagnostic steps required; the player can force the oldest patient in the diagnosis queue to treatment from the Start menu. Forced low-confidence treatment has a higher failure chance. Existing room types and corridor-only BFS are reused, keeping the system lightweight for PS2.
- **Absurd illnesses and quirky treatments:** six data-driven illnesses share the existing FIFO, diagnosis, treatment, satisfaction and reward systems. Each profile defines an ID, humorous description, visual symptom, required facility mask, treatment room, base treatment cost, cure fee, base severity, patience-drain rate, unlock thresholds, diagnosis confidence threshold and diagnostic steps. All current illnesses use the Ward as their treatment room; the Clinic is reserved for diagnosis. No extra room type or new pathfinding stage is introduced.
  - Routine: ordinary-looking case; 60% confidence / 1 diagnosis step; Ward treatment with Polite Plaster and Tea; cost 25 / fee 120; severity 1; patience drain 1.
  - Eyebrow Rebellion: eyebrows point in different directions; 70% / 1 step; Ward treatment with Brow Alignment Tuning Fork; cost 45 / fee 220; severity 2; drain 1.
  - Retro Pixelitis: chunky pixel patches; 85% / 2 steps; Ward treatment with Pixel Recalibration Booth; cost 100 / fee 420; severity 3; drain 2.
  - Critical Case: flashing warning symbol; 95% / 2 steps; Ward treatment with Emergency Bubble Wrap Stabilizer; cost 180 / fee 760; severity 4; drain 3.
  - Bouncy Brain Syndrome: springy head and dancing walk; 75% / 1 step; Ward treatment with Cushion Helmet Spring Reset; cost 40 / fee 190; severity 2; drain 1.
  - Moonlight Fever: floating lightbulb-like glow; 90% / 2 steps; Ward treatment with Moonbeam Rebalancer; cost 85 / fee 360; severity 3; drain 2.
  Treatment expenses are deducted from cure revenue. Patients begin near the illness's base severity with a small random variation; patience drains at the illness-specific rate.
- **Cleanliness and Janitors:** hire up to four Janitors for 250 cash each; they follow corridor tiles toward dirty floor areas and clean them. Patient traffic gradually creates dirt; dirty waiting areas reduce satisfaction. Cleanliness is displayed in the HUD, and dirt/Janitor positions are saved.
- **Queue advisor:** warns when Diagnosis or Treatment queues reach four patients and recommends expanding the overloaded room.
- **Patient satisfaction (0–100):** each patient tracks satisfaction and mood. Long queues, slow routing and unavailable staff consume patience and reduce satisfaction; treatment quality then factors staff skill, room upgrade level, staff fatigue and disease severity. High satisfaction grants a tip and extra reputation; low satisfaction costs reputation and may count as an angry departure. Cleanliness also affects treatment quality and patient satisfaction.
- **Illness progression:** Routine is always the entry case. Eyebrow Rebellion and Bouncy Brain Syndrome unlock at reputation 20/30 or one upgrade point; Retro Pixelitis at 40 or two upgrade points; Moonlight Fever at 60 or three upgrade points; Critical Case at 75 or four upgrade points. Required existing diagnostic facilities must also be present. Better reputation slightly increases the odds of harder illnesses.
- **Patient reactions and queue pressure:** patients show happy/unhappy/angry markers and distinct arm poses. Some patients who run out of patience stop to make an angry scene before leaving, temporarily occupying their corridor tile. The HUD shows clinic/ward queue counts and highlights queues of three or more. Build additional clinic/ward rooms and hire/train staff to increase throughput; room capacity and FIFO order remain important.
- **Treatment and rewards:** disease class and severity both increase clinic and ward treatment time and the cash reward. Research rewards continue to scale with disease class, preserving the existing upgrade loop.
- **Patient visuals and humor:** illnesses have distinct body tints, pixel/spring/light effects, treatment-room props and brief patient speech bubbles such as BOING, PIXEL, WAIT or HELP. Room signs and build tabs distinguish TRIAGE, DIAG and TREAT. Patients being diagnosed show a blue `DX` badge and confidence percentage/bar above them; patients sent to treatment show a green `READY` marker, while forced low-confidence cases show an amber `RISK` marker. Ward treatment shows a separate progress bar, and waiting patients show a FIFO queue number. PA announcements identify newly arrived complex/rare cases while preserving standard event notices.
- **3D feedback:** room upgrade level (1–3) is shown above upgraded rooms; the selected build tile uses a subtle mode-colored pulsing frame. Patient and staff limbs animate with a low-cost four-phase walk cycle.
- **Cure effects:** successful treatment creates a bounded six-particle sparkle burst alongside the existing rising cash popup. Effects use simple GS sprites and a fixed small pool to keep PS2 rendering cost predictable.
- **Research and upgrades:** curing patients awards research points. Spend cash and research in the Start menu to improve reception, clinic and ward performance, up to level 3.
- **Procedural audio:** the game synthesises music, ambient hospital hum and distinct cues for building, demolition, hiring, arrival, treatment, curing, leaving, repair, save/load, upgrades and errors. No external WAV/ADP files are required.
- **Individual staff:** up to 8 doctors and 8 nurses are stored separately. Each has fatigue, skill, salary, happiness and idle/treating/resting/training states. The least-fatigued available worker is assigned first; fatigue rises during treatment, recovers while idle, and staff at 90 fatigue automatically rest and recover faster.
- **Staff management and training:** hire doctors for 200 and nurses for 150; firing returns 50% (100/75). Doctors earn 80 and nurses 60 per payroll cycle (60 simulation ticks). If payroll cannot be paid, happiness and reputation decrease. Train the lowest-skilled idle worker for 250 (doctor) or 200 (nurse); training takes 30 simulation ticks and adds 5 skill. Skill improves treatment speed, success chance and rewards. The menu shows fatigue/skill/happiness averages and total payroll. Room-specific staff assignment remains a future feature.
- **Memory-card saves:** version 12 stores diagnosis confidence, completed diagnosis steps, in-step progress and forced-treatment state. The older patient layout is kept separate so versions 1–11 remain loadable; older patients already in the Ward are migrated as fully diagnosed.

## Balance tuning

The current simulation balance constants are centralized in `src/balance.h`. The latest balance decisions and manual validation checklist are documented in [`docs/BALANCE-PASS.md`](docs/BALANCE-PASS.md).

## Source layout

| File | Responsibility |
| --- | --- |
| `src/main.c` | PS2 startup and frame loop |
| `src/game.c`, `src/game.h` | Simulation, FIFO patients, routing, events, individual staff and building/repair rules |
| `src/save.c`, `src/save.h` | Versioned memory-card persistence |
| `src/audio.c`, `src/audio.h` | Procedural music and sound effects |
| `src/render3d.c`, `src/render3d.h` | Perspective camera, Z-buffered 3D world, queue and equipment indicators |
| `src/fx.c`, `src/fx.h` | Particles and money popups |
| `src/ui.c`, `src/ui.h` | HUD, menus and controller input |
| `src/gfx.c`, `src/gfx.h` | Pixel font and drawing helpers |

The 3D renderer remains the main world-rendering path. Gameplay state and rules remain separate from drawing and PS2 platform setup.

### Reputation and economy loop
- Reputation is bounded 0–100. Successful cures earn reputation based on illness and severity; fast, high-satisfaction care earns a bonus. Angry departures and failed treatment reduce reputation. Death is not implemented.
- Reputation increases arrival frequency and wealthy-patient odds. Wealthy and VIP patients pay more.
- Every 60 simulation ticks, funding of 20 + reputation / 2 is credited, then staff wages are charged. A shortfall drains available cash, reduces staff happiness and costs reputation. This is a simplified payroll period, not a calendar month.
- Treatment fees, treatment supply costs, tips, construction, upgrades, hiring, training and repairs affect cash. Buy 5 research points for 200 cash in the menu; cures also generate research. Room upgrades consume cash and research points.
- Funding and payroll notices appear in the event banner. Save V8 remains compatible; no new persistent fields.
