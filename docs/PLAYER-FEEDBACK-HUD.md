# Player Feedback and HUD Pass

Target display: 640x448 (PS2 GS). This pass adds no simulation rules or save fields.

## On-screen feedback
- Patient diagnosis: Clinic patients show a confidence percentage, a compact progress bar,
  completed diagnostic-step marks, and the actual confidence threshold. The green READY
  label is shown only when both the required diagnostic steps and confidence threshold
  are complete. Patients sent by the force-treatment action retain the amber RISK state.
- Treatment: Ward patients show READY, TREAT, RETRY, or RISK; active treatment retains
  its progress bar. Mood labels are explicit HAPPY, UNHAPPY, or ANGRY rather than a
  single-letter symbol.
- Queue: Patients retain FIFO rank labels. The HUD now reports Clinic and Ward queue
  lengths separately alongside the available doctor/nurse counts. A queue of three or
  more gets an amber/red pressure warning naming the overloaded service.
- Rooms: Room overlays prefix the local prestige score with P. The HUD exposes global
  Comfort and Cleanliness values so the player can distinguish room prestige from
  hospital-wide comfort.
- Staff: The roster keeps fatigue, skill, happiness, salary, action and specialty visible.
  Fatigue and happiness now use separate threshold colors (green / amber / red), making
  staff condition easier to scan without adding extra character labels.
- Ghost: The HUD shows GHOST ACTIVE/NONE. While active, a short warning explains that
  nearby patient and staff morale can fall. A one-shot procedural audio cue plays on
  appearance, not continuously.
- Events: Event banners remain short and distinct. The status strip reserves separate
  rows for event notices and service-pressure / cleanliness / ghost warnings.

## Layout decisions
- Keep the 640x448 safe area and existing top/bottom HUD bands.
- Use short labels and numeric values rather than dense paragraphs.
- Use green for ready/healthy, amber for caution, and red for urgent pressure.
- Feedback is presentation-only; FIFO ordering, patient state transitions, staff values,
  room calculations, event timing, and save compatibility are unchanged.

## Validation
- Build with the normal GitHub Actions PS2 workflow.
- On console/emulator, inspect patient overlays at normal camera zoom and while panning.
- Confirm diagnosis displays READY only after both confidence and diagnostic-step gates.
- Check queue warning and mood labels with several patients on screen.
- Check staff roster at maximum roster size for clipping.
- Confirm ghost cue plays once per appearance and does not repeat each frame.
