/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared device/emulator tunnels: fixed-point geometry, main loop only. */
static void tunnel_stroke(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t width, uint16_t colour)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int32_t dy = y1 > y0 ? y1 - y0 : y0 - y1, offset;
    /* Parallel strokes avoid the old width-squared work for each glow segment. */
    for (offset = -width / 2; offset <= width / 2; offset++) {
        if (dx >= dy) cv_line(x0, y0 + offset, x1, y1 + offset, colour);
        else cv_line(x0 + offset, y0, x1 + offset, y1, colour);
    }
}

static void tunnel_point(uint32_t family, uint32_t point, int32_t *x, int32_t *y)
{
    uint32_t phase = point * (0xFFFFFFFFu / 36u);
    if (family == 0u || family == 1u) {
        if (point < 18u) {
            uint32_t arc = 0x80000000u + point * (0x80000000u / 18u);
            *x = cs(arc, 1024);
            *y = sn(arc, 1024);
            if (family == 1u) *y -= (1024 - (*x < 0 ? -*x : *x)) / 2;
        } else if (point < 24u) {
            *x = 1024; *y = (int32_t)(point - 18u) * 256;
        } else if (point < 30u) {
            *x = 1024 - (int32_t)(point - 24u) * 2048 / 6; *y = 1536;
        } else {
            *x = -1024; *y = 1536 - (int32_t)(point - 30u) * 256;
        }
        if (family != 1u) *y -= 256;
        return;
    }
    if (family == 3u) {
        uint32_t corner = point / 9u, arc = corner * 0x40000000u + (point % 9u) * 0x08000000u;
        *x = (corner == 0u || corner == 3u ? 704 : -704) + cs(arc, 320);
        *y = (corner < 2u ? 704 : -704) + sn(arc, 320);
    } else if (family == 4u || family == 6u) {
        uint32_t sides = family == 6u ? 6u : 4u, steps = 36u / sides;
        uint32_t corner = point / steps, fraction = point % steps;
        uint32_t angle = corner * (0xFFFFFFFFu / sides), next = angle + (0xFFFFFFFFu / sides);
        int32_t x0 = cs(angle, 1024), y0 = sn(angle, 1024);
        *x = x0 + (cs(next, 1024) - x0) * (int32_t)fraction / (int32_t)steps;
        *y = y0 + (sn(next, 1024) - y0) * (int32_t)fraction / (int32_t)steps;
        if (family == 4u) {
            int32_t a = *x, b = *y;
            *x = a - b; *y = (a + b) * 3 / 4;
        }
    } else {
        *x = cs(phase, family == 2u ? 768 : 1024);
        *y = sn(phase, family == 2u ? 1280 : 1024);
    }
}

