# FM-1 scale guide

Press OCT- and OCT+ together, in either order, to open SCALE. The chord does not
change octave and consumes both buttons until both are released. On FM-1, a single
OCT button changes octave on release. Holding both for five seconds retains USB
rescue mode. HOME returns to PLAY; other section buttons keep their usual behavior.
SMK-37 has no key LEDs and does not expose this menu.

- KNOB 1: ENABLE, OFF or ON.
- KNOB 2: ROOT, C through B, with sharps for accidentals.
- KNOB 3: MODE, in the order below.
- KNOB 4: unused.

| Mode | Semitone intervals from ROOT |
| --- | --- |
| MAJOR | 0, 2, 4, 5, 7, 9, 11 |
| NAT MINOR | 0, 2, 3, 5, 7, 8, 10 |
| HARM MINOR | 0, 2, 3, 5, 7, 8, 11 |
| MELO MINOR | 0, 2, 3, 5, 7, 9, 11 |
| MAJ PENT | 0, 2, 4, 7, 9 |
| MIN PENT | 0, 3, 5, 7, 10 |
| DORIAN | 0, 2, 3, 5, 7, 9, 10 |
| PHRYGIAN | 0, 1, 3, 5, 7, 8, 10 |
| LYDIAN | 0, 2, 4, 6, 7, 9, 11 |
| MIXOLYDIAN | 0, 2, 4, 5, 7, 9, 10 |
| LOCRIAN | 0, 1, 3, 5, 6, 8, 10 |

MELO MINOR always uses the ascending form; it does not depend on playing direction.

When enabled, notes in the selected scale stay lit across all octaves, on every
page. Membership follows the sounding pitch after OCTAVE and PITCH transposition.
Sounding notes outside the scale also light normally. The screen keyboard and
browser emulator show the same guide; the screen retains tape progress for
sounding notes, with a minimum guide level for scale notes.

The guide affects lighting only. All keys still sound at their original pitches;
MIDI, layers, recording, arpeggiator and sequencer behavior are unchanged. Global
The guide replaces the global LIGHTS key background with the selected scale,
using exactly the LIGHTS > BRIGHT setting, regardless of AREA. At BRIGHT 0 the
physical guide is off. Sounding-note indicators retain their normal brightness;
the screen guide remains visible independently of physical LED brightness.
Disabling the guide restores the normal AREA key background. Button backlighting is unaffected.

ENABLE, ROOT and MODE are global saved settings, defaulting to OFF, C, MAJOR.
Automatic saving waits until SCALE is closed and the instrument is silent;
the SAVE button retains its usual behavior. See [settings compatibility](storage.md).
