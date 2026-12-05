/* SPDX-License-Identifier: GPL-3.0-only */
/* Meldream's shared device and emulator screen; main loop only.
 *   0 ..  23   header, section and active indicators
 *  24 .. 147   animated stage; tunnels on PLAY and LAYER
 * 148 .. 179   keyboard and remaining tape
 * 180 .. 239   four controls and their values */

#define C_BODY RGB(8, 7, 18)
#define C_BODY2 RGB(16, 13, 30)
#define C_INK RGB(222, 216, 236)
#define C_INK2 RGB(151, 143, 177)
#define C_ALU C_BODY2
#define C_KNOB RGB(5, 5, 13)
#define C_KEY RGB(30, 26, 43)
#define C_SKIRT RGB(48, 40, 65)
#define C_OXIDE RGB(62, 44, 75)
#define C_OXIDE2 c_pal[2]
#define C_FRAME C_BODY
#define C_LAMP mix565(c_pal[0], C_INK, 8u)
#define C_LAMPT mix565(c_pal[1], C_INK, 6u)
#define C_RED RGB(220, 44, 34)
#define C_GREEN RGB(70, 170, 90)
#define STAGE_Y 24
#define STAGE_H 124                             /* (the pages are drawn for 108, centred in it) */
#define TAPES_Y 148
#define PLATE_Y 180
#if BOARD_SMK37
#define UI_NKEY 37u                             /* the keyboard strip: the SMK's 37 keys (C3 .. C6 at OCTAVE 0) */
#define UI_K0 5u                                /* (keybed 5 is the FM-1's first key, F3) */
#define UI_NWHITE 22
#define UI_BX 3                                 /* a black key: its offset and width */
#define UI_BW 7
#else
#define UI_NKEY 27u
#define UI_K0 0u
#define UI_NWHITE 16
#define UI_BX 5
#define UI_BW 10
#endif

/* ---- drawing on the canvas, with the background known (text blended onto it, not onto black) */
static uint16_t mix565(uint32_t a, uint32_t b, uint32_t t)   /* a .. b, t 0..16 */
{
    uint32_t r = ((a >> 11) * (16u - t) + (b >> 11) * t) >> 4;
    uint32_t g = (((a >> 5) & 63u) * (16u - t) + ((b >> 5) & 63u) * t) >> 4;
    uint32_t bl = ((a & 31u) * (16u - t) + (b & 31u) * t) >> 4;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static int32_t tx(int32_t x, int32_t y, const mel_font_t *f, const char *s, uint16_t fg)   /* (mel_fonts.h) */
{
    uint32_t bpr = (f->w + 7u) / 8u, gx, gy;
    for (; *s; s++, x += f->w) {
        uint32_t ch = (uint8_t)*s;
        const uint8_t *gd;
        if (ch >= 'a' && ch <= 'z' && f->last < 'a') ch -= 32u;   /* (the big ones have no lower case) */
        if (ch < f->first || ch > f->last) ch = '?';
        gd = f->data + (ch - f->first) * bpr * f->h;
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < f->w; gx++)
                if (gd[gy * bpr + gx / 8u] >> (7u - gx % 8u) & 1u)
                    cv_pset(x + (int32_t)gx, y + (int32_t)gy, fg);
    }
    return x;
}
static int32_t tw(const mel_font_t *f, const char *s)
{
    int32_t n = 0;
    while (s[n]) n++;
    return n * f->w;
}
static void tx_c(int32_t cx, int32_t y, const mel_font_t *f, const char *s, uint16_t fg)
{
    tx(cx - tw(f, s) / 2, y, f, s, fg);
}
static uint32_t isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}
static void ellipse(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)
{
    int32_t dy;
    if (rx <= 0 || ry <= 0) return;
    for (dy = -ry; dy <= ry; dy++) {
        int32_t dx = rx * (int32_t)isqrt((uint32_t)(ry * ry - dy * dy)) / ry;
        cv_rect(cx - dx, cy + dy, 2 * dx + 1, 1, c);
    }
}
static void disc(int32_t cx, int32_t cy, int32_t r, uint16_t c) { ellipse(cx, cy, r, r, c); }
static void rrect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    int32_t i;
    if (2 * r > h) r = h / 2;
    if (2 * r > w) r = w / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (i = 0; i < r; i++) {
        int32_t d = r - (int32_t)isqrt((uint32_t)(r * r - (r - i) * (r - i)));
        cv_rect(x + d, y + i, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - i, w - 2 * d, 1, c);
    }
}
static void thick(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    int32_t i, j;
    for (i = 0; i < w; i++)
        for (j = 0; j < w; j++)
            cv_line(x0 + i - w / 2, y0 + j - w / 2, x1 + i - w / 2, y1 + j - w / 2, c);
}
static int32_t sn(uint32_t ph, int32_t amp) { return (sine(ph) * amp) >> 15; }   /* sine(ph) scaled */
static int32_t cs(uint32_t ph, int32_t amp) { return (sine(ph + 0x40000000u) * amp) >> 15; }
#define MS_PH(ms, hz10) ((uint32_t)(ms) * (uint32_t)((hz10) * 429497u))   /* ms -> phase of hz10 / 10 Hz */
static int32_t pos256(uint32_t pid) { return (PV(pid) - PINFO[pid][0]) * 256 / (PINFO[pid][1] - PINFO[pid][0]); }

