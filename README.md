# Meldream

Meldream is a tape keyboard firmware for the M-VAVE FM-1 and SMK-37 (Pro, Elite and MKE-P37).
It combines sampled instruments, two sound layers, tape wear, effects, an arpeggiator and a step sequencer.
Source: [starmojo/meldream](https://github.com/starmojo/meldream).
Project specifications and planned work: [SPEC.md](SPEC.md).

This is a development version. A successful emulator test does not certify a hardware release.

## Instruments and controls

- **PRESETS**: FLUTE, CHOIR, CELLO, VIBES, SAX, PIANO, VIOLIN, ORGAN, ORCHESTRA.
- **ALGORITHM**: the selected instrument's variant. PIANO offers STEINWAY, KAWAI (grand piano) and KNIGHT (upright piano).
- **SELECT**: tempo, 40-240 BPM, on any page.
- **HOME** on PLAY: cycle through instruments. The selected piano variant is remembered.
- **SEL / LAYER**: add a second instrument, with MIX, OCTAVE and DETUNE controls.
- **LFO / LOFI**: WOW, FLUTTER, DRIVE, HISS; the WEAR page adds AGE, DROPOUT, DRIFT and CRUSH.
- **FX**: VIBRATO, ECHO and REVERB. Hold LFO or FX for 0.6 seconds to bypass its section independently.
- **EDIT / EQ**: speaker EQ. Hold to switch to FLAT; hold again soon to restore the previous setting.
- **ENV / HOLD**: latch notes; hold for 0.6 seconds to toggle half speed.
- **ARP**: arpeggiator; **SEQ**: 16 steps with up to four notes per step. PLAY starts or stops; REC records.
  Hold REC for one second to clear the pattern. SEL inserts a rest during stopped step recording.
- **GLO > LIGHTS** (third page): BRIGHT controls background lighting, 0-100%; AREA selects ALL,
  SETTINGS (section buttons), KEYS or SYSTEM (OCT+/-, PLAY/REC, SAVE and HOLD).
  Active indicators keep their brightness. SMK-37 uses RGB pads instead of key lights;
  SYSTEM also includes bank and arrow buttons. Lighting saves automatically and defaults to off.
- On SMK-37, K2 controls tempo and K3 selects the variant. The first six top pads select the original
  instrument families; HOME (PATCH) reaches all nine. Bottom pads select a layer with its remembered variant.
  See [SMK-37 controls](SMK37.md).

VIOLIN is a solo violin; ORGAN is a quiet pipe-organ registration. ORCHESTRA is a premixed violin section
and trumpet (65/35), using one sample voice per note. The additional recordings are from VCSL and VSCO 2 CE
(CC0); exact source revisions and paths are pinned in `tools/gen_meldream_tapes.py`.
See [LICENSING.md](LICENSING.md) for all authors and sample conditions. Some inherited tapes prohibit
commercial use; the code licence does not replace those conditions.

Flash space is limited. SAX uses block ADPCM with a rebuilt loop. Each new bank has three root notes,
about 0.7 seconds per root at 5512 Hz, looped; this limits bandwidth and realism.
Samples and checkpoints occupy 469176 bytes. The JieLi build checks the final image and memory limits.

## Settings and installation

Meldream uses its own package and storage identities. **The first installation over a previous firmware,
including earlier Meldream development builds, starts with default settings and an empty pattern.**
Previous settings are not migrated. Subsequent Meldream updates retain valid Meldream settings.
See [storage and package compatibility](specs/storage.md) for identifiers and reset behavior.

Build packages locally or use this repository's release packages when available:
`meldream.fwsc`, `meldream-smk37.fwsc`, `meldream-smk37-elite.fwsc`, `meldream-smk37-mke.fwsc`.
Release files include the version in their names. Select the package for your keyboard model.
The browser installer is in `web/install/` and needs the package manifest produced by `tools/publish_web.py`.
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
Serve the files over HTTP; do not open the HTML directly. This server is only reachable on your computer.

PLAY and LAYER show the emulator-only Tunnels preview; device graphics retain the instrument artwork.
Each instrument has its own portal shape: FLUTE round arches, CHOIR pointed vaults, CELLO ovals,
VIBES twisted rounded squares, SAX offset rings, PIANO a rectangular corridor, VIOLIN diamonds,
ORGAN open arches and ORCHESTRA hexagons. Shape and muted colors transition between instruments;
MIX blends both layers' geometry and palette.

Travel follows sounding pitch: C4 at OCTAVE 0 passes two portals per second; each octave doubles speed
up to C6. Chords use the voice-level-weighted average pitch. Motion slows smoothly in silence.
Nine index marks and the selected name appear on the left. The variant appears below:
STEINWAY, KAWAI or KNIGHT for PIANO, ORIGINAL otherwise. Three marks indicate the piano selection.
LAYER keeps the second instrument's name at the upper right.

The header reel rotates while notes sound and stops in silence. LENGTH > 8 SECONDS adds a thin remaining-tape
indicator, following actual tape position and speed and the earliest ending tape in a chord.
AS HELD hides it. Reverb, echo and vibrato icons appear at the lower right; their visibility follows MIX,
bypass and the SMK-37 FX fader. Chorus and a compressor are [planned, not implemented](specs/effects.md).

Browser settings are local to the browser and board, under Meldream-specific keys.
Rebuild WASM after firmware changes. Run all browser checks with:

```sh
node --test tests/web_settings_test.mjs tests/web_fx_icons_test.mjs tests/web_tape_ui_test.mjs tests/web_tunnel_test.mjs tests/web_installer_test.mjs
```

## Firmware build and checks

The hardware build needs Linux x86-64 (WSL2 on Windows), Python with Pillow, the JieLi compiler and AC79 SDK.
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
After building all packages (FM-1 last), run `sh tests/run_tests.sh`.
Protocol-only tests: `python tests/install_test.py`. Publication regression checks:
`python tests/publish_web_test.py`. Build identity checks: `python tests/build_identity_test.py`.
These checks use simulated devices or temporary directories, not a connected keyboard.

Normal builds use the checked-in `firmware/gen/mel_tapes.h` and download no audio.
To regenerate samples, install NumPy, fetch the original WAVs with `sh tools/get_tapes.sh` and
`sh tools/get_piano.sh`, then run `python tools/gen_meldream_tapes.py`.
Additional pinned sources are cached in ignored `tapes/meldream/`; original banks use `tapes/wav/`.
Regeneration no longer downloads a generated header from another firmware repository.

## Project map

| Area | Sources |
| --- | --- |
| Instruments and samples | `firmware/src/mel.c`, `mel_instruments.h`, `tools/gen_tapes.py`, `tools/gen_meldream_tapes.py`, `firmware/gen/mel_tapes.h` |
| Effects | `firmware/src/mel_fx.c`, parameters in `mel.c` |
| Arpeggiator and sequencer | `firmware/src/mel_seq.c` |
| Screen and sprites | `firmware/src/mel_ui.c`, `web/emu/tunnel.h`, `assets/sprites/`, `tools/gen_sprites.py` |
| Builds and publication | `tools/build.py`, `tools/publish_web.py`, `.github/workflows/` |

When adding sounds, check selection, layers, settings, flash and RAM; for effects, also measure audio processing time.
Read the [hardware constraints](docs/RULES.md) and [platform API](docs/API.md).
