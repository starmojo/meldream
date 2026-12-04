# Sample banks

## Selection

PRESETS and HOME select seven families; ALGORITHM selects and remembers their variants.
Instrument and variant selection does not show temporary header notifications, including for single-variant families.
Both sound layers use these same ten banks, in this fixed order:

| Family | Source directory in resources/Plogue | Variant |
| --- | --- | --- |
| FLUTE | MkIIFlute | MKII |
| CHOIR | CombinedChoir | COMBINED |
| CELLO | Cello | ORIGINAL |
| BRASS | GC3Brass, MkIIBrass | GC3, MKII |
| STRINGS | MkIIViolins, StringSection | MKII VIOLINS, SECTION |
| WOODWIND | Woodwind2 | 2 |
| M300 | M300A, M300B | A, B |

SMK-37 pads 1-6 select the first six families; pads 9-14 select their remembered
variants for the second layer. HOME also reaches M300. SOLO, HOLD and HALF SPEED keep their controls.
The device uses existing flute, choir, cello and violin drawings; other families use the cassette.
The emulator uses seven distinct tunnel contours and a palette for each recorded bank.

## Generation and limits

`python tools/gen_meldream_tapes.py` reads only local FLAC sources and requires NumPy and SoundFile.
Each bank must contain G2..F5 in mono at 44100 Hz. Use A# spellings; the extra Bb recordings in
MkIIViolins are excluded. Sources stay unchanged; intermediate PCM WAVs use a temporary directory.
Missing notes, invalid audio or a sample budget overrun must fail generation.

The generator reuses the existing onset detection, anti-alias filtering, loudness matching,
tail leveling, crossfaded loops and block ADPCM encoder. No octave transposition or struck-piano
behavior is applied. Six roots per bank (A#2, E3, A#3, E4, A#4, E5) cover the MIDI range by nearest root.
Each root stores 11025 Hz audio, shortened to fit a shared 460000-byte data/checkpoint budget.
The current output has 60 zones and uses 453600 bytes, with approximately 1.3 seconds per root.

All original files total about 44 minutes of audio; even 11025 Hz ADPCM would require about 15.5 MB.
Compact roots are required by the FM-1's 581564-byte application slot, which also holds code and artwork.
Builds use the checked-in `firmware/gen/mel_tapes.h`; they do not decode FLAC or download samples.
Final hardware builds must pass the image, RAM and pool limits for each supported model.

The replacement uses settings format 17 and resets previous settings and patterns, as documented
in [storage](storage.md). Source licensing is recorded in [LICENSING.md](../LICENSING.md).