/* ---- the body's top */
static int32_t ui_lv;                           /* how much sounds, 0..256, smoothed */
static int32_t spr_lv(void)                     /* for the drawings: ui_lv, or the ARP has notes (they go on playing
                                                 * through its gaps) */
{
    return ui_lv ? ui_lv : arp_on && arp_n ? 1 : 0;
}
static void lamp(int32_t *x, int32_t lim, const char *s, uint16_t c, int on)   /* (only the lamps that are on, and
                                                 * that fit right of lim: the section's name and page stay whole) */
{
    int32_t w = tw(&F16, s) + 6;
    if (!on || *x - w < lim) return;
    *x -= w;
    rrect(*x, 4, w, 16, 4, c);
    tx(*x + 3, 4, &F16, s, C_BODY);
    *x -= 3;
}
static int32_t battery(void)                    /* at the right end (bat_lvl): its left edge */
{
    int32_t x = 217, k;
    if (bat_lvl < 0) return 240;
    cv_rect(x, 7, 16, 10, C_INK);               /* the cell, its tip */
    cv_rect(x + 1, 8, 14, 8, C_BODY);
    cv_rect(x + 16, 10, 2, 4, C_INK);
    if (bat_lvl == 4) {                         /* a USB host powers it: a bolt */
        thick(x + 9, 8, x + 6, 12, 2, C_LAMP);
        thick(x + 6, 12, x + 10, 12, 2, C_LAMP);
        thick(x + 10, 12, x + 7, 16, 2, C_LAMP);
    } else if (bat_lvl > 0 || (fm1_ms >> 9) & 1u)   /* the last bar blinks */
        for (k = 0; k <= bat_lvl; k++)
            cv_rect(x + 2 + k * 3, 9, 2, 6, bat_lvl ? C_INK : C_RED);
    return x;
}
static void draw_header(int sounding)
{
    uint32_t g = PG_GROUP[page], k;
    int32_t x, xe;
    static uint32_t a, t0;                      /* the reel turns while tapes run */
    static int was_sounding;
    a += (uint32_t)(was_sounding ? 75 : 0) * (fm1_ms - t0) * 0x2000u;
    was_sounding = sounding;
    t0 = fm1_ms;
    cv_begin(240, 24, C_BODY);
    disc(12, 12, 9, C_SKIRT);                   /* the reel */
    disc(12, 12, 3, C_BODY);
    for (k = 0; k < 3u; k++) {
        uint32_t ph = a + k * 0x55555555u;
        disc(12 + sn(ph, 5), 12 + cs(ph, 5), 2, C_INK);
    }
    x = battery() - 4;
    if (pend_what) {                            /* a button held: what holding it does, and a bar till it does */
        uint32_t e = fm1_ms - pend_t0;
        int32_t w = x - 26;
        if (26 + tw(&F20, pend_what) <= x) tx(26, 1, &F20, pend_what, C_INK2);
        else tx(26, 3, &F16, pend_what, C_INK2);
        cv_rect(26, 19, w, 2, C_BODY2);
        cv_rect(26, 19, (int32_t)(e > pend_len ? pend_len : e) * w / (int32_t)pend_len, 2, C_LAMP);
    } else if (t_msg) {                                /* beside the section's name; too long: in its place */
        int32_t w = tw(&F20, msg);
        if (26 + tw(&F20, G_NAME[g]) + 8 + w <= x)
            tx(tx(26, 2, &F20, G_NAME[g], C_INK) + 8, 2, &F20, msg, C_RED);
        else if (26 + w <= x)
            tx(26, 2, &F20, msg, C_RED);
        else
            tx(26, 4, &F16, msg, C_RED);
    } else {
        xe = tx(26, 2, &F20, G_NAME[g], C_INK);
        if (G_COUNT[g] > 1u) {                  /* the page, and where it is among the section's */
            xe = tx(xe + 8, 5, &F16, PG_NAME[page], C_INK2) + 5;
            for (k = 0; k < G_COUNT[g]; k++)
                disc(xe + (int32_t)k * 7, 12, 2, G_FIRST[g] + k == page ? C_LAMP : C_BODY2);
            xe += (int32_t)G_COUNT[g] * 7;
        }
        xe += 4;
        lamp(&x, xe, "REC", C_RED, seq_rec);
        lamp(&x, xe, "SEQ", C_GREEN, seq_play);
        lamp(&x, xe, "ARP", C_LAMP, arp_on);
        lamp(&x, xe, "HOLD", C_LAMP, hold);
        lamp(&x, xe, "HALF", C_LAMP, set.half);
        lamp(&x, xe, "FX", C_INK, !by_fx);          /* (the sections that are in) */
        lamp(&x, xe, "PERF", C_LAMP, f_perf != 0u);
    }
    cv_rect(0, 23, 240, 1, C_BODY2);
    cv_blit(0, 0);
}

