/* SPDX-License-Identifier: GPL-3.0-only */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#define DINGHY_HOST 1
#define main host_main
#include "../firmware/src/mel.c"
#undef main

static void rotate(uint32_t encoder, int32_t clicks)
{
    fm1_ms += 200u;
    host_enc[encoder] = clicks;
    knobs();
}

int main(void)
{
    uint32_t i, k;
    app_init();
    assert(MEL_NSETS == 11u);
    {
        uint64_t settings, system, keys;
        assert(sizeof set == 262u && PV(P_BRIGHT) == 0);
        go_group(G_SETUP); go_group(G_SETUP); go_group(G_SETUP);
        assert(page == PG_LIGHTS);
        rotate(ENC_KNOB1, 50);
        assert(PV(P_BRIGHT) == 50 && host_backlight_ns == 2000u);
        set.p[P_LIGHTS] = LIGHT_SETUP; lights_apply(); settings = host_backlight;
        assert(settings & (1ull << BTN_FX));
        assert(!(settings & (1ull << BTN_PLAY)));
        set.p[P_LIGHTS] = LIGHT_SYSTEM; lights_apply(); system = host_backlight;
        assert(system & (1ull << BTN_PLAY));
        assert(!(system & settings));
        set.p[P_LIGHTS] = LIGHT_KEYS; lights_apply(); keys = host_backlight;
#if BOARD_SMK37
        assert(keys == 0);                     /* the SMK's keys have no LEDs; pads provide the background */
        fm1_ms += 40u; smk_leds();
        assert(padled_rgb[0] && padled_rgb[1]);
#else
        assert(keys == ((1ull << 27) - 1u) << 14);
#endif
        set.p[P_LIGHTS] = LIGHT_ALL; lights_apply();
        assert(host_backlight == (settings | system | keys));
        fm1_led_key(BTN_PLAY, 1);
        set.p[P_BRIGHT] = 0; lights_apply();
        assert(host_backlight_ns == 0 && (host_leds & (1ull << BTN_PLAY)));
        set.p[P_BRIGHT] = 65; set.p[P_LIGHTS] = LIGHT_SYSTEM;
        settings_save(&set, sizeof set); app_init();
        assert(PV(P_BRIGHT) == 65 && PV(P_LIGHTS) == LIGHT_SYSTEM && host_backlight_ns == 2600u);
        set.p[P_BRIGHT] = 101; set.p[P_LIGHTS] = 4;
        settings_save(&set, sizeof set); app_init();
        assert(PV(P_BRIGHT) == 0 && PV(P_LIGHTS) == LIGHT_ALL);
        page = PG_PLAY;
    }
    {
        uint8_t idle[88u * 80u], playing[88u * 80u];
        assert(SPR_ORGAN.w == 88u && SPR_ORGAN.h == 80u && SPR_ORGAN.nframes == 4u);
        spr_unpack(&SPR_ORGAN, 0, idle);
        for (i = 1; i < 4u; i++) {
            uint32_t opaque = 0;
            spr_unpack(&SPR_ORGAN, i, playing);
            assert(memcmp(idle, playing, sizeof idle) != 0);
            for (k = 0; k < sizeof playing; k++)
                if (playing[k] & 15u) opaque++;
            assert(opaque > 1000u && opaque < sizeof playing);
        }
    }
    to_instrument(5);
    rotate(ENC_ALGORITHM, 1);
    assert(PV(P_SOUND) == 6 && PV(P_BPM) == 90);
    rotate(ENC_ALGORITHM, 1);
    assert(PV(P_SOUND) == 7);
    rotate(ENC_ALGORITHM, 100);
    assert(PV(P_SOUND) == 7);
    rotate(ENC_ALGORITHM, -100);
    assert(PV(P_SOUND) == 5);
    rotate(ENC_ALGORITHM, 1);
#if !BOARD_SMK37
    rotate(ENC_PRESETS, 1);
    assert(PV(P_SOUND) == 8);                  /* skip the other piano variants */
    rotate(ENC_PRESETS, -1);
    assert(PV(P_SOUND) == 6);                  /* remember Kawai */
    rotate(ENC_PRESETS, 100);
    assert(PV(P_SOUND) == 10);
    rotate(ENC_PRESETS, -100);
    assert(PV(P_SOUND) == 0);
#endif
    to_instrument(2);
    rotate(ENC_ALGORITHM, 100);
    assert(PV(P_SOUND) == 2 && PV(P_BPM) == 90);
    rotate(ENC_SELECT, 1);
    assert(PV(P_BPM) == 91 && PV(P_SOUND) == 2);
    rotate(ENC_SELECT, -1000);
    assert(PV(P_BPM) == 40);
    rotate(ENC_SELECT, 1000);
    assert(PV(P_BPM) == 240);
    to_instrument(5);
    assert(PV(P_SOUND) == 6);
#if BOARD_SMK37
    to_instrument(2);
    host_qput(0, 5 << 8 | 100);
    smk_pads();
    assert(PV(P_SOUND) == 6);                  /* piano pad recalls the selected variant */
    host_qput(0, 13 << 8 | 100);
    smk_pads();
    assert(PV(P_BSND) == 7);
    smk_leds();
    assert(padled_rgb[5] != 0 && padled_rgb[13] != 0);
#endif
    set.p[P_TONE] = 45;
    play_keep();
    settings_save(&set, sizeof set);
    memset(&set, 0, sizeof set);
    app_init();
    assert(PV(P_SOUND) == 6 && PV(P_TONE) == 45 && set.variant[5] == 1);
    set.variant[5] = 255;
    set.p[P_SOUND] = 0;
    settings_save(&set, sizeof set);
    app_init();
    to_instrument(5);
    assert(PV(P_SOUND) == 5);                  /* reject corrupt stored variants */
    {
        mel_set15_t old = {0};
        old.ver = 15; old.np = NP;
        for (i = 0; i < NP; i++) old.p[i] = PINFO[i][2];
        old.p[P_SOUND] = 5; old.p[P_BSND] = 3;
        old.steps[0][0] = 60;
        for (i = 0; i < 6u; i++)
            for (k = 0; k < NPLAY; k++) old.play[i][k] = MEL_SET_PLAY[i][k];
        old.play[5][0] = 82;
        settings_save(&old, sizeof old);
        memset(&set, 0, sizeof set);
        app_init();
        assert(PV(P_SOUND) == 5 && PV(P_BSND) == 3 && PV(P_TONE) == 82 && set.steps[0][0] == 60);
        assert(set.play[6][0] == MEL_SET_PLAY[6][0]);
        old.ver = 14; old.p[P_SOUND] = 4; old.p[P_BSND] = 6;
        old.play[4][0] = 77;
        settings_save(&old, sizeof old);
        memset(&set, 0, sizeof set);
        app_init();
        assert(PV(P_SOUND) == 5 && PV(P_BSND) == 5 && PV(P_TONE) == 77);
    }
    {
        mel_set10_t old = {0};
        old.ver = 10; old.np = NP - 1u;
        for (i = 0; i < NP - 1u; i++) old.p[i] = PINFO[i][2];
        old.p[P_BRIGHT] = 70; old.p[P_LIGHTS] = 3; // old EQ frequency and high gain
        old.steps[0][0] = 64;
        settings_save(&old, sizeof old); app_init();
        assert(PV(P_BRIGHT) == 0 && PV(P_LIGHTS) == LIGHT_ALL && set.steps[0][0] == 64);
    }
    page = PG_PLAY;
    to_instrument(0);
    for (i = 1; i <= NINSTRUMENTS; i++) {
        host_edges = 1u << BTN_HOME;
        buttons();
        assert(sound_family((uint32_t)PV(P_SOUND)) == i % NINSTRUMENTS);
    }
    for (i = 0; i < MEL_NZONES; i++) {
        head_t h = {0};
        const mel_zone_t *z = &MEL_ZONE[i];
        int32_t peak = 0;
        assert(z->n > z->ls && z->ls % MEL_CK == 0);
        assert(z->kind == 0 || z->kind == 3);
        assert(z->off + (z->kind == 0 ? z->n / 32u * 17u : z->n / 2u) <= sizeof MEL_DATA);
        head_start(&h, z, 0, 32767, z->root, 0);
        for (k = 0; k < z->n + 1024u; k++) {
            int32_t sample = adpcm_next(&h);
            assert(h.pos < z->n && sample >= -32768 && sample <= 32767);
            if (sample < 0) sample = -sample;
            if (sample > peak) peak = sample;
        }
        assert(peak > 100);                     /* each root plays, including across its loop */
    }
    puts("Instrument controls, persistence, migration and every sample loop: OK");
    return 0;
}
