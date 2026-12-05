/* SPDX-License-Identifier: GPL-3.0-only */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#define DINGHY_HOST 1
#define main host_main
#include "../firmware/src/mel.c"
#undef main

static void block(void)
{
    int32_t mix[SUB] = {0}, tape[SUB] = {0};
    uint32_t v;
    for (v = 0; v < NV; v++) voice_sub(v, mix, tape, 0, 0, ONE, 1000);
}

static void prepare(int32_t ms)
{
    memset(voice, 0, sizeof voice);
    glide_prev_note = 255u;
    set.p[P_GLIDE] = (int16_t)ms;
    set.p[P_BSND] = 2;
    set.p[P_BOCT] = 1;
    set.p[P_BDET] = 0;
    apply();
    f_perf = 5;
}

int main(void)
{
    uint32_t i, blocks;
    int32_t previous_up, previous_down;
    app_init();
    assert(!PV(P_GLIDE) && !p_glide_blocks);
    prepare(0);
    note_on(60); block(); note_on(72); block();
    assert(!voice[1].glide16 && !voice[1].glide_left);
    prepare(1000);
    blocks = p_glide_blocks;
    assert(blocks * SUB >= FS && (blocks - 1u) * SUB < FS);
    note_on(60); block(); assert(!voice[0].glide16); /* first note has no artificial starting pitch */
    note_on(72); block();
    assert(voice[1].glide16 < 0 && voice[1].glide_left == blocks - 1u);
    assert(voice[1].h.frac == ((step_of((60 - (int32_t)voice[1].h.z->root) * 1600) >> voice[1].h.z->sh) * SUB & 65535u));
    assert(voice[1].h2.frac == ((step_of((72 - (int32_t)voice[1].h2.z->root) * 1600) >> voice[1].h2.z->sh) * SUB & 65535u));
    note_on(67); block();
    assert(voice[2].glide16 > 0);
    assert(voice[0].gate && voice[1].gate && voice[2].gate); /* chords remain polyphonic */
    previous_up = voice[1].glide16; previous_down = voice[2].glide16;
    for (i = 0; i < blocks; i++) {
        block();
        assert(voice[1].glide16 >= previous_up && voice[1].glide16 <= 0);
        assert(voice[2].glide16 <= previous_down && voice[2].glide16 >= 0);
        previous_up = voice[1].glide16; previous_down = voice[2].glide16;
    }
    assert(!voice[1].glide16 && !voice[2].glide16 && !voice[1].glide_left && !voice[2].glide_left);
    prepare(2000); note_on(72); block(); note_on(60); block();
    assert(voice[1].glide16 > 0);
    f_perf = 0; block(); assert(!voice[1].glide16 && !voice[1].glide_left);
    prepare(1000); note_on(60); block(); note_on(72); block();
    set.p[P_GLIDE] = 0; apply(); block(); assert(!voice[1].glide16);
    prepare(1000);
    f_perf = 2; note_on(60); block(); note_on(72); block(); assert(!voice[1].glide16);
    page = PG_GLIDE; f_perf = 0; set.p[P_PERF] = 4; set.p[P_GLIDE] = 0;
    host_enc[ENC_KNOB2] = 1; knobs(); assert(PV(P_GLIDE) == 10);
    set.p[P_GLIDE] = 750; f_perf = 5;
    settings_save(&set, sizeof set); app_init();
    assert(PV(P_GLIDE) == 750 && PV(P_PERF) == 4 && !f_perf && glide_prev_note == 255u);
    set.p[P_GLIDE] = 32767; settings_save(&set, sizeof set); app_init(); assert(!PV(P_GLIDE));
    puts("GLIDE: zero default, polyphony, upward/downward pitch, both layers, exact duration, bypass and settings: OK");
    return 0;
}
