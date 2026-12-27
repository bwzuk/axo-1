/* SPDX-License-Identifier: GPL-3.0-only */
/* The axolotl (part of ui.c): drawn from ellipses every frame, so it can squash, lean, wave and spin in time.
 * It dances the section, dresses for the world and reacts to whatever effect is held. */
typedef struct {
    float x, y, s;                               /* the head's middle, the size (1: a 92 px head) */
    float sqx, sqy, lean, turn;                  /* squash; lean in turns; turn 1 front .. -1 (a spin) */
    float al, ar, len;                           /* arms: 0 down, 0.25 out, 0.5 up; their reach */
    float mouth, lid, look;                      /* open 0..1; eyelids 0 open..1 shut; the eyes' glance -1..1 */
    float gill, tail;                            /* the frills' lift, the tail's phase in turns */
} pose_t;
static float P_cx, P_cy, P_s, P_co, P_si, P_tx;
static void pin(float x, float y, float *X, float *Y)      /* a place on it, leaned and turned, on the screen */
{
    const float u = x * P_tx, v = y - 20.0f;
    *X = P_cx + P_s * (u * P_co - v * P_si); *Y = P_cy + P_s * (20.0f + u * P_si + v * P_co);
}
static void blob(float x, float y, float rx, float ry, int h, int l0, int l1)
{
    float X, Y;
    pin(x, y, &X, &Y);
    ell(X, Y, rx * P_s * (0.35f + 0.65f * fm_fabsf(P_tx)), ry * P_s, h, l0, l1);
}
static void tube(float x0, float y0, float x1, float y1, float x2, float y2, float r0, float r1, int h, int l)
{
    float a, b, c, d, e, f;
    pin(x0, y0, &a, &b); pin(x1, y1, &c, &d); pin(x2, y2, &e, &f);
    limb(a, b, c, d, e, f, r0 * P_s, r1 * P_s, h, l);
}
static void stroke(float x0, float y0, float x1, float y1, float w, uint8_t c)
{
    float a, b, e, f;
    pin(x0, y0, &a, &b); pin(x1, y1, &e, &f);
    line(a, b, e, f, w * P_s, c);
}
static void axolotl(const pose_t *p, int w, int stage)     /* stage 0: a shadow of it (an echo), in one ramp; 1: all of it */
{
    int i, k;
    const float qx = p->sqx, qy = p->sqy;
    const int skin = stage ? H_SKIN : H_ACC, frill = stage ? H_GILL : H_ACC, hi = stage ? 13 : 5, lo = stage ? 8 : 4;
    P_cx = p->x; P_cy = p->y; P_s = p->s; P_co = wv(p->lean + 0.25f); P_si = wv(p->lean); P_tx = p->turn * qx;
    /* the tail, behind */
    {
        const float t = wv(p->tail), u = wv(p->tail - 0.16f);
        tube(6.0f, 54.0f, 34.0f + 8.0f * t, 70.0f, 52.0f + 10.0f * t, 44.0f + 14.0f * u, 10.0f, 2.5f, skin, lo + 1);
        if (stage) { stroke(28.0f + 5.0f * t, 54.0f, 53.0f + 10.0f * t, 36.0f + 14.0f * u, 2.0f, lv(frill, 9)); stroke(24.0f + 5.0f * t, 57.0f, 48.0f + 9.0f * t, 42.0f + 12.0f * u, 2.0f, lv(frill, 7)); }
    }
    /* the gills: three a side, feathered */
    for (k = 0; k < 2; k++) {
        const float s = k ? 1.0f : -1.0f;
        for (i = 0; i < 3; i++) {
            const float a = 0.155f - 0.105f * (float)i + p->gill * (0.045f - 0.012f * (float)i) + 0.012f * wv(mu.tm * 0.7f + (float)i * 0.21f + (float)k * 0.4f);   /* turns up from sideways */
            const float bx = s * (37.0f + 3.0f * (i == 1)) * 1.0f, by = -17.0f + 13.0f * (float)i, L = 32.0f - 3.0f * (float)i, cx = wv(a + 0.25f), cy = -wv(a);
            const float ex = bx + s * L * cx, ey = by + L * cy, mx = bx + s * L * 0.6f * cx, my = by + L * 0.6f * cy - 4.0f;
            int j;
            tube(bx, by, mx, my, ex, ey, 4.6f, 2.0f, skin, lo + 1);
            for (j = 1; j < 7; j++) {
                const float t = (float)j / 6.0f, X = bx + s * L * t * cx, Y = by + L * t * cy - 3.0f * t * (1.0f - t) * 4.0f, f = (10.0f - 4.0f * t) * (0.9f + 0.35f * p->gill);
                stroke(X, Y, X + s * f * 0.55f * cx - s * f * cy * 0.75f * s * s, Y + f * 0.55f * cy - f * 0.8f * cx, 2.0f, lv(frill, 10));
                stroke(X, Y, X + s * f * 0.55f * cx + s * f * cy * 0.55f, Y + f * 0.55f * cy + f * 0.8f * cx, 2.0f, lv(frill, 7));
            }
        }
    }
    /* feet, body, arms */
    blob(-13.0f, 71.0f, 10.5f, 6.0f, skin, 1, 1); blob(13.0f, 71.0f, 10.5f, 6.0f, skin, 1, 1);
    blob(-13.0f, 70.5f, 9.0f, 4.6f, skin, hi - 1, lo); blob(13.0f, 70.5f, 9.0f, 4.6f, skin, hi - 1, lo);
    blob(0.0f, 49.0f, 25.5f, 23.5f * qy, skin, 1, 1); blob(0.0f, 49.0f, 24.0f, 22.0f * qy, skin, hi - 1, lo - 1);
    if (stage) blob(0.0f, 53.0f, 15.0f, 15.0f * qy, skin, 14, 12);
    if (stage && w == W_DRIFT) { blob(0.0f, 49.0f, 24.0f, 22.0f * qy, H_SUIT, 13, 8); rect((int)P_cx - 9, (int)(P_cy + P_s * 46.0f), 18, 11, lv(H_SUIT, 5)); px((int)P_cx - 5, (int)(P_cy + P_s * 50.0f), lv(H_LAY, 11)); px((int)P_cx, (int)(P_cy + P_s * 50.0f), lv(H_LAY + 3, 11)); px((int)P_cx + 5, (int)(P_cy + P_s * 50.0f), lv(H_LAY + 1, 12)); }
    for (k = 0; k < 2; k++) {
        const float s = k ? 1.0f : -1.0f, a = (k ? p->ar : p->al) - 0.25f, L = 29.0f * p->len, hx = s * 20.0f + s * L * wv(a + 0.25f), hy = 40.0f - L * wv(a);
        const int sk = stage && w == W_DRIFT ? H_SUIT : skin;
        tube(s * 19.0f, 40.0f, s * 26.0f + s * L * 0.4f * wv(a + 0.25f), 44.0f - L * 0.3f * wv(a), hx, hy, 6.0f, 4.2f, sk, lo + 1);
        for (i = -1; i <= 1; i++) blob(hx + s * 4.0f * wv(a + 0.25f + 0.10f * (float)i), hy - 4.0f * wv(a + 0.10f * (float)i), 2.6f, 2.6f, skin, hi, lo + 2);
    }
    /* the head */
    blob(0.0f, 3.0f, 48.0f * 1.0f, 31.0f * qy + 1.8f, skin, 1, 1);
    blob(0.0f, 3.0f, 46.5f, 31.0f * qy, skin, hi, lo);
    if (!stage) return;
    blob(-2.0f, -13.0f * qy, 27.0f, 9.0f * qy, skin, 14, 13);
    blob(-32.0f, 11.0f, 7.5f, 4.5f, frill, 11, 10); blob(32.0f, 11.0f, 7.5f, 4.5f, frill, 11, 10);
    for (i = 0; i < 4; i++) blob(-14.0f + 9.0f * (float)i, -21.0f * qy + (float)((i * 3) & 3), 1.3f, 1.3f, skin, 8, 8);
    /* the eyes */
    for (k = 0; k < 2; k++) {
        const float s = k ? 1.0f : -1.0f, ex = s * 25.0f, ey = -3.0f;
        float X, Y;
        if (p->lid > 0.8f) {                     /* shut, content */
            for (i = -5; i <= 5; i++) { pin(ex + (float)i, ey + 2.4f - (float)(i * i) * 0.12f, &X, &Y); hs((int)X, (int)X + 2, (int)Y, 0x30); hs((int)X, (int)X + 2, (int)Y + 1, 0x30); }
        } else if (w == W_ELECTRO) {             /* pixels */
            pin(ex, ey, &X, &Y); rect((int)X - 6, (int)Y - 7, 13, 14, 0x30); rect((int)X - 4 + (int)(2.0f * p->look), (int)Y - 5, 8, (int)(10.0f * (1.0f - p->lid)) + 1, lv(H_B, 13 + (int)(2.0f * mu.kick)));
        } else {
            blob(ex, ey, 7.0f, 7.6f * (1.0f - 0.8f * p->lid), H_GREY, 0, 1);
            if (w == W_PSY) { int r; for (r = 6; r > 0; r -= 2) blob(ex, ey, (float)r + 0.6f, ((float)r + 0.8f) * (1.0f - 0.8f * p->lid), (r >> 1) & 1 ? H_A : H_B, 11, 11); blob(ex, ey, 1.6f, 1.6f, H_GREY, 0, 0); }
            else { blob(ex - 2.0f + 2.0f * p->look, ey - 2.6f, 2.5f, 2.5f, H_GREY, 15, 15); blob(ex + 2.0f + 2.0f * p->look, ey + 2.6f, 1.3f, 1.3f, H_GREY, 13, 13); }
        }
    }
    /* the mouth */
    if (p->mouth > 0.18f) {
        blob(0.0f, 14.0f, 11.0f + 2.0f * p->mouth, 2.5f + 8.0f * p->mouth, skin, 1, 1);
        blob(0.0f, 14.5f, 9.6f + 2.0f * p->mouth, 1.4f + 7.0f * p->mouth, frill, 1, 3);
        blob(0.0f, 16.0f + 3.5f * p->mouth, 6.0f, 3.6f * p->mouth, frill, 11, 9);
    } else for (i = -14; i <= 14; i++) { float X, Y; pin((float)i, 15.5f - (float)(i * i) * 0.030f, &X, &Y); hs((int)X, (int)X + 2, (int)Y, lv(skin, 2)); hs((int)X, (int)X + 2, (int)Y + 1, lv(skin, 3)); }
    /* dressed for the place */
    {
        float X, Y, U, V;
        switch (w) {
        case W_DUB:                              /* a mask and snorkel, pushed up */
            blob(0.0f, -20.0f, 33.0f, 12.0f, H_SUIT, 5, 5); blob(0.0f, -20.0f, 31.0f, 10.5f, H_SUIT, 12, 8);
            blob(-14.0f, -20.0f, 12.0f, 7.5f, H_A, 11, 5); blob(14.0f, -20.0f, 12.0f, 7.5f, H_A, 11, 5); blob(-18.0f, -23.0f, 4.0f, 2.0f, H_GREY, 15, 15); blob(10.0f, -23.0f, 4.0f, 2.0f, H_GREY, 15, 15);
            tube(39.0f, -8.0f, 48.0f, -14.0f, 44.0f, -50.0f, 3.2f, 3.2f, H_SUIT, 9); blob(44.0f, -51.0f, 4.6f, 3.4f, H_LAY, 11, 8);
            break;
        case W_TECHNO: {                         /* a visor; its light runs with the bar */
            const float r = 2.0f * fm_fabsf(mu.step * 0.125f - fm_floorf(mu.step * 0.125f) - 0.5f);
            blob(0.0f, -4.0f, 45.0f, 11.5f, H_SUIT, 4, 4); blob(0.0f, -4.0f, 43.5f, 10.0f, H_SUIT, 3, 0);
            blob(-12.0f, -8.5f, 22.0f, 2.2f, H_SUIT, 9, 6);
            for (i = 0; i < 5; i++) blob((r * 2.0f - 1.0f) * 33.0f - (float)(i - 2) * 4.0f, -3.0f, 3.6f, 3.0f, H_LAY, 15 - 3 * (i > 2 ? i - 2 : 2 - i), 9 - 2 * (i > 2 ? i - 2 : 2 - i));
        } break;
        case W_PSY:                              /* a third eye, flowers */
            blob(0.0f, -18.0f, 9.5f, 6.8f, H_GREY, 1, 1); blob(0.0f, -18.0f, 8.0f, 5.4f * (1.0f - 0.9f * mu.env[L_SNARE]), H_GREY, 15, 13); blob(1.5f * wv(mu.tm * 0.3f), -18.0f, 3.6f, 3.6f * (1.0f - 0.9f * mu.env[L_SNARE]), H_A, 11, 7); blob(1.5f * wv(mu.tm * 0.3f), -18.0f, 1.5f, 1.6f, H_GREY, 0, 0);
            for (i = 0; i < 5; i++) { const float fx = -28.0f + 14.0f * (float)i, fy = -27.0f - 5.0f * wv(0.5f * (float)i * 0.25f); int j; if (i == 2) continue; for (j = 0; j < 5; j++) blob(fx + 4.0f * wv((float)j * 0.2f + mu.tm * 0.1f), fy + 4.0f * wv((float)j * 0.2f + 0.25f + mu.tm * 0.1f), 2.8f, 2.8f, i & 1 ? H_A : H_C, 13, 10); blob(fx, fy, 2.2f, 2.2f, H_LAY + 1, 14, 12); }
            break;
        case W_DNB: {                            /* flying goggles, and a scarf in the wind */
            float q0 = 0.0f, v0 = 0.0f;
            blob(0.0f, 31.0f, 26.0f, 6.0f, H_LAY, 5, 4); blob(0.0f, 30.0f, 25.0f, 5.0f, H_LAY, 11, 7);
            for (i = 0; i < 9; i++) { const float t = (float)i, sx_ = 22.0f + 6.5f * t, sy_ = 31.0f - 1.6f * t + 6.0f * wv(mu.tm * 1.9f - t * 0.13f) * t * 0.16f; pin(sx_, sy_, &X, &Y); if (i) { line(q0, v0, X, Y, 9.0f * P_s, lv(H_LAY, i & 1 ? 9 : 7)); } q0 = X; v0 = Y; }
            pin(-46.0f, -13.0f, &X, &Y); pin(46.0f, -13.0f, &U, &V); line(X, Y, U, V, 6.0f * P_s, lv(H_SUIT, 5));
            for (k = -1; k <= 1; k += 2) { blob(16.0f * (float)k, -17.0f, 14.5f, 11.5f, H_SUIT, 8, 3); blob(16.0f * (float)k, -17.0f, 12.0f, 9.0f, H_A, 14, 8); blob(16.0f * (float)k - 4.0f, -21.0f, 4.0f, 2.5f, H_GREY, 15, 15); }
        } break;
        case W_ELECTRO:                          /* a tin hat with an aerial, bolts */
            blob(0.0f, -20.0f, 40.0f, 14.0f, H_SUIT, 1, 1); blob(0.0f, -20.0f, 38.5f, 12.6f, H_SUIT, 13, 5);
            pin(-40.0f, -13.0f, &X, &Y); pin(40.0f, -13.0f, &U, &V); line(X, Y, U, V, 5.0f * P_s, lv(H_SUIT, 7));
            for (i = -2; i <= 2; i++) blob(15.0f * (float)i, -13.0f, 1.7f, 1.7f, H_SUIT, 14, 12);
            stroke(0.0f, -32.0f, 0.0f, -47.0f, 2.0f, lv(H_SUIT, 11)); blob(0.0f, -49.0f, 4.4f + 1.6f * mu.kick, 4.4f + 1.6f * mu.kick, H_C, 8 + (int)(7.0f * mu.kick), 6 + (int)(6.0f * mu.kick));
            blob(-46.0f, 2.0f, 5.0f, 8.0f, H_SUIT, 11, 5); blob(46.0f, 2.0f, 5.0f, 8.0f, H_SUIT, 11, 5);
            break;
        default:                                 /* a bowl */
            pin(0.0f, 1.0f, &X, &Y);
            ring(X, Y, 54.0f * P_s, 2.6f, lv(H_SUIT, 11));
            for (i = 0; i < 16; i++) { const float a = 0.56f + 0.010f * (float)i; blob(47.0f * wv(a + 0.25f) / (P_tx == 0.0f ? 1.0f : fm_fabsf(P_tx)), 1.0f + 47.0f * wv(a), 2.0f, 2.0f, H_GREY, 14, 14); }
            pin(0.0f, 41.0f, &X, &Y); rrect((int)(X - 25.0f * P_s), (int)Y - 3, (int)(50.0f * P_s), 7, lv(H_SUIT, 8));
            break;
        }
    }
}