/* ---- the stages */
static void stage_tape(void)                    /* reference and processed model: each knob changes the waveform */
{
    int32_t x, py = 44, pr = 44;
    uint32_t t = ui_lv ? fm1_ms * 0x00080000u : 0u;
    for (x = 0; x < 224; x++) {
        uint32_t ph = (uint32_t)x * 0x03400000u + t;
        int32_t raw = sn(ph, 20) + sn(ph * 3u, 7), y, shift;
        shift = sn((uint32_t)x * 0x01000000u + t / 4u, PV(P_WOW) * 4)
              + sn((uint32_t)x * 0x17000000u + t * 7u, PV(P_FLUT) / 3);
        ph += (uint32_t)shift * 0x00100000u;
        y = sn(ph, 20) + sn(ph * 3u, 7);
        if (PV(P_SAT)) y = drive_clip(y * (1024 + PV(P_SAT) * 70)) / 1024;
        y += sn((uint32_t)x * 0x61498723u, PV(P_HISS) / 12);
        y = 44 - y;
        if (x) {
            thick(7 + x, pr, 8 + x, 44 - raw, 1, C_BODY2);
            thick(7 + x, py, 8 + x, y, 2, C_OXIDE2);
        }
        py = y; pr = 44 - raw;
    }
    tx_c(120, 86, &F16, "TAPE CHARACTER", C_INK2);
}

static void stage_perf(void)
{
    uint32_t effect = page - PG_REVERSE, x, cursor = fxv_perf * 220u >> 16;
    int32_t py = 56;
    int active = perf_enabled();
    uint16_t color = active ? C_OXIDE2 : C_INK2;
    tx_c(120, 0, &F20, N_PERF[effect], C_INK);
    if (effect == 4u) {
        char s[16];
        int32_t end = 20 + PV(P_GLIDE) / 10;
        put(put_int(s, PV(P_GLIDE), 0), " ms");
        tx_c(120, 26, &F16, s, C_INK);
        thick(12, 72, end, 50, 2, color);
        thick(end, 50, 228, 50, 2, color);
        tx_c(120, 88, &F16, active ? "ACTIVE" : "KNOB 1: ENABLE", color);
        return;
    }
    for (x = 0; x < 224u; x++) {
        uint32_t at = x;
        int32_t y;
        if (effect == 0u) at = 223u - x;
        else if (effect == 2u) at = x % 40u;
        else if (effect == 3u) at = ((x / 28u) * 73u + x % 28u) % 224u;
        y = sn(at * 0x03400000u, 19) + sn(at * 0x09C00000u, 6);
        if (effect == 1u) y = y * (24 + sn(x * 0x04000000u, 23)) / 47;
        if (effect == 3u && x / 28u == 4u) y = 0;
        y = 56 - y;
        if (x) thick(7 + (int32_t)x, py, 8 + (int32_t)x, y, 2, color);
        py = y;
    }
    if (active) {
        int32_t cx = 10 + (int32_t)(effect == 0u ? 220u - cursor : cursor);
        thick(cx, 30, cx, 81, 1, C_LAMP);
    }
    tx_c(120, 88, &F16, active ? "ACTIVE" : "KNOB 1: ENABLE", color);
}

static void stage_wear(void)                    /* WEAR: a phrase of wave, the master and the worn copy */
{
    static const char *const GEN[5] = {"MASTER TAPE", "2ND GENERATION", "3RD GENERATION", "4TH GENERATION",
                                       "COPY OF A COPY"};
    int32_t raw[224], x, py = 0, acc = 0, w = 1 + PV(P_AGE) / 9, hold_n = 1 + PV(P_CRUSH) / 8;
    int32_t q = 1 << (PV(P_CRUSH) / 25), yv = 0, age = PV(P_AGE);
    uint32_t t = ui_lv ? fm1_ms : 0u;
    for (x = 0; x < 224; x++) {
        uint32_t ph = (uint32_t)x * 0x03400000u + t * 0x00200000u
                    + (uint32_t)(sn((uint32_t)x * 0x00C00000u + t * 0x00080000u, PV(P_DRIFT) / 3) << 24);   /* DRIFT */
        int32_t v = sn(ph, 20) + sn(ph * 3u + 0x1000000u, 7), gap = ((uint32_t)(x / 16) * 2654435761u + t / 120u * 40503u) >> 25;
        cv_pset(8 + x, 44 - sn((uint32_t)x * 0x03400000u + t * 0x00200000u, 20) - sn(((uint32_t)x * 0x03400000u + t * 0x00200000u) * 3u + 0x1000000u, 7), C_BODY2);
        if ((int32_t)gap < PV(P_DROP) * 128 / 200)   /* DROPOUT */
            v /= 5;
        raw[x] = v;
    }
    for (x = 0; x < 224; x++) {                 /* AGE: the edges go soft; CRUSH: held and stepped */
        int32_t y;
        acc += raw[x] - (x >= w ? raw[x - w] : 0);
        if (x % hold_n == 0) yv = acc / (x + 1 < w ? x + 1 : w) / q * q;
        y = 44 - yv;
        if (x) thick(8 + x - 1, py, 8 + x, y, 2, C_OXIDE2);
        py = y;
    }
    tx_c(120, 86, &F20, GEN[age == 0 ? 0 : age < 30 ? 1 : age < 60 ? 2 : age < 85 ? 3 : 4], C_INK2);
}

