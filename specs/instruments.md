# Sample banks

## Selection

PRESETS and HOME select eight instruments in this fixed order. Both sound layers use the same banks.
Each instrument has one bank; ALGORITHM therefore leaves the selected sound unchanged.
Instrument selection does not show temporary header notifications.

| Instrument | Source directory in resources/Samples |
| --- | --- |
| FLUTE | Flute |
| CHOIR | Choir |
| CELLO | Cello |
| ORCHESTRA | Orchestra |
| ORGAN | Organ |
| PIPE ORGAN | Pipe Organ |
| STRINGS | Strings |
| VIBES | Vibes |

SMK-37 pads 1-6 select the first six instruments; pads 9-14 select the same banks for the second layer.
HOME also reaches STRINGS and VIBES. The LAYER selector can reach all eight banks.
SOLO, HOLD and HALF SPEED keep their controls.
The device uses existing flute, choir, cello and violin drawings; other instruments use the cassette.
The emulator uses eight distinct tunnel contours and a palette for each recorded bank.

## Generation and limits

`python tools/gen_meldream_tapes.py` reads only local FLAC and WAV sources and requires NumPy and SoundFile.
Each bank must contain G2..F5 in mono at 44100 Hz. Use A# spellings; the extra Bb recordings in
Strings are excluded. Duplicate notes across supported formats are rejected.
Sources stay unchanged; intermediate PCM WAVs use a temporary directory.
Missing notes, invalid audio or a sample budget overrun must fail generation.

The generator reuses the existing onset detection, anti-alias filtering, loudness matching,
tail leveling, crossfaded loops and block ADPCM encoder. A common sustain RMS of 0.12 keeps
Vibes transients below the encoder's peak limit. No octave transposition or struck-piano
behavior is applied. Six roots per bank (A#2, E3, A#3, E4, A#4, E5) cover the MIDI range by nearest root.
Each root stores 11025 Hz audio, shortened to fit a shared 460000-byte data/checkpoint budget.
The output has 48 zones using 456960 bytes. Compact roots are required by the FM-1's 581564-byte application slot,
which also holds code and artwork.
Builds use the checked-in `firmware/gen/mel_tapes.h`; they do not decode source audio or download samples.
Final hardware builds must pass the image, RAM and pool limits for each supported model.

The replacement uses settings format 18 and resets previous settings and patterns, as documented
in [storage](storage.md). Source licensing is recorded in [LICENSING.md](../LICENSING.md).
