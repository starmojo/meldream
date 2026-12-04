/* SPDX-License-Identifier: GPL-3.0-only */
/* PRESETS chooses a family; ALGORITHM chooses a recorded sample bank in it. */
#define NINSTRUMENTS 7u
_Static_assert(MEL_NSETS == 10u, "Run tools/gen_meldream_tapes.py for the Meldream banks");
static const uint8_t INST_FIRST[NINSTRUMENTS] = {0, 1, 2, 3, 5, 7, 8};
static const uint8_t INST_COUNT[NINSTRUMENTS] = {1, 1, 1, 2, 2, 1, 2};
static const char *const INST_NAME[NINSTRUMENTS] = {
    "FLUTE", "CHOIR", "CELLO", "BRASS", "STRINGS", "WOODWIND", "M300"};
static const char *const INST_VARIANT[MEL_NSETS] = {
    "MKII", "COMBINED", "ORIGINAL", "GC3", "MKII", "MKII VIOLINS", "SECTION", "2", "A", "B"};
static uint32_t sound_family(uint32_t sound)
{
    uint32_t i;
    for (i = 1; i < NINSTRUMENTS; i++)
        if (sound < INST_FIRST[i]) break;
    return i - 1u;
}