static void stage_vib(void)                     /* VIBRATO: its wave; how much of it is in the sound */
{
    int32_t x, py = 0, a = 4 + PV(P_VDEPTH) * 22 / 100, mix = PV(P_VMIX);
    uint32_t inc = MEL_LFO[PV(P_VRATE)] * 300u, ph0 = fxv_vib;   /* (as many waves across as Hz, about) */
    uint16_t c = mix565(C_BODY2, C_OXIDE2, (uint32_t)(4 + mix * 12 / 100));
    for (x = 0; x < 224; x++) {
        int32_t y = 40 - sn(ph0 - (uint32_t)x * inc, a);
        if (x) thick(8 + x - 1, py, 8 + x, y, 2, c);
        py = y;
    }
    tx_c(120, 70, &F20, !mix ? "OFF" : mix < 70 ? "CHORUS" : "VIBRATO", mix ? C_INK : C_INK2);
    tx(8, 88, &F16, "DRY", C_INK2);
    tx(208, 88, &F16, "WET", C_INK2);
    rrect(40, 92, 160, 8, 4, C_BODY2);
    if (mix) rrect(40, 92, 8 + mix * 152 / 100, 8, 4, C_OXIDE2);
}

static int32_t echo_h(int32_t l)                /* a level (Q15) as the ECHO graph draws it: 80 px at full, 0 at -42 dB */
{
    int32_t b = 0;
    if (l <= 256) return 0;
    while (l >= 32) { l >>= 1; b += 16; }       /* (log2, in 16ths) */
    return 80 * (b + l + 48 - 128) / 112;
}
static void stage_echo(void)                    /* ECHO: the hit and its repeats (in dB): one every TIME apart, MIX the
                                                 * first's height, REPEATS how slowly they fall (the sound's own gains),
                                                 * TONE each one paler and thinner; after a note they come as they are
                                                 * heard, from its start, the one just come lit */
{
    int32_t k, ms = echo_ms(PV(P_ETIME)), gap = 10 + ms * 54 / 1000, l0 = PV(P_EMIX) * 327, l = l0;
    int32_t fb = PV(P_EFB) * 320, dk = 100 - PV(P_ETONE), n = 0, at = (int32_t)(fm1_ms - t_hit), x, w, c;
    for (; l > 256 && 16 + (n + 1) * gap <= 226; n++) l = l * fb >> 15;   /* n: the repeats that show */
    if (!t_hit || at < 0 || at > 600000) at = 1 << 30;   /* (none yet: all settled) */
    cv_rect(8, 100, 224, 1, C_INK2);
    for (k = 1, l = l0; k <= n; k++, l = l * fb >> 15) {
        x = 16 + k * gap;
        w = 7 - k * dk / 50;
        c = 14 - k * dk / 25;
        w = w < 2 ? 2 : w;
        rrect(x - w / 2, 100 - echo_h(l), w, echo_h(l), w / 2 < 2 ? w / 2 : 2, at < k * ms ? C_BODY2   /* to come */
              : at < k * ms + (ms < 120 ? ms : 120) ? C_LAMP : mix565(C_BODY2, C_OXIDE2, (uint32_t)(c < 5 ? 5 : c)));
    }
    rrect(12, 20, 9, 80, 2, at < 120 ? C_LAMP : C_INK);   /* the hit, dry */
}

static int32_t verb_ms(void)                    /* the REVERB's tail as it is heard: its RT60 (ms), measured (TONE 45) */
{
    static const uint16_t RT[2][5] = {{420, 900, 1740, 3180, 4680}, {1200, 1920, 2700, 4140, 9060}};
    int32_t v = PV(P_RSIZE), i = v >= 100 ? 3 : v / 25;
    const uint16_t *t = RT[PV(P_RTYPE)];
    return t[i] + (t[i + 1] - t[i]) * (v - i * 25) / 25;
}
static void stage_verb(void)                    /* REVERB: the sound, then the reflections dying away, as heard: their
                                                 * length its real RT60 (5 s across), MIX their height (the wet's level,
                                                 * in dB), TONE their colour; after a note they fill in from its start */
{
    int32_t x, m = PV(P_RMIX), len = verb_ms() * 7 / 10 * 208 / 5000, top = echo_h(m * m * 32767 / 10000);
    int32_t at = (int32_t)(fm1_ms - t_hit), x0 = PV(P_RTYPE) ? 14 : 13;   /* (PLATE: its 10 ms pre-delay) */
    uint16_t c = mix565(C_OXIDE, C_LAMP, (uint32_t)(PV(P_RTONE) * 16 / 100));
    uint32_t r = 12345u + (ui_lv ? fm1_ms / 60u : 0u);
    if (!t_hit || at < 0 || at > 600000) at = 1 << 30;
    rrect(8, 100 - 70, 3, 70, 1, at < 120 ? C_LAMP : C_INK);   /* the sound */
    for (x = x0; x < x0 + len && x < 232; x += 3) {   /* (42 dB down at 0.7 RT60: the graph's floor) */
        int32_t e = top * (x0 + len - x) / len, h;
        r = r * 1103515245u + 12345u;
        h = e * (int32_t)(40u + (r >> 25)) / 168;
        if (h > 0) cv_rect(x, 100 - h, 2, h, at < (x - x0) * 5000 / 208 ? C_BODY2 : c);
    }
    cv_rect(8, 100, 224, 1, C_INK2);
}

