# Effects

## Emulator indicators

PLAY and LAYER have three icons stacked vertically at the lower right, each in
a 27-by-18-pixel area, approximately twice their original dimensions:

- Reverb: three spreading arcs.
- Echo: three repeating strokes.
- Vibrato: a sine wave.

The order from top to bottom is reverb, echo, vibrato. Visibility increases with the effect's MIX.
On SMK-37, the overall FX fader level also applies. At MIX 0, overall level 0 or FX bypass,
the icon remains barely visible. Muted colors match the tunnel theme.
Icons must not cover the instrument index, name, tape indicator or variant subtitle.

## FX controls

- **EDIT** cycles TAPE, WEAR and EQ, preserving their controls and EQ reset gesture.
- **FX** cycles VIBRATO, ECHO, REVERB, REVERSE, TREMOLO, STUTTER, GLITCH and GLIDE, in that order.
  Returning from another section restores the last FX page. Existing page parameters remain unchanged.
- REVERSE, TREMOLO, STUTTER, GLITCH and GLIDE each have a separate page.
  KNOB 1 (SMK-37 K5), ENABLE, switches that page's effect on/off. Only one of these
  five effects runs at once: enabling another replaces it. Browsing pages does not
  change activation; each page shows ON only for its own effect. OFF on an inactive
  page leaves another page's active effect running. The three pedals stay independent.
  The last enabled effect choice is saved in slot 35. ENABLE is a runtime control,
  never saved or added to the persistent parameter count. Changing activation alone
  does not request a flash save; choosing a different effect saves the choice.
- KNOB 2 (SMK-37 K6) sets GLIDE time, 0-2000 ms in 10 ms steps, default 0.
  This control is visible only on GLIDE and applies when that effect is enabled.
- **LFO** has no action on tap or hold and no active LED.
  EDIT held for 0.6 seconds on EQ switches to FLAT; repeat within five seconds to
  restore the previous curve. Holding EDIT on other pages does not reset EQ.
- Holding FX for 0.6 seconds retains bypass of VIBRATO, ECHO and REVERB with trails.
  It does not bypass TAPE, WEAR, EQ or the five performance effects. The FX OUT screen overlay applies
  only to those three pedal pages. FX blinks while its section is open; the header
  PERF indicator and the individual effect pages show activation. EDIT lights on its three pages.

Section graphics should show parameter changes: TAPE shows slow pitch variation,
flutter, saturation and noise; WEAR shows smoothing, dropouts, drift and quantization;
EQ shows the selected frequency-response curve. Performance effect graphics show
backward playback, amplitude modulation, repeating slices or disrupted slices,
respectively, and distinguish an armed effect from an active one.

## Performance processing

TREMOLO, STUTTER and GLITCH follow TAPE/WEAR and precede VIBRATO, ECHO, REVERB and EQ.
REVERSE changes sample playback direction; GLIDE changes sample playback pitch before TAPE/WEAR. All five are independent
of FX bypass and the SMK-37 FX fader. Downstream echo and reverb may ring out after
ENABLE is switched off.

A shared 8192-sample int16 mono buffer uses 16384 bytes of pool memory at 44100 Hz
(about 186 ms). Input is stored at half amplitude and restored on playback to cover
the tape stage's full range. This adds at most one LSB of quantization error while
playing a capture. There are no dynamic allocations or full-recording copies in the audio interrupt.

- **REVERSE** plays each note's complete stored recording backward once, starting at
  its final sample and ending at its first sample without entering the sustain loop.
  Both instrument layers reverse independently at their selected pitches. It works
  when enabled before playing and accepts new notes while active. Releasing a key
  retains the usual release envelope; LENGTH 8 SEC retains its playback time limit.
  Switching direction restarts held recordings at the corresponding beginning.
  Each head caches one 256-sample decoded checkpoint (512 bytes, 12288 bytes for
  12 voices with two layers). Decoding runs forward within each checkpoint and the
  cache reads backward, preserving every original decoded sample across boundaries.
- **TREMOLO** modulates live amplitude from zero to full with a sine, one cycle per
  eighth note at the selected tempo. It starts at full gain when enabled.
- **STUTTER** repeats the most recent sixteenth note, limited to available history
  and the buffer's 186 ms capacity. The length is captured when enabled.
- **GLITCH** jumps through a captured sixteenth-note fragment, capped like STUTTER.
  Every thirty-second note it picks a new position, direction and occasional mute.
- **GLIDE** preserves polyphony. Each new note starts at the preceding played note's
  pitch and slides linearly in cents to its target pitch over the selected time.
  The first note after startup plays directly at its own pitch. Both layers share
  the pitch transition while retaining their octave and detune offsets. Physical
  keys, MIDI, ARP and SEQ all use actual note-start order; MIDI output note numbers
  and note-off ownership stay unchanged. Simultaneous chord notes follow that order.
  Time is captured when the voice starts and updated once per 32-frame block.
  Zero time leaves audio unchanged. Disabling GLIDE or setting time to zero takes
  sounding voices to their target pitch; other time changes apply to new notes.
  GLIDE time is a global saved setting. Tunnel travel follows the gliding pitch.

The capture buffer records while inactive, reversing samples or using tremolo/glide, and
freezes for STUTTER and GLITCH. Enabling either capture effect before any audio has
been recorded produces silence; new notes do not replace that frozen fragment.
Recording resumes when disabled, so rapid retriggers may reuse earlier history.

Enabling, disabling, mode changes and slice boundaries use a 64-sample dezipper (about
1.5 ms) to limit clicks. Tempo and selection come from the main loop; processing and
playback position belong to the audio interrupt. Saves are deferred while a performance effect is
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
