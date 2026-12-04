/* SPDX-License-Identifier: GPL-3.0-only */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#define DINGHY_HOST 1
#define main host_main
#include "../firmware/src/mel.c"
#undef main

static void button(uint32_t id, int down)
{
    uint32_t bit = 1u << id;
    fm1_ms += 10u;
    if (down) { fm1_in.buttons |= bit; host_edges |= bit; }
    else { fm1_in.buttons &= ~bit; host_rel |= bit; }
    buttons();
}

static void tap(uint32_t id) { button(id, 1); button(id, 0); }

static void capture(uint32_t n)
{
    uint32_t i;
    perf_w = perf_have = perf_mode = perf_pos = perf_phase = perf_left = perf_fade = 0;
    perf_len = perf_start = 0;
    perf_last = perf_from = 0;
    perf_rng = 0x735001u;
    for (i = 0; i < n; i++)
        assert(perf_run((int32_t)(i + 1u) * 2, 0, 96) == (int32_t)(i + 1u) * 2);
}

static uint32_t stage_hash(void)
{
    uint32_t i, h = 2166136261u;
    draw_stage();
    for (i = STAGE_Y * 240u; i < (STAGE_Y + STAGE_H) * 240u; i++) h = (h ^ fb[i]) * 16777619u;
    return h;
}

