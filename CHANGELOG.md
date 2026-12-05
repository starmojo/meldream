# Changelog

## Unreleased

- Consolidated TAPE, WEAR, EQ, VIBRATO, ECHO, REVERB and PERFORM under FX.
  PERFORM uses KNOB 1 for effect selection, KNOB 2 for GLIDE time and KNOB 3 for
  runtime ENABLE. LFO is unassigned; EDIT retains the hold-to-FLAT shortcut on EQ.
- Added polyphonic GLIDE to PERFORM. KNOB 2 adjusts transition time,
  0-2000 ms, default 0. Both layers glide; other notes in a chord remain independent.
- Made FM-1 scale lighting follow LIGHTS > BRIGHT, including off at zero,
  while sounding-note indicators retain their normal brightness.
- Replaced the frozen-fragment reverse with complete per-note sample playback
  backward, including both layers and notes played after enabling the effect.
  Decoded checkpoint caches preserve the original samples without extra sample banks.
- Enlarged the reverb, echo and vibrato indicators on PLAY/LAYER for both models.
- Added the FM-1 SCALE menu on OCT- + OCT+: enable, root and 11 scales/modes.
  Scale keys stay lit alongside sounding notes; all notes still play normally.
  Single octave buttons now act on release; the five-second USB rescue remains available.
- Saved scale preferences and GLIDE time in format 20, migrating formats 18/19 settings and patterns
  without resetting them. Added scale, lighting and settings-migration regression checks.

## 1.0.1 — 2026-12-04

- Fixed the hardware display retaining the old artwork: FM-1 and SMK-37 now share
  the dark interface, PLAY/LAYER tunnels, instrument index and effects indicators
  with the browser emulator.
- Moved the tunnel renderer into firmware sources, removed the replaced sprite
  renderer and reduced glow drawing from width-squared work to parallel strokes.
- Preserved COLOUR accents and the existing settings/pattern format.
- Added device-path regression tests compiled without the browser build flag.

This update retains valid 1.0.0 settings and patterns. Physical-device graphics
timing and USB responsiveness still require validation on hardware.

## 1.0.0 — 2026-12-04

First Meldream release for the M-VAVE FM-1.

- Eight recorded instrument banks: flute, choir, cello, orchestra, organ, pipe organ, strings and vibes.
- Two instrument layers with mix, octave and detune controls.
- Tape wow, flutter, drive, hiss, wear and speaker EQ; vibrato, echo and reverb.
- Momentary reverse, tremolo, stutter and glitch effects, plus hold and half speed.
- Arpeggiator and a 16-step sequencer with up to four notes per step.
- Browser emulator with pitch-driven tunnel visuals and a USB-MIDI installer with package integrity checks.

The first installation resets previous settings and the pattern. Version 1.0.0
has passed offline checks; physical-device operation and recovery have not been
verified in this release workflow. The tunnel visualization is browser-only.