static void stage_eq(void)                      /* EQ: SPEAKER's curve, as its filters answer (MEL_SPK_DB: 20 Hz ..
                                                 * 20 kHz across, 0 .. -24 dB down), and its settings */
{
    int32_t x, py = 0, k, v = PV(P_SPK), sum = 0;
    const uint8_t *db = MEL_SPK_DB + v * 224;
    for (k = 0; k <= 24; k += 12)
        cv_rect(8, 8 + k * 3 / 2, 224, 1, k ? C_BODY2 : C_INK2);
    for (x = 0; x < 224; x++) {
        int32_t y = 8 + db[x] * 3 / 8;
        if (v == 2 && MEL_SPK_HARM[x] > 24u)    /* BASS+: the harmonics it adds, over the curve */
            cv_rect(8 + x, y - MEL_SPK_HARM[x] * 12 / 255, 1, MEL_SPK_HARM[x] * 12 / 255, C_LAMPT);
        if (x) thick(7 + x, py, 8 + x, y, 2, C_LAMP);
        py = y;
    }
    for (k = 0; k < 4; k++)
        sum += tw(&F16, N_SPK[k]) + 6;
    for (k = 0, x = 8; k < 4; k++) {            /* (side by side, the room left between them) */
        int32_t w = tw(&F16, N_SPK[k]) + 6;
        if (k == v) rrect(x, 52, w, 16, 4, C_LAMP);
        tx(x + 3, 52, &F16, N_SPK[k], k == v ? RGB(255, 252, 244) : C_INK2);
        x += w + (224 - sum) / 3;
    }
}

static void stage_setup(void)                   /* SETUP: the settings, the one you touch marked */
{
    static const char *const NAME[4] = {"LENGTH", "SCREEN", "COLOUR", "VELOCITY"};
    int32_t k;
    char s[8];
    for (k = 0; k < (BOARD_SMK37 ? 4 : 3); k++) {   /* (VELOCITY: the SMK-37's keys) */
        int32_t y = 2 + k * 22;
        if ((uint32_t)k == touched) rrect(2, y + 4, 6, 8, 3, C_LAMP);
        tx(12, y, &F16, NAME[k], C_INK2);
        if (k == 3) put(put_int(s, PV(P_VEL), 0), "%");
        tx(84, y, &F16, k == 3 ? s : k == 2 ? N_COLOR[PV(P_COLOR)] : k ? (PV(P_LOOK) ? "OLD TAPE" : "CLEAN")
                                : PV(P_LEN) ? "8 SECONDS" : "AS HELD", C_INK);
    }
    rrect(160, 47, 20, 14, 3, C_LAMP);          /* (the colour: its lamp and what runs) */
    rrect(184, 47, 20, 14, 3, C_OXIDE2);
}

static void stage_lights(void)
{
    char s[12];
    fmt_val(&CTL[PG_LIGHTS][0], PV(P_BRIGHT), s);
    tx(12, 8, &F16, "BRIGHT", C_INK2);
    tx(92, 8, &F16, s, C_INK);
    tx(12, 36, &F16, "AREA", C_INK2);
    tx(92, 36, &F16, N_LIGHTS[PV(P_LIGHTS)], C_INK);
    if (touched < 2u) rrect(2, 12 + (int32_t)touched * 28, 6, 8, 3, C_LAMP);
    tx(12, 76, &F16, "ACTIVE LIGHTS STAY ON", C_INK2);
#if BOARD_SMK37
    tx(12, 92, &F16, "KEYS: RGB PADS", C_INK2);
#endif
}

static void stage_scale(void)
{
    tx(12, 8, &F16, "GUIDE", C_INK2);
    tx(92, 8, &F16, N_ON[PV(P_SCALE)], C_INK);
    tx(12, 36, &F16, "ROOT", C_INK2);
    tx(92, 36, &F16, N_ROOT[PV(P_ROOT)], C_INK);
    tx(12, 64, &F16, N_MODE[PV(P_MODE)], C_INK);
    tx(12, 92, &F16, "ALL NOTES STILL PLAY", C_INK2);
}

