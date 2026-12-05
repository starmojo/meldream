/* SPDX-License-Identifier: GPL-3.0-only */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#define DINGHY_HOST 1
#define main host_main
#include "../firmware/src/mel.c"
#undef main

static uint32_t frame(void)
{
    uint32_t i, hash = 2166136261u;
    fm1_ms += 50u;
    draw_stage();
    for (i = STAGE_Y * 240u; i < (STAGE_Y + STAGE_H) * 240u; i++)
        hash = (hash ^ fb[i]) * 16777619u;
    return hash;
}

int main(void)
{
    uint32_t family, i, before, previous = 0;
    app_init();
    draw_header(0);
    draw_plate();
    assert(fb[22u * 240u + 239u] == RGB(8, 7, 18));
    assert(fb[239u * 240u + 239u] == RGB(8, 7, 18));
    for (family = 0; family < NINSTRUMENTS; family++) {
        page = PG_PLAY;
        set.p[P_SOUND] = (int16_t)family;
        set.p[P_BSND] = 0;
        apply();
        assert(stage_moves());
        for (i = 0; i < 16u; i++) frame();
        for (i = 0; i < NINSTRUMENTS; i++)
            assert(fb[(STAGE_Y + 24u + i * 8u) * 240u + 5u] == (i == family ? C_LAMPT : C_SKIRT));
        before = frame();
        assert(before != previous);
        previous = before;
        for (i = 0; i < 32u; i++) frame();
        assert(frame() != before);
    }
    page = PG_LAYER;
    set.p[P_BSND] = 2;
    set.p[P_BMIX] = 0;
    apply();
    assert(stage_moves());
    before = frame();
    set.p[P_BMIX] = 100;
    apply();
    for (i = 0; i < 16u; i++) frame();
    assert(frame() != before);
    before = C_LAMPT;
    set.p[P_COLOR] = (int16_t)((PV(P_COLOR) + 1) % 6);
    apply();
    assert(C_LAMPT != before);
    puts("Hardware UI without DINGHY_WEB: dark theme, eight tunnel selectors, idle animation, layer mix and colour: OK");
    return 0;
}
