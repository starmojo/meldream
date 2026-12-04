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

## Planned effects

The following effects are not implemented yet:

- **Chorus** as an independent FX effect. VIBRATO with an intermediate MIX sounds similar,
  but does not replace a separate chorus.
- **Compressor** as independent dynamics processing. The existing output soft limiter
  does not replace a compressor.

Define parameters, chain order and DSP implementation during development, respecting
[device constraints](../docs/RULES.md), audio-thread load, memory and settings compatibility.