/* the dance: chosen by the section and the bar, always on the beat */
static float ph_(float f) { const float x = mu.step * f; return x - fm_floorf(x); }
static void dance(pose_t *p, int w, uint32_t fx)
{
    const float b = mu.beat, up = fm_fabsf(wv(b * 0.5f)), bar = ph_(1.0f / 16.0f), half = ph_(1.0f / 8.0f);
    const float sw = wv(half), e = 0.35f + 0.65f * mu.en, slow = w == W_DRIFT ? 0.35f : 1.0f;
    int mv = (int)(ax_hash(ax_bar / 4u * 3u + 11u + (uint32_t)w) % 6u);
    static float blink_t, blink;
    p->x = 120.0f; p->y = 118.0f; p->s = 0.94f; p->turn = 1.0f; p->lean = 0.0f; p->len = 1.0f; p->look = 0.0f;
    p->al = p->ar = 0.10f; p->mouth = 0.0f; p->lid = 0.0f; p->gill = 0.4f * mu.env[L_HAT] + 0.4f * mu.kick; p->tail = mu.step * (1.0f / 16.0f);
    p->sqx = p->sqy = 1.0f;
    blink_t -= mu.dt;
    if (blink_t < 0.0f) { blink_t = 1.6f + 3.5f * srf(); blink = 1.0f; }
    blink -= mu.dt * 7.0f;
    if (blink > 0.0f) p->lid = blink > 0.5f ? 1.0f : 0.5f;
    if (!mu.playing) {                           /* asleep on its feet */
        const float br = wv(mu.tm * 0.16f);
        p->lid = 1.0f; p->sqy = 1.0f + 0.02f * br; p->y += 2.0f * br; p->lean = 0.012f * wv(mu.tm * 0.08f); p->gill = 0.1f + 0.1f * br; p->tail = mu.tm * 0.12f; p->al = p->ar = 0.05f;
        return;
    }
    if (mu.sec == SEC_BREAK) mv = 6;
    if (mu.sec == SEC_BUILD) mv = 7;
    if (mu.sec == SEC_DROP && ax_sec_bar < 2u) mv = 3;
    p->sqy = 1.0f - 0.10f * mu.kick * slow; p->sqx = 1.0f + 0.07f * mu.kick * slow;
    p->y += 5.0f * mu.kick * slow;
    switch (mv) {
    case 0: p->y -= 7.0f * up * e * slow; p->lean = 0.020f * sw * e; p->al = 0.12f + 0.10f * up; p->ar = 0.12f + 0.10f * (1.0f - up); break;                 /* a bob */
    case 1: p->x += 15.0f * sw * e; p->lean = 0.035f * sw * e; p->al = 0.20f + 0.15f * sw; p->ar = 0.20f - 0.15f * sw; p->look = sw; break;                  /* side to side */
    case 2: p->al = 0.42f + 0.06f * wv(b); p->ar = 0.42f - 0.06f * wv(b); p->lean = 0.03f * sw; p->y -= 4.0f * up; break;                                    /* hands up */
    case 3: p->y -= 20.0f * up * e * slow; p->al = p->ar = 0.18f + 0.26f * up; p->mouth = 0.3f + 0.5f * up; break;                                            /* jumping */
    case 4: p->lean = 0.050f * wv(ph_(0.25f)) * e * slow; p->y += 5.0f * fm_fabsf(wv(b)); p->al = 0.25f; p->ar = 0.25f; p->lid = 0.5f; break;                /* heads down */
    case 5: p->al = half < 0.5f ? 0.44f : 0.10f; p->ar = half < 0.5f ? 0.10f : 0.44f; p->lean = half < 0.5f ? -0.022f : 0.022f; p->x += half < 0.5f ? -7.0f : 7.0f; break;   /* the point */
    case 6: p->y += 6.0f * wv(mu.tm * 0.18f) - 6.0f; p->lid = 1.0f; p->al = 0.36f + 0.04f * wv(mu.tm * 0.21f); p->ar = 0.36f + 0.04f * wv(mu.tm * 0.21f + 0.3f); p->lean = 0.02f * wv(mu.tm * 0.12f); break;   /* adrift */
    default: { const float r = mu.rise; p->x += (srf() - 0.5f) * 9.0f * r * r; p->y -= 5.0f * up - 5.0f * r + (srf() - 0.5f) * 5.0f * r * r; p->al = p->ar = 0.12f + 0.34f * r; p->mouth = r; p->gill += r; p->s += 0.08f * r; } break;   /* winding up */
    }
    if (mu.env[L_LEAD] > 0.4f && p->mouth < 0.45f && p->lid < 0.8f) p->mouth = 0.45f;       /* it sings the lead */
    if (w == W_DRIFT) { p->y += 7.0f * wv(mu.tm * 0.10f); p->x += 9.0f * wv(mu.tm * 0.063f); p->lean += 0.03f * wv(mu.tm * 0.05f); }
    if (w == W_DNB) { p->x -= 6.0f; p->lean += 0.018f; }
    if (bar < 0.0f) p->look = 0.0f;
    if (fx >> FX_TAPE & 1u) { p->turn = wv(mu.tm * 2.2f + 0.25f); p->mouth = 1.0f; }
    if (fx >> FX_FREEZE & 1u) { p->x = 120.0f; p->y = 118.0f; p->lean = 0.015f; p->lid = 0.0f; p->mouth = 0.6f; p->al = 0.4f; p->ar = 0.15f; p->sqx = p->sqy = 1.0f; p->gill = 0.0f; p->turn = 1.0f; }
    if (fx >> FX_NOKICK & 1u) { p->y -= 16.0f + 3.0f * wv(mu.tm * 0.4f); p->al = p->ar = 0.30f + 0.03f * wv(mu.tm); }
    if (fx >> FX_ROLL & 1u) { p->x += (srf() - 0.5f) * 8.0f; p->al = 0.2f + 0.2f * srf(); p->ar = 0.2f + 0.2f * srf(); p->mouth = 0.8f; }
    if (fx >> FX_RISER & 1u) { p->al = p->ar = 0.48f; p->mouth = 0.9f; p->x += (srf() - 0.5f) * 5.0f; }
    if (fx >> FX_CRASH & 1u) { p->mouth = 1.0f; p->al = p->ar = 0.36f; p->gill = 1.2f; }
}
static void ice(float x, float y)                /* FREEZE: a block of it */
{
    int i;
    const int X = (int)x - 66, Y = (int)y - 62;
    for (i = 0; i < 144; i++) hsadd(X + (i < 4 ? 4 - i : 0), X + 132 - (i > 139 ? i - 139 : 0), Y + i, 1);
    frame(X, Y, 132, 144, 0x3E);
    for (i = 0; i < 3; i++) line((float)X + 12.0f + 12.0f * (float)i, (float)Y + 40.0f - 7.0f * (float)i, (float)X + 40.0f + 7.0f * (float)i, (float)Y + 12.0f - 2.0f * (float)i, 2.0f, 0x3F);
}
