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
    assert(STORE_MAGIC == 0x52444C4Du);
#if BOARD_SMK37
    {
        uint8_t tag[16];
        smk_owner_tag(tag);
        assert(!memcmp(tag, "SMK37DATAMELDREM", sizeof tag));
    }
#endif
    app_init();
    assert(MEL_NSETS == 10u);
    {
        uint64_t settings, system, keys;
        assert(sizeof set == 252u && PV(P_BRIGHT) == 0);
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
    for (i = 0; i < NINSTRUMENTS; i++) {
        uint32_t first = INST_FIRST[i], last = first + INST_COUNT[i] - 1u;
        to_instrument(i);
        rotate(ENC_ALGORITHM, -100);
        assert(PV(P_SOUND) == (int32_t)first);
        rotate(ENC_ALGORITHM, 100);
        assert(PV(P_SOUND) == (int32_t)last && PV(P_BPM) == 90);
        rotate(ENC_ALGORITHM, 1);
        assert(PV(P_SOUND) == (int32_t)last);
        to_instrument((i + 1u) % NINSTRUMENTS);
        to_instrument(i);
        assert(PV(P_SOUND) == (int32_t)last);
    }
    to_instrument(3);
#if !BOARD_SMK37
    rotate(ENC_PRESETS, 1);
    assert(PV(P_SOUND) == 6);                  /* skip the other brass variant */
    rotate(ENC_PRESETS, -1);
    assert(PV(P_SOUND) == 4);                  /* remember MkII brass */
    rotate(ENC_PRESETS, 100);
    assert(PV(P_SOUND) == 9);
    rotate(ENC_PRESETS, -100);
    assert(PV(P_SOUND) == 0);
#else
    to_instrument(2);
    host_qput(0, 3 << 8 | 100);
    smk_pads();
    assert(PV(P_SOUND) == 4);
    host_qput(0, 11 << 8 | 100);
    smk_pads();
    assert(PV(P_BSND) == 5);                   /* layer recalls the same brass variant */
    smk_leds();
    assert(padled_rgb[3] != 0 && padled_rgb[11] != 0);
    fm1_ms += 200u;
    host_qput(0, 11 << 8 | 100);
    smk_pads();
    assert(PV(P_BSND) == 0);
#endif
    to_instrument(2);
    rotate(ENC_SELECT, 1);
    assert(PV(P_BPM) == 91 && PV(P_SOUND) == 2);
    rotate(ENC_SELECT, -1000);
    assert(PV(P_BPM) == 40);
    rotate(ENC_SELECT, 1000);
    assert(PV(P_BPM) == 240);
    to_instrument(3);
    set.p[P_TONE] = 45;
    play_keep();
    settings_save(&set, sizeof set);
    memset(&set, 0, sizeof set);
    app_init();
    assert(PV(P_SOUND) == 4 && PV(P_TONE) == 45 && set.variant[3] == 1);
    set.variant[3] = 255;
    set.p[P_SOUND] = 0;
    settings_save(&set, sizeof set);
    app_init();
    to_instrument(3);
    assert(PV(P_SOUND) == 3);                  /* reject corrupt stored variants */
    {
        mel_set_t invalid = set;
        invalid.p[P_SOUND] = 5;
        invalid.steps[0][0] = 60;
        invalid.half = 1;
        for (i = 6; i < SET_VER; i++) {
            invalid.ver = (uint8_t)i;
            settings_save(&invalid, sizeof invalid);
            app_init();
            assert(PV(P_SOUND) == PINFO[P_SOUND][2] && !set.half && !set.steps[0][0]);
        }
        invalid.ver = SET_VER;
        invalid.np = NP - 1;
        settings_save(&invalid, sizeof invalid); app_init();
        assert(!set.steps[0][0]);
        invalid.np = NP;
        invalid.p[P_SOUND] = 32767;
        invalid.steps[0][0] = 255;
        settings_save(&invalid, sizeof invalid); app_init();
        assert(PV(P_SOUND) == PINFO[P_SOUND][2] && !set.steps[0][0]);
    }
    page = PG_PLAY;
    to_instrument(0);
    for (i = 1; i <= NINSTRUMENTS; i++) {
        host_edges = 1u << BTN_HOME;
        buttons();
        assert(sound_family((uint32_t)PV(P_SOUND)) == i % NINSTRUMENTS);
    }
    assert(sizeof MEL_DATA + sizeof MEL_CKS <= 460000u);
    for (i = 0; i < MEL_NSETS; i++) {
        uint32_t z0 = MEL_SET_Z0[i], nz = MEL_SET_NZ[i];
        assert(nz == 6u && MEL_ZONE[z0].lo == 0u && MEL_ZONE[z0 + nz - 1u].hi == 127u);
        for (k = 0; k < nz; k++) {
            assert(MEL_ZONE[z0 + k].root == 46u + k * 6u);
            if (k) assert(MEL_ZONE[z0 + k - 1u].hi + 1u == MEL_ZONE[z0 + k].lo);
        }
        set_param(P_BSND, (int32_t)i + 1);
        assert(PV(P_BSND) == (int32_t)i + 1);
        set.p[P_SOUND] = (int16_t)i;
        cv_begin(240, 124, C_BODY);
        stage_sounds();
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
    puts("Instrument controls, persistence, legacy rejection and every sample loop: OK");
    return 0;
}
