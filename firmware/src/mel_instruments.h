/* SPDX-License-Identifier: GPL-3.0-only */
/* PRESETS chooses a family; ALGORITHM chooses a recorded sample bank in it. */
#define NINSTRUMENTS 9u
_Static_assert(MEL_NSETS == 11u, "Run tools/gen_meldream_tapes.py for the Meldream banks");
static const uint8_t INST_FIRST[NINSTRUMENTS] = {0, 1, 2, 3, 4, 5, 8, 9, 10};
static const uint8_t INST_COUNT[NINSTRUMENTS] = {1, 1, 1, 1, 1, 3, 1, 1, 1};
static const char *const INST_NAME[NINSTRUMENTS] = {
    "FLUTE", "CHOIR", "CELLO", "VIBES", "SAX", "PIANO", "VIOLIN", "ORGAN", "ORCHESTRA"};
static const char *const PIANO_VARIANT[3] = {"STEINWAY", "KAWAI", "KNIGHT"};
static uint32_t sound_family(uint32_t sound)
{
    uint32_t i;
    for (i = 1; i < NINSTRUMENTS; i++)
        if (sound < INST_FIRST[i]) break;
    return i - 1u;
}
