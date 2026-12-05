# Storage and package compatibility

## Firmware identity

Meldream packages have fixed identities, independent of the displayed release version:

| Model | Identity | Development package |
| --- | --- | --- |
| FM-1 | `FM-1_735001` | `meldream.fwsc` |
| SMK-37 Pro | `SMK-37 Pro_735001` | `meldream-smk37.fwsc` |
| SMK-37 Elite | `SMK-37 Elite_735001` | `meldream-smk37-elite.fwsc` |
| MKE-P37 | `MKE-P37_735001` | `meldream-smk37-mke.fwsc` |

Release filenames insert `-X.Y` after `meldream`. The installer manifest is `meldream.json`.
The publisher and browser installer accept only these exact product identities for offered Meldream packages.
The underlying update protocol, factory recovery identities and shared Felucca loader marker remain compatible.
They identify platform mechanisms, not another firmware's product.
Before public release, check the selected identity for collisions in the Firmware Hub.

## Persistent data

Hardware storage uses `STORE_MAGIC=0x52444C4D` (little-endian `MLDR`).
The SMK-37 owner tag is the 16 bytes `SMK37DATAMELDREM`; the family is limited to seven characters.
Existing flash addresses and protected ranges remain unchanged, including factory calibration and key maps.

The first installation over another owner starts with defaults and an empty pattern. On SMK-37,
the platform clears settings, blob sectors and slot headers when the owner differs. On FM-1,
records with another magic are ignored and replaced only when Meldream saves to that area.
The installer must state the reset before installation confirmation. Data from another owner is not migrated.

Settings format 20 uses 52 parameters and a 244-byte record. Formats 18 (48 parameters,
236 bytes) and 19 (51 parameters, 242 bytes) are migrated by inserting missing
parameters before the pattern and per-bank data; existing settings, half-speed,
pattern and per-bank controls are retained subject to normal validation.
New scale parameters default to OFF, C, MAJOR; new GLIDE time defaults to 0 ms.
The migrated record is saved automatically when silent outside SCALE.
Invalid parameter values use defaults; invalid variants reset to the first variant;
invalid pattern notes become empty cells.
Versions 6-17 are rejected. The eight-bank sample replacement resets all previous settings and the pattern;
old sound indices and per-bank controls are not migrated. Half-speed and the pattern must reset when no valid record loads.
Subsequent updates retain valid Meldream records. Other version/count/size combinations are rejected.

The performance effect selector reuses parameter slot 35, formerly TUNE, which the
previous firmware forced to zero on every load. Values 0-4 select REVERSE, TREMOLO,
STUTTER, GLITCH and GLIDE; invalid values use REVERSE. The record includes the eight banks
and their per-bank controls. A running effect is not saved. Scale parameters occupy
slots 48-50; invalid values fall back independently to OFF, C and MAJOR.
GLIDE time uses slot 51, 0-2000 ms, with invalid values falling back to 0.

Browser settings use `meldream-emu-settings` and `meldream-emu-smk37-settings`.
The browser does not import the previous firmware's keys or delete them. The master level, language and
board preference also use the `meldream-` prefix.
