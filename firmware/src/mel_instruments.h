/* SPDX-License-Identifier: GPL-3.0-only */
/* PRESETS chooses a family; ALGORITHM chooses a recorded sample bank in it. */
#define NINSTRUMENTS 8u
_Static_assert(MEL_NSETS == 8u, "Run tools/gen_meldream_tapes.py for the Meldream banks");
static const uint8_t INST_FIRST[NINSTRUMENTS] = {0, 1, 2, 3, 4, 5, 6, 7};
static const uint8_t INST_COUNT[NINSTRUMENTS] = {1, 1, 1, 1, 1, 1, 1, 1};
static const char *const INST_NAME[NINSTRUMENTS] = {
    "FLUTE", "CHOIR", "CELLO", "ORCHESTRA", "ORGAN", "PIPE ORGAN", "STRINGS", "VIBES"};
static const char *const INST_VARIANT[MEL_NSETS] = {
    "ORIGINAL", "ORIGINAL", "ORIGINAL", "ORIGINAL", "ORIGINAL", "ORIGINAL", "ORIGINAL", "ORIGINAL"};
static uint32_t sound_family(uint32_t sound)
{
    uint32_t i;
    for (i = 1; i < NINSTRUMENTS; i++)
        if (sound < INST_FIRST[i]) break;
    return i - 1u;
}
