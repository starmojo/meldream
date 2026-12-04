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
The installer must state the reset before installation confirmation. No legacy data migration is provided.

Only settings format 18 with the current parameter count and record size loads. Invalid parameter values
use defaults; invalid variants reset to the first variant; invalid pattern notes become empty cells.
Versions 6-17 are rejected. The eight-bank sample replacement resets all previous settings and the pattern;
old sound indices and per-bank controls are not migrated. Half-speed and the pattern must reset when no valid record loads.
Subsequent updates retain valid Meldream records.

The performance effect selector reuses parameter slot 35, formerly TUNE, which the
previous firmware forced to zero on every load. Values 0-3 select REVERSE, TREMOLO,
STUTTER and GLITCH; invalid values use REVERSE. The current format 18 uses a 236-byte record,
including the eight banks and their per-bank controls. A running effect is not saved.

Browser settings use `meldream-emu-settings` and `meldream-emu-smk37-settings`.
The browser does not import the previous firmware's keys or delete them. The master level, language and
board preference also use the `meldream-` prefix.
