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
static void enable(int on)
{
    page = PG_REVERSE + (uint32_t)PV(P_PERF);
    host_enc[ENC_KNOB1] = on ? 1 : -1;
    knobs();
}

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
    uint32_t i, effect;
    app_init();
    for (i = PG_VIB; i <= PG_GLIDE; i++) { tap(BTN_FX); assert(page == i && PG_GROUP[page] == G_FX); }
    tap(BTN_FX); assert(page == PG_VIB);
    tap(BTN_EDIT); assert(page == PG_TAPE);
    set.p[P_SPK] = 2;
    button(BTN_EDIT, 1); fm1_ms += 700u; buttons(); button(BTN_EDIT, 0);
    assert(page == PG_WEAR && PV(P_SPK) == 2);   /* holding EDIT on TAPE cannot reset EQ */
    tap(BTN_EDIT); assert(page == PG_EQ);
    button(BTN_EDIT, 1); fm1_ms += 700u; buttons(); button(BTN_EDIT, 0);
    assert(page == PG_EQ && PV(P_SPK) == 0);
    button(BTN_EDIT, 1); fm1_ms += 700u; buttons(); button(BTN_EDIT, 0);
    assert(PV(P_SPK) == 2);                    /* preserve the EQ undo gesture */
    for (effect = 0; effect < 5u; effect++) {
        for (i = 0; i < NPG; i++) {
            set.p[P_PERF] = (int16_t)effect;
            dirty = 0; enable(1); assert(!dirty && f_perf == effect + 1u);
            page = i;
            assert(PV(P_PERFON) == (int32_t)(page == PG_REVERSE + effect));
            assert(!quiet());                  /* active effects defer flash saves */
            tap(BTN_LFO); assert(page == i && f_perf == effect + 1u);
            button(BTN_LFO, 1); fm1_ms += 600u; buttons();
            assert(page == i && f_perf == effect + 1u);
            button(BTN_LFO, 0); assert(page == i && f_perf == effect + 1u);
            enable(0); assert(!f_perf && !dirty);
            page = i;
            button(BTN_LFO, 1); fm1_ms += 600u; buttons(); button(BTN_LFO, 0);
            assert(page == i && !f_perf);
        }
    }
    set.p[P_PERF] = 2;
    enable(1); assert(f_perf == 3u);
    page = PG_GLITCH;
    assert(!PV(P_PERFON));
    assert(!set_param(P_PERFON, 0) && f_perf == 3u);
    host_enc[ENC_KNOB1] = 1; knobs(); assert(f_perf == 4u && PV(P_PERF) == 3);
    page = PG_STUTTER; host_enc[ENC_KNOB1] = 1; knobs(); assert(f_perf == 3u && PV(P_PERF) == 2);
    enable(0); assert(!f_perf);
    set.steps[0][0] = 60; set.half = 1;
    settings_save(&set, sizeof set); app_init();
    assert(sizeof set == 244 && PV(P_PERF) == 2 && set.steps[0][0] == 60 && set.half == 1 && !f_perf);
    set.p[P_PERF] = 32767;
    settings_save(&set, sizeof set); app_init();
    assert(PV(P_PERF) == 0);                    /* invalid stored selection falls back to REVERSE */

    for (effect = 3; effect <= 4u; effect++) {
        capture(0);
        for (i = 0; i < 400; i++) assert(perf_run(0, effect, 96) == 0);
    }
    for (i = 0; i < MEL_NZONES; i++) {
        const mel_zone_t *z = &MEL_ZONE[i];
        head_t forward, backward;
        uint32_t j;
        int16_t *samples = malloc(z->n * sizeof *samples);
        assert(samples);
        f_perf = 0; head_start(&forward, z, 0, 32767, z->root, 0);
        head_seek(&forward, 0);
        for (j = 0; j < z->n; j++) samples[j] = (int16_t)adpcm_next(&forward);
        f_perf = 1; head_start(&backward, z, 1000, 32767, z->root, 0);
        assert(backward.s[1] == samples[z->n - 1u]);
        assert(backward.s[2] == samples[z->n - 2u]);
        assert(backward.s[3] == samples[z->n - 3u]);
        for (j = 3; j < z->n; j++) assert(adpcm_next(&backward) == samples[z->n - 1u - j]);
        for (j = 0; j < 300u; j++) assert(adpcm_next(&backward) == 0);
        free(samples);
    }
    f_perf = 0;
    {
        int32_t audio[512];
        set.p[P_BSND] = 2; set.p[P_BOCT] = 0; apply();
        f_perf = 1;
        voice[0].note = 76; voice[0].gate = 1; ++voice[0].trig;
#if BOARD_SMK37
        voice[0].velg = 32767;
#endif
        app_audio(audio, 256);
        assert(voice[0].h.reverse && voice[0].h2.reverse && voice[0].amp > 0);
        for (i = 0; i < 600u; i++) app_audio(audio, 256);
        assert(voice[0].ended && !voice[0].amp); /* complete recordings must stop, even with the key held */
        f_perf = 0; app_audio(audio, 256);
        assert(!voice[0].ended && !voice[0].h.reverse && !voice[0].h2.reverse && voice[0].amp > 0);
        f_perf = 1; app_audio(audio, 256);
        assert(voice[0].h.reverse && voice[0].h2.reverse && !voice[0].ended);
        voice[0].gate = 0;
        for (i = 0; i < 100u; i++) app_audio(audio, 256);
        f_perf = 0; set.p[P_BSND] = 0; apply();
    }
    capture(256);
    for (i = 0; i < 384u; i++) {
        int32_t y = perf_run(1234, 3, 96);
        if (i % 96u >= 64u) assert(y == (int32_t)(161u + i % 96u) * 2);
    }
    assert(perf_len == 96u && perf_have == 256u);
    capture(256); perf_run(0, 3, 100000u);
    assert(perf_len == 256u);                  /* tempo slices cannot read beyond recorded history */
    capture(PERF_N + 100u); perf_run(0, 3, 100000u);
    assert(perf_len == PERF_N);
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
    for (effect = 2; effect <= 4u; effect++) {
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
    for (effect = 2; effect <= 4u; effect++) {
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
    for (i = 0; i < 5u; i++) {
        uint32_t ready;
        page = PG_REVERSE + i;
        set.p[P_PERF] = (int16_t)i;
        f_perf = 0; ready = stage_hash();
        f_perf = i + 1u; assert(stage_hash() != ready);
    }
    puts("FX navigation/ENABLE, idle LFO, persistence, complete sample reverse, tremolo, stutter, glitch and bypass: OK");
    return 0;
}