static void stage_sounds(void)                  /* SOUNDS: every sound's PLAY, the one playing lit */
{
    static const char *const HEAD[NPLAY] = {"TONE", "PITCH", "ATK", "REL"};
    uint32_t k, i, own = (uint32_t)PV(P_PMODE), snd = (uint32_t)PV(P_SOUND);
    char s[12];
    tx(8, 0, &F16, own ? "PLAY OWN" : "PLAY SHARED", C_INK);
    for (i = 0; i < NPLAY; i++)
        tx_c(100 + (int32_t)i * 41, 16, &F16, HEAD[i], C_INK2);
    uint32_t first = snd > 2u ? snd - 2u : 0u;
    if (first > MEL_NSETS - 6u) first = MEL_NSETS - 6u;
    for (k = first; k < first + 6u; k++) {
        int32_t y = 31 + (int32_t)(k - first) * 15;
        uint16_t c = k == snd ? C_INK : own ? C_INK2 : C_BODY2;
        if (k == snd) rrect(2, y + 4, 6, 8, 3, C_LAMP);
        s[0] = (char)('A' + sound_family(k)); s[1] = ' ';
        for (i = 0; i < 7u && MEL_SET_NAME[k][i]; i++) s[i + 2u] = MEL_SET_NAME[k][i];
        s[i + 2u] = 0;
        tx(12, y, &F16, s, c);
        for (i = 0; i < NPLAY; i++) {           /* (the one playing: the knobs as they are) */
            int32_t v = k == snd || !own ? PV(P_TONE + i) : set.play[k][i];
            put_int(s, v, i == 1u);
            tx_c(100 + (int32_t)i * 41, y, &F16, s, c);
        }
    }
}

static void stage_arp(void)                     /* ARP: the mode, the arpeggio (the note sounding lit) */
{
    uint32_t i, n = arp_n, lo = 127;
    tx_c(120, 4, &F24, ARP_MODE[PV(P_AMODE)], arp_on ? C_INK : C_INK2);
    if (!n) {
        if (!arp_on) tx_c(120, 66, &F20, "OFF", C_INK2);
        return;
    }
    if (n > 24u) n = 24u;
    for (i = 0; i < n; i++)
        if (arp_list[i] < lo) lo = arp_list[i];
    for (i = 0; i < n; i++) {
        int32_t x = 120 - (int32_t)n * 5 + (int32_t)i * 10, h = 6 + (int32_t)(arp_list[i] - lo) * 2;
        if (h > 56) h = 56;
        rrect(x, 102 - h, 8, h, 2, i == arp_pos_shown ? C_LAMP : C_OXIDE);
    }
}

static void stage_seq(void)                     /* SEQ: the 16 steps, the one playing lit, the cursor under */
{
    uint32_t i, k, len = (uint32_t)PV(P_SLEN);
    char s[40];
    for (i = 0; i < 16u; i++) {
        int32_t x = 4 + (int32_t)(i % 8u) * 29, y = 4 + (int32_t)(i / 8u) * 42;
        int on = i < len, cur = seq_play && i == seq_step, cursor = i == seq_cur;
        rrect(x, y, 27, 38, 4, !on ? C_BODY : cur ? C_LAMP : C_BODY2);
        if (cursor)
            cv_rect(x, y + 36, 27, 2, seq_rec ? C_RED : C_INK);
        for (k = 0; k < 4u; k++) {
            uint32_t nt = set.steps[i][k];
            if (nt) {
                int32_t ny = y + 30 - (int32_t)(((nt + 128u - 36u) % 128u) * 26u / 60u);
                ny = ny < y + 2 ? y + 2 : ny > y + 30 ? y + 30 : ny;
                rrect(x + 3 + (int32_t)k * 6, ny, 5, 5, 2, on ? (cur ? C_BODY : C_OXIDE) : C_BODY2);
            }
        }
        if (on && !(i % 4u))
            cv_rect(x + 12, y - 2, 3, 1, C_INK2);
    }
    put(s, seq_rec ? (seq_play ? "PLAYING  REC" : "STEP REC") : seq_play ? "PLAYING" : "STOPPED");
    tx_c(120, 88, &F20, s, seq_rec ? C_RED : C_INK2);
}