int main(void)
{
    uint32_t i, effect, first, release;
    app_init();
    tap(BTN_EDIT); assert(page == PG_TAPE);
    tap(BTN_EDIT); assert(page == PG_WEAR);
    tap(BTN_EDIT); assert(page == PG_EQ);
    tap(BTN_EDIT); assert(page == PG_TAPE);
    set.p[P_SPK] = 2;
    button(BTN_EDIT, 1); fm1_ms += 700u; buttons(); button(BTN_EDIT, 0);
    assert(page == PG_WEAR && PV(P_SPK) == 2);   /* holding TAPE cannot reset EQ */
    tap(BTN_EDIT); assert(page == PG_EQ);
    button(BTN_EDIT, 1); fm1_ms += 700u; buttons(); button(BTN_EDIT, 0);
    assert(page == PG_EQ && PV(P_SPK) == 0);
    button(BTN_EDIT, 1); fm1_ms += 700u; buttons(); button(BTN_EDIT, 0);
    assert(PV(P_SPK) == 2);                    /* preserve the EQ undo gesture */
    for (first = 0; first < 2; first++) {
        for (release = 0; release < 2; release++) {
            uint32_t a = first ? BTN_EDIT : BTN_LFO, b = first ? BTN_LFO : BTN_EDIT;
            page = PG_PLAY;
            button(a, 1);
            if (!first) assert(f_perf == 1u && page == PG_PLAY);
            button(b, 1); assert(page == PG_PERF && !f_perf);
            fm1_ms += 700u; buttons();
            button(release ? a : b, 0); assert(page == PG_PERF && !f_perf);
            button(release ? b : a, 0); assert(page == PG_PERF && !f_perf);
            assert(PV(P_SPK) == 2);
        }
    }
    for (effect = 0; effect < 4u; effect++) {
        for (i = 0; i < NPG; i++) {
            page = i; set.p[P_PERF] = (int16_t)effect;
            button(BTN_LFO, 1); assert(f_perf == effect + 1u && page == i);
            fm1_ms += 700u; buttons(); assert(f_perf == effect + 1u);
            assert(!quiet());                  /* no flash saves while a frozen slice sounds */
            button(BTN_LFO, 0); assert(!f_perf && page == i);
        }
    }
    page = PG_PERF;
    set.p[P_PERF] = 0;
    host_enc[ENC_KNOB1] = 2; knobs();
    assert(PV(P_PERF) == 2);
#if BOARD_SMK37
    smk_undo(); assert(PV(P_PERF) == 0);
    smk_undo(); assert(PV(P_PERF) == 2);
#endif
    set.steps[0][0] = 60; set.half = 1;
    settings_save(&set, sizeof set); app_init();
    assert(sizeof set == 252 && PV(P_PERF) == 2 && set.steps[0][0] == 60 && set.half == 1 && !f_perf);
    set.p[P_PERF] = 32767;
    settings_save(&set, sizeof set); app_init();
    assert(PV(P_PERF) == 0);                    /* invalid stored selection falls back to REVERSE */

    for (effect = 1; effect <= 4u; effect++) {
        if (effect == 2u) continue;
        capture(0);
        for (i = 0; i < 400; i++) assert(perf_run(0, effect, 96) == 0);
    }
    capture(256);
    for (i = 0; i < 256; i++) {
        int32_t y = perf_run(1234, 1, 96);
        if (i >= 64u) assert(y == (int32_t)(256u - i) * 2);
    }
    assert(perf_pos == 0 && perf_have == 256);
    for (i = 0; i < 256; i++) {
        int32_t y = perf_run(1234, 1, 96);
        if (i >= 64u) assert(y == (int32_t)(256u - i) * 2);
    }
    capture(256);
    for (i = 0; i < 384u; i++) {
        int32_t y = perf_run(1234, 3, 96);
        if (i % 96u >= 64u) assert(y == (int32_t)(161u + i % 96u) * 2);
    }
    assert(perf_len == 96u && perf_have == 256u);
    capture(256); perf_run(0, 3, 100000u);
    assert(perf_len == 256u);                  /* tempo slices cannot read beyond recorded history */
    capture(PERF_N + 100u); perf_run(0, 1, 96);
    assert(perf_len == PERF_N);
    for (i = 64; i < PERF_N; i++) {
        int32_t y = perf_run(0, 1, 96);
        assert(y >= 0 && y <= (int32_t)(PERF_N + 100u) * 2);
    }
    capture(256);
    f_perf_inc = 0x80000000u / 128u;
    {
        int32_t min = 10000, max = 0;
        for (i = 0; i < 512; i++) {
            int32_t y = perf_run(10000, 2, 128);
            if (i >= 64u) { if (y < min) min = y; if (y > max) max = y; }
        }
        assert(min <= 1 && max >= 9990);
    }
    capture(256);
    {
        uint32_t directions = 0, muted = 0;
        for (i = 0; i < 10000u; i++) {
            int32_t y = perf_run(1234, 4, 128);
            assert(y >= 0 && y <= 512);
            directions |= perf_dir < 0 ? 1u : 2u;
            muted |= (uint32_t)perf_mute;
        }
        assert(directions == 3u && muted);
    }
    for (effect = 1; effect <= 4u; effect++) {
        capture(256);
        for (i = 0; i < 200; i++) perf_run(10000, effect, 128);
        {
            int32_t last = perf_last;
            assert(perf_run(1000, 0, 128) == last);
        }
        for (i = 0; i < 64; i++) perf_run(1000, 0, 128);
        assert(perf_last == 1000 && !perf_mode);
    }
    capture(0);
    for (i = 0; i < PERF_N; i++) perf_run(i & 1u ? 65535 : -65535, 0, 96);
    for (effect = 1; effect <= 4u; effect++) {
        for (i = 0; i < 1000; i++) {
            int32_t y = perf_run(i & 1u ? 65535 : -65535, effect, 96);
            assert(y >= -65535 && y <= 65535);
        }
    }
    f_perf = 0;
    for (i = 0; i < NPG; i++) {
        page = i;
        draw_stage(); draw_plate();            /* all page and control tables must stay aligned */
    }
    set.p[P_LOOK] = 0;
    for (i = P_WOW; i <= P_CRUSH; i++) {
        uint32_t before;
        page = i <= P_HISS ? PG_TAPE : PG_WEAR;
        set.p[i] = 0; before = stage_hash();
        set.p[i] = 100; assert(stage_hash() != before);
        set.p[i] = 0;
    }
    page = PG_EQ; set.p[P_SPK] = 0;
    {
        uint32_t flat = stage_hash();
        for (i = 1; i < 4u; i++) { set.p[P_SPK] = (int16_t)i; assert(stage_hash() != flat); }
    }
    page = PG_PERF;
    for (i = 0; i < 4u; i++) {
        uint32_t ready;
        set.p[P_PERF] = (int16_t)i;
        f_perf = 0; ready = stage_hash();
        f_perf = i + 1u; assert(stage_hash() != ready);
    }
    puts("Performance controls, chord order, persistence, reverse, tremolo, stutter, glitch and release: OK");
    return 0;
}
