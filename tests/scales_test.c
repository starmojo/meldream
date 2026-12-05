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

int main(void)
{
    uint32_t i;
    /* A real format-18 layout, independent of the current parameter count. */
    struct {
        uint8_t ver, np, half, rsv;
        int16_t p[48];
        uint8_t steps[16][4];
        int16_t play[8][4];
        uint8_t variant[8];
    } old;
    app_init();
    assert(!PV(P_SCALE) && !PV(P_ROOT) && !PV(P_MODE));
    assert(sizeof old == 236u && sizeof set == 244u);
    memset(&old, 0, sizeof old);
    old.ver = 18; old.np = 48; old.half = 1;
    memcpy(old.p, set.p, sizeof old.p);
    memcpy(old.play, set.play, sizeof old.play);
    old.p[P_PERF] = 2; old.p[P_BRIGHT] = 60;
    old.steps[0][0] = 60; old.steps[7][2] = 76;
    old.play[2][0] = 43;
    settings_save(&old, sizeof old); app_init();
    assert(set.ver == 20 && set.np == NP && set.half == 1 && !PV(P_GLIDE));
    assert(PV(P_PERF) == 2 && PV(P_BRIGHT) == 60);
    assert(!memcmp(set.steps, old.steps, sizeof old.steps));
    assert(!memcmp(set.play, old.play, sizeof old.play));
    assert(!memcmp(set.variant, old.variant, sizeof old.variant));
    assert(!PV(P_SCALE) && !PV(P_ROOT) && !PV(P_MODE));
    set.p[P_SCALE] = 1; set.p[P_ROOT] = 9; set.p[P_MODE] = 5;
    settings_save(&set, sizeof set); app_init();
    assert(PV(P_SCALE) == 1 && PV(P_ROOT) == 9 && PV(P_MODE) == 5);
    for (i = P_SCALE; i <= P_MODE; i++) set.p[i] = 32767;
    settings_save(&set, sizeof set); app_init();
    assert(!PV(P_SCALE) && !PV(P_ROOT) && !PV(P_MODE));
#if !BOARD_SMK37
    {
        static const int8_t intervals[11][8] = {
            {0, 2, 4, 5, 7, 9, 11, -1}, {0, 2, 3, 5, 7, 8, 10, -1},
            {0, 2, 3, 5, 7, 8, 11, -1}, {0, 2, 3, 5, 7, 9, 11, -1},
            {0, 2, 4, 7, 9, -1}, {0, 3, 5, 7, 10, -1},
            {0, 2, 3, 5, 7, 9, 10, -1}, {0, 1, 3, 5, 7, 8, 10, -1},
            {0, 2, 4, 6, 7, 9, 11, -1}, {0, 2, 4, 5, 7, 9, 10, -1},
            {0, 1, 3, 5, 6, 8, 10, -1}
        };
        uint32_t mode, root, note, j, first, release;
        set.p[P_SCALE] = 1;
        for (mode = 0; mode < 11u; mode++)
            for (root = 0; root < 12u; root++) {
                set.p[P_MODE] = (int16_t)mode; set.p[P_ROOT] = (int16_t)root;
                for (note = 0; note < 128u; note++) {
                    int expected = 0;
                    for (j = 0; intervals[mode][j] >= 0; j++)
                        if (note % 12u == (root + (uint32_t)intervals[mode][j]) % 12u) expected = 1;
                    assert(scale_key(note) == expected);
                }
            }
        for (first = 0; first < 2u; first++)
            for (release = 0; release < 2u; release++) {
                uint32_t a = first ? BTN_OCT_UP : BTN_OCT_DOWN, b = first ? BTN_OCT_DOWN : BTN_OCT_UP;
                page = PG_PLAY; set.p[P_OCT] = 0;
                button(a, 1); assert(!PV(P_OCT));
                button(b, 1); assert(page == PG_SCALE && !PV(P_OCT));
                fm1_ms += 5100u; buttons(); /* host recovery must neither shift octave nor repeat the chord */
                button(release ? a : b, 0); button(release ? b : a, 0);
                assert(page == PG_SCALE && !PV(P_OCT));
            }
        button(BTN_OCT_UP, 1); assert(!PV(P_OCT));
        button(BTN_OCT_UP, 0); assert(PV(P_OCT) == 1);
        button(BTN_OCT_DOWN, 1); button(BTN_OCT_DOWN, 0); assert(!PV(P_OCT));
        set.p[P_SCALE] = 0; set.p[P_ROOT] = 0; set.p[P_MODE] = 0;
        host_enc[ENC_KNOB1] = 1; host_enc[ENC_KNOB2] = 9; host_enc[ENC_KNOB3] = 5; knobs();
        assert(PV(P_SCALE) == 1 && PV(P_ROOT) == 9 && PV(P_MODE) == 5);
        set.p[P_LIGHTS] = LIGHT_KEYS; apply();
        set.p[P_PITCH] = 2;
        for (j = 0; j <= 100u; j += 50u) {
            set.p[P_BRIGHT] = (int16_t)j; apply(); app_loop();
            assert(host_backlight_ns == j * 40u);
            for (i = 0; i < 27u; i++) {
                assert(((host_backlight >> KEY_LED(i)) & 1u) == (uint32_t)scale_key(KEY0 + 2u + i));
                assert(!(host_leds & ((uint64_t)1 << KEY_LED(i))));
            }
        }
        set.p[P_BRIGHT] = 0; apply();
        /* An out-of-scale key still sounds, lights and sends its original pitch. */
        for (i = 0; scale_key(KEY0 + 2u + i); i++) {}
        fm1_in.notes = 1u << i; app_loop();
        assert(in_get(KEY0 + 2u + i) & S_KEY);
        for (j = 0; j < 20u; j++) { int32_t audio[512]; app_audio(audio, 256); }
        app_loop();
        assert(host_leds & ((uint64_t)1 << KEY_LED(i)));
        fm1_in.notes = 0; app_loop();
        assert(!(in_get(KEY0 + 2u + i) & S_KEY));
        set.p[P_SCALE] = 0; apply();
        assert(host_backlight >> 14);
        assert(!scale_key(60));
        button(BTN_HOME, 1); button(BTN_HOME, 0); assert(page == PG_PLAY);
    }
#else
    button(BTN_OCT_DOWN, 1); button(BTN_OCT_UP, 1);
    assert(page != PG_SCALE && !scale_key(60));
    button(BTN_OCT_DOWN, 0); button(BTN_OCT_UP, 0);
#endif
    puts("Scale tables, controls, lighting, format-18 migration and persistence: OK");
    return 0;
}