/* ---- the picture as an old tape plays it: scanlines; the wow sways it, a dropout tears a band, AGE is grain */
static uint32_t ui_rnd = 12345u;
static uint32_t urnd(void) { ui_rnd ^= ui_rnd << 13; ui_rnd ^= ui_rnd >> 17; ui_rnd ^= ui_rnd << 5; return ui_rnd; }
static uint16_t dim(uint16_t sw)               /* a stored (byte-swapped) pixel, an eighth darker */
{
    uint16_t c = swap16(sw);
    c = (uint16_t)(c - ((c >> 3) & 0x18E3u));
    return swap16(c);
}
static void tape_look(uint32_t h)   /* (the wow sways it slowly, the flutter shakes it) */
{
    static uint16_t row[240];
    int32_t y, x, amp = ui_lv ? PV(P_WOW) * 3 / 100 : 0, off = ui_lv ? fxv_wow / 160 : 0, drop = fxv_drop;
    int32_t jit = ui_lv ? (fxv_flut + (fxv_flut < 0 ? -150 : 150)) / 300 : 0;   /* the flutter: a nervous shake */
    int32_t lf = f_lofi_amt;                   /* (as much LOFI as the SMK's fader; out: no sway, no
                                                 * tears, no grain, a clean tape) */
    uint32_t i;
    if (!PV(P_LOOK)) return;
    amp = amp * lf / 32767;
    off = off * lf / 32767;
    jit = jit * lf / 32767;
    off = off > 4 ? 4 : off < -4 ? -4 : off;
    off += jit > 3 ? 3 : jit < -3 ? -3 : jit;
    for (y = 0; y < (int32_t)h; y++) {
        uint16_t *p = &cv_px[(uint32_t)y * 240u];
        int32_t sh = off + (amp ? sn(fm1_ms * 0x00300000u + (uint32_t)y * 0x03000000u, amp) : 0);
        if (sh) {                               /* the sway */
            for (x = 0; x < 240; x++) row[x] = p[(x - sh + 240) % 240];
            for (x = 0; x < 240; x++) p[x] = row[x];
        }
        if (y & 1)                              /* scanlines */
            for (x = 0; x < 240; x++) p[x] = dim(p[x]);
    }
    if (ui_lv && drop > 2000 && (int32_t)(urnd() & 32767u) < lf) {   /* a dropout: the tracking slips */
        int32_t y0 = (int32_t)(urnd() % h), hb = 3 + drop / 3000, s2 = 6 + (int32_t)(urnd() % 14u);
        for (y = y0; y < y0 + hb && y < (int32_t)h; y++) {
            uint16_t *p = &cv_px[(uint32_t)y * 240u];
            for (x = 0; x < 240; x++) row[x] = p[(x + s2) % 240];
            for (x = 0; x < 240; x++) p[x] = (x + y) & 3 ? row[x] : swap16(C_WHITE);
        }
    }
    for (i = 0; i < (uint32_t)(PV(P_AGE) * 3 * lf / 32767); i++) {   /* AGE: grain */
        uint32_t at = (urnd() >> 8) % (240u * h);
        cv_px[at] = dim(dim(cv_px[at]));
    }
}

#include "mel_tunnel.h"

static int32_t lv_drawn;                        /* the stage as it was drawn: sounding or not */
static int stage_moves(void)                    /* does the stage need drawing again (~20 fps)? */
{
    if (page == PG_PLAY || page == PG_LAYER) return 1;
    if (spr_lv() || lv_drawn) return 1;
    switch (page) {
    case PG_VIB: return 1;
    case PG_REVERSE: case PG_TREMOLO: case PG_STUTTER: case PG_GLITCH: case PG_GLIDE: return perf_enabled();
    case PG_ECHO: return PV(P_EMIX) && fm1_ms - t_hit < (uint32_t)echo_ms(PV(P_ETIME)) * 40u + 200u;   /* (its repeats */
    case PG_VERB: return PV(P_RMIX) && fm1_ms - t_hit < (uint32_t)verb_ms() + 200u;   /* coming, its tail filling) */
    default: return 0;
    }
}
static void draw_stage(void)
{
    static void (*const STAGE[NPG])(void) = {stage_tunnel, stage_tunnel, stage_tape, stage_wear, stage_eq, stage_vib, stage_echo,
                                             stage_verb, stage_perf, stage_perf, stage_perf, stage_perf, stage_perf,
                                             stage_setup, stage_sounds, stage_lights, stage_arp, stage_seq,
                                             stage_scale};
    cv_begin(240, STAGE_H, C_BODY);
    if (page == PG_PLAY || page == PG_LAYER) {
        stage_tunnel();
        cv_blit(0, STAGE_Y);
        lv_drawn = spr_lv();
        return;
    }
    cv_oy = (STAGE_H - 108) / 2;
    STAGE[page]();
    if (page >= PG_VIB && page <= PG_VERB && by_fx) {
        rrect(40, 40, 160, 24, 6, C_INK);
        tx_c(120, 42, &F20, "FX OUT", C_BODY);
    }
    cv_oy = 0;
    tape_look(STAGE_H);
    cv_blit(0, STAGE_Y);
    lv_drawn = spr_lv();
}

