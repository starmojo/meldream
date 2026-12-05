# Meldream

Meldream is a tape keyboard firmware for the M-VAVE FM-1 and SMK-37 (Pro, Elite and MKE-P37).
It combines sampled instruments, two sound layers, tape wear, effects, an arpeggiator and a step sequencer.
Source: [starmojo/meldream](https://github.com/starmojo/meldream).
Project specifications and planned work: [SPEC.md](SPEC.md).
Current release: **1.0.1**. See the [changelog](CHANGELOG.md).

This is a development version. A successful emulator test does not certify a hardware release.

## Instruments and controls

- **PRESETS**: FLUTE, CHOIR, CELLO, ORCHESTRA, ORGAN, PIPE ORGAN, STRINGS, VIBES.
- **ALGORITHM**: instrument variant; each current instrument has one bank.
- **SELECT**: tempo, 40-240 BPM, on any page.
- **HOME** on PLAY: cycle through all eight instruments.
- **SEL / LAYER**: add a second instrument, with MIX, OCTAVE and DETUNE controls.
- **EDIT**: cycle TAPE (WOW, FLUTTER, DRIVE, HISS), WEAR (AGE, DROPOUT, DRIFT, CRUSH)
  and EQ (SPEAKER). Hold EDIT on EQ for 0.6 seconds for FLAT; repeat within five seconds to restore.
- **FX**: cycle VIBRATO, ECHO, REVERB, REVERSE, TREMOLO, STUTTER, GLITCH and GLIDE.
  Each of the last five effects has its own page, with KNOB 1 (ENABLE) to switch it on/off.
  Enabling another of these five replaces the active one; the three pedals remain independent.
  Reverse plays each note's complete stored sample backward, including both layers.
  Stutter and glitch use a shared capture of up to 186 ms.
  KNOB 2 sets GLIDE time, 0-2000 ms (default 0, no glide). GLIDE keeps chords polyphonic
  and slides each new note from the preceding played note; its time is saved.
  See [performance effects](specs/effects.md) for timing and capture limits.
- Hold **FX** for 0.6 seconds to bypass VIBRATO, ECHO and REVERB with trails;
  TAPE, WEAR, EQ and the five performance effects remain independent.
- **LFO**: currently unassigned.
- **ENV / HOLD**: latch notes; hold for 0.6 seconds to toggle half speed.
- **ARP**: arpeggiator; **SEQ**: 16 steps with up to four notes per step. PLAY starts or stops; REC records.
  Hold REC for one second to clear the pattern. SEL inserts a rest during stopped step recording.
- **FM-1 OCT- + OCT+**: open SCALE. KNOB 1 enables the guide, KNOB 2 selects the root,
  KNOB 3 selects one of 11 scales or modes. Scale keys use LIGHTS > BRIGHT; sounding notes outside
  the scale still play and light normally. HOME returns to PLAY. Settings are remembered.
  Single OCT buttons change octave on release; holding both five seconds still opens USB rescue.
  See [scale lighting](specs/scales.md).
- **GLO > LIGHTS** (third page): BRIGHT controls background lighting, 0-100%; AREA selects ALL,
  SETTINGS (section buttons), KEYS or SYSTEM (OCT+/-, PLAY/REC, SAVE and HOLD).
  Active indicators keep their brightness. SMK-37 uses RGB pads instead of key lights;
  SYSTEM also includes bank and arrow buttons. Lighting saves automatically and defaults to off.
- On SMK-37, K2 controls tempo and K3 selects the variant. The first six top pads select the first six
  instrument families; HOME (PATCH) also reaches STRINGS and VIBES. Bottom pads select a layer with its remembered variant.
  See [SMK-37 controls](SMK37.md).

The eight banks come exclusively from the user-supplied FLAC and WAV files in `resources/Samples/`.
The device and emulator share the same compact recordings: six roots per bank at 11025 Hz,
block ADPCM, with crossfaded loops. Samples and checkpoints occupy 456960 of the budgeted 460000 bytes.
This preserves the recorded pitches but limits bandwidth, duration and realism.
See [sample banks](specs/instruments.md) for the mapping and regeneration process,
and [LICENSING.md](LICENSING.md) for source and redistribution conditions.
The JieLi build must check the final image and memory limits.

## Settings and installation

Meldream uses its own package and storage identities. **The first installation over a previous firmware,
including earlier Meldream development builds, starts with default settings and an empty pattern.**
The sample bank update also resets earlier Meldream settings and the pattern; the sound identities changed.
Previous settings are not migrated. Subsequent updates retain valid settings in the new format.
See [storage and package compatibility](specs/storage.md) for identifiers and reset behavior.

Build packages locally or use this repository's release packages when available:
`meldream.fwsc`, `meldream-smk37.fwsc`, `meldream-smk37-elite.fwsc`, `meldream-smk37-mke.fwsc`.
Release files include the version in their names. Select the package for your keyboard model.
The browser installer is in `web/install/` and needs the package manifest produced by `tools/publish_web.py`.
After building the FM-1 package and both browser emulators, bundle and serve it locally:

```sh
python tools/publish_web.py build/site --fwsc build/meldream.fwsc
python -m http.server 8791 --bind 127.0.0.1 --directory build/site
```

Open http://localhost:8791/install/ in desktop Chrome or Edge. Connect the FM-1 over USB,
click **Find keyboard**, allow MIDI access, then click **Install** and confirm.
Keep USB and power connected until **Done**. The page checks the bundled package's
SHA-256, CRCs and model identity before enabling installation. Web MIDI needs HTTPS or localhost;
opening the HTML as a file does not work.

For the command-line installer, install `mido` and `python-rtmidi`, then run:

```sh
python tools/fm1_install.py build/meldream.fwsc
```

The installer asks before writing. Its `--info` mode only reads the connected keyboard's identity.
Holding OCT- and OCT+ for five seconds restarts into USB rescue mode. Recovery and protected flash
regions remain part of the platform; factory calibration and the SMK-37 key map must remain intact.

## Browser emulator

Build WebAssembly with Python and Zig (`ziglang`), then serve it locally:

```sh
ZIG="python -m ziglang" sh web/emu/build.sh
python -m http.server 8790 --bind 127.0.0.1 --directory build/emu
```

With the existing Windows environment, use Git Bash and
`ZIG=".venv-zig/Scripts/python.exe -m ziglang" sh web/emu/build.sh`.
Open http://localhost:8790/ and press **Switch on** to enable sound.
The SMK-37 emulator is at http://localhost:8790/smk37.html.
Play with the mouse or computer keyboard. Turn knobs by dragging or scrolling:
PRESETS chooses the instrument, ALGORITHM its variant and SELECT the tempo.
On both emulators, **8** cycles FX pages. REVERSE, TREMOLO, STUTTER, GLITCH and GLIDE
each use KNOB 1 to enable that effect; GLIDE uses KNOB 2 for time.
**7** (LFO) is unassigned; **5** cycles EDIT pages and, held on EQ, switches to FLAT or restores it.
Serve the files over HTTP; do not open the HTML directly. This server is only reachable on your computer.

PLAY and LAYER share the animated tunnels and dark theme on the device and in the emulator.
The renderer lives in `firmware/src/mel_tunnel.h`, runs only in the main loop, and uses
fixed-point geometry with parallel glow strokes to bound drawing work. COLOUR still changes
the screen's accent colours. Physical-device frame timing remains to be measured.
Each instrument has its own portal shape: FLUTE round arches, CHOIR pointed vaults, CELLO ovals,
ORCHESTRA twisted rounded squares, ORGAN diamonds, PIPE ORGAN rings, STRINGS hexagons and VIBES open rings.
Shape and muted colors transition between instruments; MIX blends both layers' geometry and palette.

Travel follows sounding pitch: C4 at OCTAVE 0 passes two portals per second; each octave doubles speed
up to C6. Chords use the voice-level-weighted average pitch. Motion slows smoothly in silence.
Eight index marks and the selected name appear on the left. The variant appears below:
the recorded bank or variant. Each current instrument has one bank, so no variant markers are shown.
LAYER keeps the second instrument's name at the upper right.

The header reel rotates while notes sound and stops in silence. LENGTH > 8 SECONDS adds a thin remaining-tape
indicator, following actual tape position and speed and the earliest ending tape in a chord.
AS HELD hides it. Reverb, echo and vibrato icons appear at the lower right; their visibility follows MIX,
bypass and the SMK-37 FX fader. Chorus and a compressor are [planned, not implemented](specs/effects.md).

Browser settings are local to the browser and board, under Meldream-specific keys.
Rebuild WASM after firmware changes. Run all browser checks with:

```sh
node --test tests/web_settings_test.mjs tests/web_fx_icons_test.mjs tests/web_scales_test.mjs tests/web_tape_ui_test.mjs tests/web_tunnel_test.mjs tests/web_performance_test.mjs tests/web_installer_test.mjs
```

## Firmware build and checks

The hardware build needs Linux x86-64 (WSL2 on Windows), Python with Pillow, the JieLi compiler and AC79 SDK.
Use Node.js 24 LTS for the browser and protocol checks.
Run `sh tools/get_toolchain.sh` and install SDK revision `AC79NN_SDK_V1.2.1_2023-12-13`
at `~/fw-AC79_AIoT_SDK` (or set `AC79_SDK`). Install Pillow with `python3 -m pip install Pillow`.

```sh
sh build.sh
BOARD=smk37 sh build.sh
BOARD=smk37 MODEL=elite sh build.sh
BOARD=smk37 MODEL=mke sh build.sh
```

Add `--release X.Y` for a release package. Every board keeps its fixed Meldream identity; version text is separate.
Run `sh tests/run_host.sh` with a host C compiler for simulated audio and screens.
Use `sh tests/run_host.sh tests/scripts/performance.txt` for EDIT/FX pages and all five performance effects (FM-1).
After building all packages (FM-1 last), run `sh tests/run_tests.sh`.
Protocol-only tests: `python tests/install_test.py`. Publication regression checks:
`python tests/publish_web_test.py`. Build identity checks: `python tests/build_identity_test.py`.
These checks use simulated devices or temporary directories, not a connected keyboard.

Normal builds use the checked-in `firmware/gen/mel_tapes.h` and download no audio.
To regenerate samples, install NumPy and SoundFile and use the local resources:
Source recordings in `resources/` are local and excluded from Git; supply the banks listed in
[sample banks](specs/instruments.md) before regenerating. Normal builds use the checked-in header.

```sh
python -m pip install numpy soundfile
python tools/gen_meldream_tapes.py
python tests/tapes_test.py
```

No network access or audio downloads are required. The FLAC and WAV sources stay unchanged;
intermediate WAV files live in a temporary directory. The old download scripts are not part of this pipeline.

## Project map

| Area | Sources |
| --- | --- |
| Instruments and samples | `firmware/src/mel.c`, `mel_instruments.h`, `tools/gen_tapes.py`, `tools/gen_meldream_tapes.py`, `firmware/gen/mel_tapes.h` |
| Effects | `firmware/src/mel_fx.c`, parameters in `mel.c` |
| Arpeggiator and sequencer | `firmware/src/mel_seq.c` |
| Screen and tunnels | `firmware/src/mel_ui.c`, `firmware/src/mel_tunnel.h` |
| Builds and publication | `tools/build.py`, `tools/publish_web.py`, `.github/workflows/` |

When adding sounds, check selection, layers, settings, flash and RAM; for effects, also measure audio processing time.
Read the [hardware constraints](docs/RULES.md) and [platform API](docs/API.md).
