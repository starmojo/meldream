# Effects

## Emulator indicators

PLAY and LAYER have three small icons stacked vertically at the lower right:

- Reverb: three spreading arcs.
- Echo: three repeating strokes.
- Vibrato: a sine wave.

The order from top to bottom is reverb, echo, vibrato. Visibility increases with the effect's MIX.
On SMK-37, the overall FX fader level also applies. At MIX 0, overall level 0 or FX bypass,
the icon remains barely visible. Muted colors match the tunnel theme.
Icons must not cover the instrument index, name, tape indicator or variant subtitle.

## EDIT and LFO controls

- **EDIT** cycles through TAPE, WEAR and EQ. TAPE and WEAR retain their existing
  parameters; EQ retains the SPEAKER selection.
- **LFO** applies the selected performance effect immediately on press and stops
  applying it on release, from any page. There is no hold threshold or latched mode.
- **LFO + EDIT** opens the effect selection menu. The chord must not also advance
  the EDIT page. A short LFO press applies the effect briefly; it does not open a menu.
- The performance effect choices are REVERSE, TREMOLO, STUTTER and GLITCH.
- KNOB 1 on the LFO page selects the effect. The choice is saved; activation is never saved.
- The chord works in either press order and suppresses the effect until both buttons
  are released. With LFO pressed first, the effect sounds until EDIT is pressed.
- EDIT held for 0.6 seconds on EQ switches to FLAT; repeat within five seconds to
  restore the previous curve. Holding EDIT on TAPE or WEAR does not reset EQ.
- LFO lights while active and blinks on its selection page while inactive. EDIT
  lights on TAPE, WEAR and EQ. FX retains its independent bypass and trails.

Section graphics should show parameter changes: TAPE shows slow pitch variation,
flutter, saturation and noise; WEAR shows smoothing, dropouts, drift and quantization;
EQ shows the selected frequency-response curve. Performance effect graphics show
backward playback, amplitude modulation, repeating slices or disrupted slices,
respectively, and distinguish an armed effect from an active one.

## Performance processing

Performance processing follows TAPE/WEAR and precedes VIBRATO, ECHO, REVERB and EQ.
It is independent of the FX bypass and the SMK-37 FX fader. Downstream echo and
reverb may ring out after LFO releases; new performance processing stops on release.

A shared 8192-sample int16 mono buffer uses 16384 bytes of pool memory at 44100 Hz
(about 186 ms). Input is stored at half amplitude and restored on playback to cover
the tape stage's full range. This adds at most one LSB of quantization error while
playing a capture. There are no allocations or buffer copies in the audio interrupt.

- **REVERSE** loops the captured history backward, up to 186 ms.
- **TREMOLO** modulates live amplitude from zero to full with a sine, one cycle per
  eighth note at the selected tempo. It starts at full gain on press.
- **STUTTER** repeats the most recent sixteenth note, limited to available history
  and the buffer's 186 ms capacity. The length is captured on press.
- **GLITCH** jumps through a captured sixteenth-note fragment, capped like STUTTER.
  Every thirty-second note it picks a new position, direction and occasional mute.

The buffer records while inactive or using tremolo and freezes for the other three
effects. Holding one of these before any sound has been captured produces silence;
new notes do not replace the frozen fragment. Recording resumes on release, so a
rapid retrigger may reuse some earlier history. This is a captured-fragment effect,
not continuous reverse playback of the instrument's entire tape.

Press, release, mode changes and slice boundaries use a 64-sample dezipper (about
1.5 ms) to limit clicks. Tempo and selection come from the main loop; processing and
playback position belong to the audio interrupt. Saves are deferred while LFO is
active, including after all keys have released. Hardware release still requires the
image, RAM, pool and audio interrupt timing checks in [device constraints](../docs/RULES.md).

## Planned effects

The following effects are not implemented yet:

- **Chorus** as an independent FX effect. VIBRATO with an intermediate MIX sounds similar,
  but does not replace a separate chorus.
- **Compressor** as independent dynamics processing. The existing output soft limiter
  does not replace a compressor.

Define parameters, chain order and DSP implementation during development, respecting
[device constraints](../docs/RULES.md), audio-thread load, memory and settings compatibility.