/* ---- the keyboard: the 27 keys (SMK: 37), lit while they sound; with LENGTH 8 S the light drains as the key's tape runs out */
static uint32_t tapes_sig = 1;
static void draw_tapes(uint32_t base, int force)
{
    uint8_t lit[UI_NKEY];                       /* how much of the key is lit, 0..24 */
    uint32_t k, v, sig = 2166136261u;
    int32_t wx[UI_NKEY], nw = 0;
    base -= UI_K0;
    for (k = 0; k < UI_NKEY; k++) {
        uint32_t note = base + k, a = 0, t = note < 128u ? tpos[note] : 0;
        for (v = 0; v < NV; v++)
            if (voice[v].busy && voice[v].note == note && (uint32_t)voice[v].amp > a)
                a = (uint32_t)voice[v].amp;
        lit[k] = (uint8_t)(!a ? 0u : PV(P_LEN) ? 1u + (TAPE_LEN - (t > TAPE_LEN ? TAPE_LEN : t)) * 23u / TAPE_LEN : 24u);
        if (scale_key(note) && lit[k] < 8u) lit[k] = 8u;
        sig = (sig ^ lit[k]) * 16777619u;
    }
    if (sig == tapes_sig && !force)
        return;
    tapes_sig = sig;
    for (k = 0; k < UI_NKEY; k++)               /* where each key is: the white ones side by side */
        wx[k] = black(base + k) ? nw * 240 / UI_NWHITE : nw++ * 240 / UI_NWHITE;
    cv_begin(240, 32, C_FRAME);
    for (k = 0; k < UI_NKEY; k++)               /* the white keys */
        if (!black(base + k)) {
            int32_t x = wx[k], w = (wx[k] + 240 / UI_NWHITE) - x - 1;
            rrect(x + 1, -4, w, 34, 3, C_KEY);
            cv_rect(x + 1, 2, w, 1, C_BODY2);   /* (the felt's shadow) */
            if (lit[k]) rrect(x + 1, 26 - lit[k] * 28 / 24, w, lit[k] * 28 / 24 + 4, 3, C_LAMP);
        }
    for (k = 0; k < UI_NKEY; k++)               /* the black ones, over them */
        if (black(base + k)) {
            int32_t x = wx[k] - UI_BX;
            cv_rect(x, 0, UI_BW, 19, C_FRAME);
            cv_rect(x + 1, 0, UI_BW - 2, 18, lit[k] ? C_LAMPT : C_KNOB);
            if (lit[k]) cv_rect(x + 1, 18 - lit[k] * 18 / 24, UI_BW - 2, lit[k] * 18 / 24, C_LAMP);
            cv_rect(x + 2, 14, UI_BW - 4, 2, lit[k] ? C_OXIDE2 : RGB(70, 70, 76));   /* (its front edge, caught by light) */
        }
    cv_rect(0, 0, 240, 2, C_FRAME);             /* the felt */
    cv_rect(0, 1, 240, 1, C_BODY2);
    cv_blit(0, TAPES_Y);
}

/* ---- the plate: aluminium; for each of the four knobs, its name, its value and where it stands */
static void plate_val(int32_t cx, int32_t y, const char *v, uint16_t c)   /* in the window from y down (27 px): the
                                                * number big, its unit small on its baseline; smaller if too wide */
{
    static const mel_font_t *const BIG[3] = {&F24, &F20, &F16};
    static const int8_t NUM_Y[3] = {2, 4, 7}, UNIT_Y[3] = {9, 8, 7};   /* (their capitals centred) */
    char num[16];
    const char *unit = v;
    int32_t n = 0, k, w = 0;
    while (*unit && *unit != ' ' && n < 15) num[n++] = *unit++;
    num[n] = 0;
    while (*unit == ' ') unit++;
    for (k = 0; k < 3; k++) {
        int lower = 0;
        for (n = 0; num[n]; n++) lower |= num[n] >= 'a' && num[n] <= 'z';
        w = tw(BIG[k], num) + (*unit ? 2 + tw(&F16, unit) : 0);
        if (w <= 56 && !(lower && BIG[k]->last < 'a')) break;   /* (x1 stays x1) */
    }
    if (k == 3) { tx_c(cx, y + NUM_Y[2], &F16, v, c); return; }
    tx(cx - w / 2, y + NUM_Y[k], BIG[k], num, c);
    if (*unit) tx(cx - w / 2 + tw(BIG[k], num) + 2, y + UNIT_Y[k], &F16, unit, c);
}
static void plate_bar(int32_t cx, int32_t y, uint32_t pid, int32_t p256, uint16_t bg, uint16_t fg)   /* where the
                                       * knob stands, a thin bar (from the middle for a value around 0: PITCH, the EQ) */
{
    int32_t x0 = cx - 24, w = 48, at = p256 * w >> 8, z = 0;
    if (PINFO[pid][0] < 0 && PINFO[pid][1] > 0)
        z = (0 - PINFO[pid][0]) * w / (PINFO[pid][1] - PINFO[pid][0]);
    cv_rect(x0, y, w + 1, 3, bg);
    if (at >= z) cv_rect(x0 + z, y, at - z + 1, 3, fg);
    else cv_rect(x0 + at, y, z - at + 1, 3, fg);
}
static void draw_plate(void)                    /* the aluminium plate: the knobs' names; under them one dark
                                                 * window in four, each a value and where it stands */
{
    uint32_t k;
    cv_begin(240, 60, C_BODY);
    for (k = 0; k < 4u; k++) {
        const ctl_t *c = &CTL[page][k];
        int32_t cx = 30 + (int32_t)k * 60;
        int lit = touched == k;
        char v[16];
        if (!c->name) continue;
        if (lit) rrect(cx - 28, 2, 56, 55, 4, C_BODY2);
        fmt_val(c, PV(c->pid), v);
        tx_c(cx, 4, &F16, c->name, lit ? C_LAMP : C_INK2);
        plate_val(cx, 22, v, C_INK);
        plate_bar(cx, 53, c->pid, c->pid == P_STEP ? (int32_t)seq_cur * 256 / 15 : pos256(c->pid),
                  C_SKIRT, lit ? C_LAMP : C_LAMPT);
    }
    cv_blit(0, PLATE_Y);
}