static void stage_tunnel(void)
{
    static const uint8_t colours[MEL_NSETS][2][3] = {
        {{122, 171, 180}, {155, 139, 184}},   /* flute */
        {{163, 143, 184}, {184, 151, 171}},   /* choir */
        {{168, 117, 148}, {181, 151, 128}},   /* cello */
        {{185, 163, 129}, {127, 157, 174}},   /* orchestra */
        {{183, 153, 133}, {172, 136, 161}},   /* organ */
        {{181, 139, 167}, {189, 164, 146}},   /* pipe organ */
        {{163, 177, 161}, {125, 164, 180}},   /* strings */
        {{145, 136, 184}, {121, 171, 166}},   /* vibes */
    };
    static const int32_t TWIST[NINSTRUMENTS] = {0, 0, 0x00800000, 0x05500000, 0x01200000, 0, -0x02800000, (1 << 25)};
    static const int32_t TILT[NINSTRUMENTS] = {0, 0, (1 << 25), 0x14000000, 0x03000000, 0, 0x10000000, 0x06000000};
    static int32_t pigment[2][3];
    static int32_t contour[36][2], twist, tilt, opening, centre_x = 120 * 256;
    static uint32_t started;
    static uint32_t travel, last_frame;
    static int32_t speed = 6553;               /* portals/sec, Q16; silence keeps the old slow drift */
    int32_t px[12][36], py[12][36];
    uint16_t ink[12], tint[2];
    uint32_t snd = (uint32_t)PV(P_SOUND), ly = (uint32_t)PV(P_BSND);
    uint32_t family = sound_family(snd), i, j, pass;
    uint32_t weight = 0, pitch_sum = 0, elapsed = fm1_ms - last_frame, progress, radius;
    int32_t target = 6553;
    for (i = 0; i < NV; i++) {
        int32_t amp = voice[i].amp;
        if (voice[i].busy && amp > 0) {
            uint32_t w = 1u + ((uint32_t)amp >> 16);
            pitch_sum += (uint32_t)((int32_t)voice[i].note * 100 + voice[i].glide16 / 16) * w;
            weight += w;
        }
    }
    if (weight) {
        int32_t cents = (int32_t)(pitch_sum / weight) + (p_bend16 + motor16) / 16;
        uint32_t octave;
        if (ly && p_ga + p_gb > 0)
            cents += (p_loct * 1200 + p_ldet16 / 16) * p_gb / (p_ga + p_gb);
        /* shortcut: cap at C6 for clarity at 20 fps; revisit with a higher animation frame rate. */
        cents = cents < 2400 ? 2400 : cents > 8400 ? 8400 : cents;
        octave = (uint32_t)cents / 1200u;
        target = (int32_t)(MEL_POW2[(uint32_t)cents % 1200u] >> 13);
        target = octave >= 5u ? target << (octave - 5u) : target >> (5u - octave);
        /* C4: two portals/sec, a brisk ~58 km/h impression if the portals are imagined 8 metres apart. */
    }
    last_frame = fm1_ms;
    if (elapsed > 100u) elapsed = 100u;
    speed += (target - speed) * (int32_t)elapsed / (180 + (int32_t)elapsed);
    travel = (travel + (uint32_t)speed * elapsed / 1000u) & 65535u;
    progress = travel;
    radius = 1152u + progress * 576u / 65536u;
    int32_t mix = ly ? PV(P_BMIX) : 0, cx, cy = 63 + cs(fm1_ms * 11000u, 3);
    uint32_t layer_family = ly ? sound_family(ly - 1u) : family;
    int32_t target_twist = TWIST[family] / 100 * (100 - mix) + TWIST[layer_family] / 100 * mix;
    int32_t target_tilt = sn(fm1_ms * 15000u,
        TILT[family] / 100 * (100 - mix) + TILT[layer_family] / 100 * mix);
    int32_t target_centre = ((family == 4u ? 90 : 120) * (100 - mix)
        + (layer_family == 4u ? 90 : 120) * mix) * 256 / 100;
    int32_t target_opening = ((family == 7u ? 100 - mix : 0) + (layer_family == 7u ? mix : 0)) * 256;
    if (!started) opening = target_opening;
    opening += (target_opening - opening) / 10;
    twist += (target_twist - twist) / 10;
    tilt += (target_tilt - tilt) / 10;
    centre_x += (target_centre - centre_x) / 10;
    cx = centre_x / 256 + sn(fm1_ms * 13000u, 4);
    for (i = 0; i < 2u; i++) {
        int32_t rgb[3];
        for (j = 0; j < 3u; j++) {
            int32_t a = colours[snd][i][j], b = ly ? colours[ly - 1u][i][j] : a;
            int32_t target = (a * (100 - PV(P_BMIX)) + b * PV(P_BMIX)) * 256 / 100;
            if (!started) pigment[i][j] = target;
            pigment[i][j] += (target - pigment[i][j]) / 12;
            rgb[j] = pigment[i][j] / 256;
        }
        tint[i] = RGB(rgb[0], rgb[1], rgb[2]);
    }
    for (j = 0; j < 36u; j++) {
        int32_t ax, ay, bx, by, target_x, target_y;
        tunnel_point(family, j, &ax, &ay);
        tunnel_point(layer_family, j, &bx, &by);
        target_x = (ax * (100 - mix) + bx * mix) / 100;
        target_y = (ay * (100 - mix) + by * mix) / 100;
        if (!started) { contour[j][0] = target_x; contour[j][1] = target_y; }
        contour[j][0] += (target_x - contour[j][0]) / 10;
        contour[j][1] += (target_y - contour[j][1]) / 10;
    }
    started = 1;
    cv_oy = 0;
    cv_rect(0, 0, 240, STAGE_H, C_BODY);
    for (i = 0; i < 12u; i++, radius = radius * 3u / 2u) {
        uint32_t angle = (uint32_t)tilt + i * (uint32_t)twist + progress * (uint32_t)(twist / 65536);
        int32_t r = (int32_t)(radius / 256u), sine_a = sn(angle, 32767), cosine_a = cs(angle, 32767);
        uint32_t hue = (uint32_t)(sn(i * 0x17000000u + progress * (0x17000000u >> 16) + fm1_ms * 20000u, 8) + 8);
        ink[i] = mix565(tint[0], tint[1], hue);
        ink[i] = mix565(C_BODY, ink[i], r < 24 ? (uint32_t)(4 + r / 2) : 16u);
        for (j = 0; j < 36u; j++) {
            int32_t x = contour[j][0] * r / 1024, y = contour[j][1] * r / 1024;
            px[i][j] = cx + (x * cosine_a - y * sine_a) / 32768;
            py[i][j] = cy + (x * sine_a + y * cosine_a) / 32768;
        }
    }
    for (pass = 0; pass < 3u; pass++) {
        int32_t width = pass == 0u ? 7 : pass == 1u ? 3 : 1;
        for (i = 0; i < 12u; i++) {
            uint16_t colour = mix565(C_BODY, ink[i], pass == 0u ? 2u : pass == 1u ? 5u : 12u);
            for (j = 0; j < 36u; j++) {
                uint16_t segment_colour = colour;
                if (j >= 24u && j < 30u) {
                    if (opening > 25000) continue;
                    segment_colour = mix565(C_BODY, colour, 16u - (uint32_t)opening / 1600u);
                }
                uint32_t next = (j + 1u) % 36u;
                int32_t x0 = px[i][j], y0 = py[i][j], x1 = px[i][next], y1 = py[i][next];
                if ((x0 < -width && x1 < -width) || (x0 > 240 + width && x1 > 240 + width)
                    || (y0 < -width && y1 < -width) || (y0 > STAGE_H + width && y1 > STAGE_H + width)) continue;
                tunnel_stroke(x0, y0, x1, y1, width, segment_colour);
            }
        }
    }
    for (i = 0; i < NINSTRUMENTS; i++) {
        int32_t y = 24 + (int32_t)i * 8;
        cv_rect(3, y - 1, 12, 4, C_BODY);
        cv_rect(5, y, i == family ? 8 : 3, i == family ? 2 : 1,
                i == family ? C_LAMPT : C_SKIRT);
    }
    {
        int32_t y = 24 + (int32_t)family * 8;
        const char *type = INST_VARIANT[snd];
        rrect(15, y - 8, tw(&F16, INST_NAME[family]) + 5, 18, 3, C_BODY);
        tx(17, y - 7, &F16, INST_NAME[family], C_INK);
        if (PV(P_LEN)) {
            uint32_t position = 0, active = 0;
            for (i = 0; i < NV; i++) {
                if (voice[i].busy && (voice[i].gate || voice[i].amp > 0)) {
                    uint32_t t = tpos[voice[i].note];
                    if (t > position) position = t;
                    active = 1;
                }
            }
            if (active) {
                int32_t w = tw(&F16, INST_NAME[family]);
                if (position > TAPE_LEN) position = TAPE_LEN;
                /* The first tape to run out governs the shared indicator for a chord. */
                cv_rect(17, y + 10, w, 1, C_SKIRT);
                cv_rect(17, y + 10, (int32_t)((TAPE_LEN - position) * (uint32_t)w / TAPE_LEN), 1, C_LAMPT);
            }
        }
        rrect(116 - tw(&F16, type) / 2, 103, tw(&F16, type) + 8, 18, 3, C_BODY);
        tx_c(120, 104, &F16, type, C_INK2);
        if (INST_COUNT[family] > 1u) {
            int32_t x = 120 - ((int32_t)INST_COUNT[family] * 7 - 3) / 2;
            for (i = 0; i < INST_COUNT[family]; i++) {
                cv_rect(x + (int32_t)i * 7 - 1, 121, 5, 3, C_BODY);
                cv_rect(x + (int32_t)i * 7, 122, 3, 1, snd == INST_FIRST[family] + i ? C_LAMPT : C_SKIRT);
            }
        }
    }
    if (ly) {
        int32_t w = tw(&F16, MEL_SET_NAME[ly - 1u]);
        rrect(225 - w, 4, w + 10, 20, 4, C_BODY);
        tx(230 - w, 6, &F16, MEL_SET_NAME[ly - 1u], C_LAMPT);
    }
    if (page == PG_LAYER) {
        cv_rect(24, 100, 192, 2, C_SKIRT);
        disc(24 + PV(P_BMIX) * 192 / 100, 101, 2, C_LAMP);
    }
    {
        static const uint8_t mix_param[3] = {P_RMIX, P_EMIX, P_VMIX};
        uint16_t colour[3];
        cv_rect(210, 59, 27, 65, C_BODY);
        for (i = 0; i < 3u; i++) {
            int32_t amount = by_fx ? 0 : PV(mix_param[i]) * f_fx_amt / 32767;
            colour[i] = mix565(C_BODY, C_LAMPT, 2u + (uint32_t)amount * 10u / 100u);
        }
        for (i = 0; i < 3u; i++) {
            int32_t x = 214 + (int32_t)i * 6, j;
            for (j = 0; j < 2; j++) {
                cv_line(x, 62 + j, x + 4, 66 + j, colour[0]);
                cv_line(x + 4 + j, 66, x + 4 + j, 70, colour[0]);
                cv_line(x + 4, 70 + j, x, 74 + j, colour[0]);
                cv_line(x + j, 84 + (int32_t)i * 2, x + j, 96 - (int32_t)i * 2, colour[1]);
            }
        }
        for (i = 1; i <= 10u; i++) {
            int32_t j;
            for (j = 0; j < 2; j++)
                cv_line(210 + (int32_t)i * 2, 112 + j + sn((i - 1u) * 0x19999999u, 4),
                        212 + (int32_t)i * 2, 112 + j + sn(i * 0x19999999u, 4), colour[2]);
        }
    }
}
