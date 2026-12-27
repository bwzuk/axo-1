/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's worlds (part of ui.c): one moving picture each, driven by what the band plays. */
static struct {                                  /* the music as the pictures see it, worked out once a frame */
    float step, beat, bar4;                      /* sixteenths since the start; the beat's phase 0..1; four bars' */
    float env[NL], kick;                         /* each layer's last hit, dying away */
    uint32_t hits[NL], t, seen_step, step_ms;
    uint32_t fired;                              /* layers that hit since the last frame */
    float en, rise, dt, tm;                      /* energy, a build's climb, seconds a frame, seconds */
    uint8_t playing, sec, w;
} mu;
static uint32_t sr = 0x2545F491u;                /* the pictures' own chance */
static uint32_t srnd(void) { sr ^= sr << 13; sr ^= sr >> 17; sr ^= sr << 5; return sr; }
static float srf(void) { return (float)(srnd() >> 8) * (1.0f / 16777216.0f); }
static inline float wv(float turns) { return fm_sin_turns(turns - fm_floorf(turns)); }

/* echo rings: a chord's, then its repeats */
static struct { float r, l; uint8_t on; } ec_[6];
static float ec_wait, ec_lev;
static void rings_run(void)
{
    int i, spawn = 0;
    float l = 0.0f;
    if (mu.fired >> L_CHORD & 1u) { spawn = 1; l = 1.0f; ec_lev = 0.8f; ec_wait = 0.0f; }
    else if (ec_lev > 0.2f) {
        ec_wait += mu.dt;
        if (ec_wait > 0.36f) { ec_wait = 0.0f; spawn = 1; l = ec_lev; ec_lev *= 0.72f; }
    }
    for (i = 0; i < 6; i++) {
        if (spawn && !ec_[i].on) { ec_[i].on = 1; ec_[i].r = 30.0f; ec_[i].l = l; spawn = 0; continue; }
        if (ec_[i].on) { ec_[i].r += mu.dt * 120.0f; ec_[i].l -= mu.dt * 0.75f; if (ec_[i].l <= 0.05f || ec_[i].r > 170.0f) ec_[i].on = 0; }
    }
}

/* small things that drift: bubbles, sparks, stars, leaves */
#define NPT 40
static struct { float x, y, z; } pt[NPT];
static void pt_seed(void)
{
    int i;
    for (i = 0; i < NPT; i++) { pt[i].x = srf() * 240.0f; pt[i].y = srf() * 240.0f; pt[i].z = 0.25f + 0.75f * srf(); }
}

/* DUB: the deep. Two speaker stacks on the sea bed, light from above, rings of echo */
static void stack(int x, float pump, float tw_)
{
    int i;
    rrect(x, 92, 50, 112, lv(H_B, 1));
    rrect(x + 2, 94, 46, 108, lv(H_B, 3));
    frame(x + 2, 94, 46, 108, lv(H_B, 6));
    for (i = 0; i < 2; i++) {
        const float cy = i ? 172.0f : 126.0f, r = i ? 20.0f : 17.0f, p = (i ? pump : tw_) * 2.6f;
        ell((float)x + 25.0f, cy, r + 1.0f, r + 1.0f, H_B, 1, 5);
        ell((float)x + 25.0f, cy, r - 2.0f, r - 2.0f, H_B, 7, 4);
        ell((float)x + 25.0f, cy, r - 6.0f + p, r - 6.0f + p, H_B, 2, 6);
        ell((float)x + 25.0f, cy, r * 0.34f + p, r * 0.34f + p, H_C, 6 + (int)(p * 2.0f), 3);
    }
    ell((float)x + 25.0f, 102.0f, 4.0f, 4.0f, H_C, 5, 3);
}
static void scene_dub(void)
{
    int i, x, y;
    grad(0, 206, H_A, 8.6f, 1.6f);
    for (i = 0; i < 4; i++) {                    /* sunlight, swaying */
        const float a = wv(mu.tm * 0.05f + (float)i * 0.31f) * 34.0f, x0 = 30.0f + (float)i * 62.0f;
        beam(x0, -30.0f, x0 + a - 28.0f, x0 + a + 14.0f, 206, 1);
    }
    for (i = 0; i < 6; i++) if (ec_[i].on) ring(120.0f, 126.0f, ec_[i].r, 1.0f + 4.0f * ec_[i].l, lv(H_A, 5 + (int)(ec_[i].l * 9.0f)));
    for (i = 0; i < 3; i++) {                    /* fish going by */
        const float s = (i & 1) ? -1.0f : 1.0f, fx = 120.0f + s * ((mu.tm * (13.0f + 5.0f * (float)i) + (float)i * 97.0f) - 300.0f * fm_floorf((mu.tm * (13.0f + 5.0f * (float)i) + (float)i * 97.0f) / 300.0f) - 150.0f);
        const float fy = 62.0f + 26.0f * (float)i + 5.0f * wv(mu.tm * 0.4f + (float)i * 0.3f);
        ell(fx, fy, 8.0f, 4.0f, H_C, 9 - i, 5 - i);
        for (x = 0; x < 6; x++) { const int h = 1 + x * 2 / 3, X = (int)(fx - s * (7.0f + (float)x)); for (y = -h; y <= h; y++) px(X, (int)fy + y, lv(H_C, 7 - i)); }
        px((int)(fx + s * 4.0f), (int)fy - 1, 0x30);
    }
    for (y = 204; y < SH; y++) grow_(y, H_C, 16 + (y - 204) * 2);   /* sand */
    stack(4, mu.env[L_BASS], mu.env[L_HAT] * 0.8f);
    stack(186, mu.env[L_BASS], mu.env[L_SNARE] * 0.8f);
    for (i = 0; i < 9; i++) {                    /* weed */
        const float bx = 60.0f + 14.0f * (float)i + (float)(i * i % 5) * 2.0f, h = 18.0f + (float)(i * 7 % 5) * 6.0f;
        for (y = 0; y < (int)h; y++) { const int X = (int)(bx + wv(mu.tm * 0.16f + (float)i * 0.2f + (float)y * 0.012f) * (float)y * 0.28f); hs(X, X + 3, 208 - y, lv(H_A, 3 + y * 4 / (int)h)); }
    }
    for (i = 0; i < NPT / 2; i++) {              /* bubbles; the hats let more go */
        pt[i].y -= mu.dt * (16.0f + 40.0f * pt[i].z) * (1.0f + mu.env[L_HAT]);
        if (pt[i].y < -6.0f) { pt[i].y = 214.0f; pt[i].x = srf() * 240.0f; }
        { const float r = 1.0f + 2.6f * pt[i].z, X = pt[i].x + 4.0f * wv(mu.tm * 0.6f + pt[i].z * 9.0f); ring(X, pt[i].y, r + 0.6f, 1.0f, lv(H_A, 11)); px((int)X - 1, (int)pt[i].y - 1, lv(H_A, 15)); }
    }
}

/* TECHNO: a hall. A wall of light, beams, a floor that runs, and the crowd */
static void scene_techno(void)
{
    int c, r, i, x;
    const uint32_t bar = ax_bar;
    const int pat = (int)(ax_hash(bar / 4u + 77u) % 5u), t = (int)mu.step;
    grad(0, 150, H_A, 0.4f, 1.4f);
    for (c = 0; c < 15; c++)                     /* the wall */
        for (r = 0; r < 8; r++) {
            float l;
            switch (pat) {
            case 0: { const float h = mu.env[c / 2 % NL] * 8.0f * (0.7f + 0.3f * wv((float)c * 0.37f)); l = (float)(8 - r) < h ? 9.0f + (float)(8 - r) * 0.5f : 0.6f; } break;
            case 1: l = ((c + r + t) & 3) == 0 ? 12.0f * mu.kick + 3.0f : 0.6f; break;
            case 2: { const float d = fm_fabsf((float)c - 7.0f) + fm_fabsf((float)r - 3.5f), q = 11.0f * (1.0f - mu.kick); l = fm_fabsf(d - q) < 1.3f ? 13.0f : 0.6f; } break;
            case 3: l = ((c ^ r ^ (t >> 2)) & 1) ? 3.0f + 8.0f * mu.kick : 0.6f; break;
            default: l = c == (t * 2) % 15 || c == 14 - (t * 2) % 15 ? 12.0f : ax_hash((uint32_t)(c * 13 + r * 71 + t)) % 11u == 0u ? 9.0f : 0.6f; break;
            }
            rect(8 + c * 15, 38 + r * 12, 12, 9, lv(pat & 1 ? H_C : H_B, (int)l));
        }
    for (i = 0; i < 4; i++) {                    /* moving heads: they pick a place every bar */
        const float x0 = 30.0f + 60.0f * (float)i, a = wv(mu.step * (1.0f / 64.0f) * (i & 1 ? 1.0f : -1.0f) + (float)i * 0.21f) * 90.0f;
        const float w = 9.0f + 16.0f * mu.en;
        if ((t >> 3 & 3) != i || mu.en > 0.7f) beam(x0, 0.0f, x0 + a - w, x0 + a + w, 176, 1 + (int)(2.5f * mu.kick));
        ell(x0, 1.0f, 6.0f, 5.0f, H_A, 14, 10);
    }
    for (r = 134; r < SH; r++) grow_(r, H_A, 8 + (r - 134) / 4);
    for (i = 0; i < 9; i++) {                    /* the floor's lines, a beat apart */
        const float z = (float)i + 1.0f - mu.beat, y = 134.0f + 70.0f / z;
        if (y < 240.0f) hs(0, SW, (int)y, lv(H_B, cl(13 - i * 2 + (int)(mu.kick * 4.0f), 2, 15)));
    }
    for (i = -7; i <= 7; i++) line(120.0f + 9.0f * (float)i, 134.0f, 120.0f + 46.0f * (float)i, 240.0f, 1.0f, lv(H_B, 5));
    for (i = 0; i < 13; i++) {                   /* the crowd */
        const float b = fm_fabsf(wv(mu.beat * 0.5f + (float)(i % 3) * 0.05f)) * (3.0f + 6.0f * mu.en), X = 8.0f + 19.0f * (float)i, Y = 200.0f + (float)(i * 5 % 7) - b;
        ell(X, Y, 8.0f, 9.0f, H_GREY, 0, 0);
        rect((int)X - 11, (int)Y + 7, 22, 44, 0x30);
        if ((i * 7 + (int)(bar & 3u)) % 4 == 0 || (mu.sec == SEC_DROP && i % 3 == 0) || mu.sec == SEC_PEAK) {
            const float s = (i & 1) ? 1.0f : -1.0f;
            line(X + s * 9.0f, Y + 12.0f, X + s * 13.0f, Y - 14.0f - b, 5.0f, 0x30);
        }
        for (x = -6; x <= 6; x++) px((int)X + x, (int)Y - 8 + x * x / 6, lv(H_B, 4 + (int)(mu.kick * 7.0f)));
    }
}

/* PSY: a tunnel that folds, in a quarter of the table (the rest is mirrors) */
static uint8_t tun_a[60 * 60] EN_POOL, tun_d[60 * 60] EN_POOL;
static uint8_t tun_ok, sin8[256];
static void tun_make(void)
{
    int x, y;
    for (x = 0; x < 256; x++) sin8[x] = (uint8_t)(127.5f + 127.0f * wv((float)x * (1.0f / 256.0f)));
    for (y = 0; y < 60; y++)
        for (x = 0; x < 60; x++) {
            const float dx = (float)x + 0.5f, dy = (float)y + 0.5f, r = fm_sqrtf(dx * dx + dy * dy), m = dy / (dx + dy);
            tun_a[y * 60 + x] = (uint8_t)(64.0f * m * (1.0f + 0.27f * (1.0f - m) * (2.0f * m - 1.0f)));   /* 0..64: a quarter turn, near enough */
            tun_d[y * 60 + x] = (uint8_t)clf(1500.0f / (r + 5.0f), 0.0f, 255.0f);
        }
    tun_ok = 1;
}
static void eye(float x, float y, float r, float open)
{
    ell(x, y, r + 2.0f, (r * 0.62f + 2.0f) * open + 1.0f, H_A, 1, 1);
    ell(x, y, r, r * 0.62f * open, H_GREY, 15, 12);
    if (open > 0.3f) { ell(x + 3.0f * wv(mu.tm * 0.21f), y, r * 0.42f, r * 0.42f * open + 0.6f, H_B, 11, 7); ell(x + 3.0f * wv(mu.tm * 0.21f), y, r * 0.2f, r * 0.2f * open + 0.4f, H_GREY, 0, 0); }
}
static void shroom(float x, float y, float s, int h)
{
    const float q = 1.0f + 0.10f * mu.kick;
    limb(x, y, x + 2.0f * wv(mu.tm * 0.3f + x), y - 14.0f * s, x, y - 24.0f * s, 6.0f * s, 4.0f * s, H_GREY, 11);
    ell(x, y - 26.0f * s, 21.0f * s * q, 14.0f * s / q, h, 2, 2);
    ell(x, y - 27.0f * s, 19.0f * s * q, 12.0f * s / q, h, 12, 6);
    ell(x - 8.0f * s, y - 29.0f * s, 3.4f * s, 2.8f * s, H_GREY, 15, 14); ell(x + 7.0f * s, y - 25.0f * s, 3.0f * s, 2.4f * s, H_GREY, 15, 14); ell(x + 1.0f * s, y - 34.0f * s, 3.2f * s, 2.4f * s, H_GREY, 15, 14);
}
static void scene_psy(void)
{
    static float ta, td, tz;
    int x, y;
    const uint32_t f = ax_hash(ax_bar / 8u + 5u);
    const uint32_t sym = 2u + f % 3u;
    uint32_t A, D, Z;
    if (!tun_ok) tun_make();
    ta += mu.dt * (14.0f + 30.0f * mu.env[L_LEAD]); td += mu.dt * (60.0f + 190.0f * mu.en * (0.4f + mu.kick)); tz += mu.dt * 23.0f;
    A = (uint32_t)(int32_t)ta; D = (uint32_t)(int32_t)td; Z = (uint32_t)(int32_t)tz;
    for (y = 0; y < 60; y++) {
        const uint8_t *pa = tun_a + y * 60, *pd = tun_d + y * 60;
        uint8_t *u = fb + (59 - y) * 2 * SW, *d = fb + (60 + y) * 2 * SW;
        for (x = 0; x < 60; x++) {
            const uint32_t a = pa[x], dd = pd[x];
            const uint32_t v = (uint32_t)sin8[(a * 4u * sym + A) & 255u] + sin8[(dd * 2u + D) & 255u] + sin8[(a * 8u + dd + Z) & 255u];
            uint32_t w = v + (D >> 2), h = w >> 7, l = w >> 3 & 15u;
            uint16_t c;
            if (h & 1u) l = 15u - l;
            l = (l * (uint32_t)(300u - (dd > 200u ? 200u : dd))) >> 8;                       /* the far end darker */
            if (l > 11u) l = 11u;
            c = (uint16_t)((h % 3u << 4 | l) * 0x0101u);
            { uint16_t *q = (uint16_t *)(void *)(u + 120 + 2 * x); q[0] = c; q[SW / 2] = c; q = (uint16_t *)(void *)(u + 118 - 2 * x); q[0] = c; q[SW / 2] = c; }
            { uint16_t *q = (uint16_t *)(void *)(d + 120 + 2 * x); q[0] = c; q[SW / 2] = c; q = (uint16_t *)(void *)(d + 118 - 2 * x); q[0] = c; q[SW / 2] = c; }
        }
    }
    eye(32.0f, 84.0f + 4.0f * wv(mu.tm * 0.2f), 15.0f, 1.0f - mu.env[L_SNARE]);
    eye(208.0f, 84.0f - 4.0f * wv(mu.tm * 0.2f), 15.0f, 1.0f - mu.env[L_SNARE]);
    shroom(26.0f, 206.0f, 1.2f, H_C); shroom(54.0f, 208.0f, 0.7f, H_A); shroom(214.0f, 206.0f, 1.3f, H_A); shroom(186.0f, 208.0f, 0.75f, H_C);
}

/* D&B: dusk over the jungle, at speed */
static float scrl;
static float hills(float x, uint32_t k)          /* a smooth skyline */
{
    const float f = fm_floorf(x), t = x - f, u = t * t * (3.0f - 2.0f * t);
    const float a = (float)(ax_hash((uint32_t)(int32_t)f * 31u + k) & 255u), b = (float)(ax_hash((uint32_t)((int32_t)f + 1) * 31u + k) & 255u);
    return (a + (b - a) * u) * (1.0f / 255.0f);
}
static void palm(float x, float y, float s, uint8_t c, float sway)
{
    int i;
    const float tx = x + 10.0f * s + sway, ty = y - 62.0f * s;
    for (i = 0; i < 12; i++) { const float t = (float)i / 11.0f; ell(x + (tx - x) * t * t, y + (ty - y) * t, 3.4f * s * (1.2f - t * 0.6f), 4.0f * s, c >> 4, c & 15, c & 15); }
    for (i = 0; i < 7; i++) {
        const float a = -0.5f + (float)i * (1.0f / 6.0f), ex = tx + 40.0f * s * wv(a * 0.5f) + sway, ey = ty - 20.0f * s * wv(a * 0.5f + 0.25f) + 14.0f * s;
        float px_ = tx, py_ = ty;
        int k;
        for (k = 1; k <= 7; k++) {
            const float t = (float)k / 7.0f, u = 1.0f - t, X = u * u * tx + 2.0f * u * t * (tx + (ex - tx) * 0.6f) + t * t * ex, Y = u * u * ty + 2.0f * u * t * (ey - 24.0f * s) + t * t * ey;
            line(px_, py_, X, Y, 4.0f * s * (1.1f - t * 0.7f) + 1.0f, c);
            line(X, Y, X - 2.0f, Y + 9.0f * s * u + 3.0f * s, 1.0f, c);
            px_ = X; py_ = Y;
        }
    }
}
static void scene_dnb(void)
{
    int x, y, i, k;
    const float v = mu.playing ? (120.0f + 200.0f * mu.en) : 18.0f, sun = 50.0f + 5.0f * mu.env[L_BASS];
    scrl += mu.dt * v;
    if (scrl > 1.0e5f) scrl -= 1.0e5f;
    grad(0, 60, H_B, 2.0f, 8.0f); grad(60, 158, H_A, 5.0f, 11.0f);
    for (y = 54; y < 66; y++) grow_(y, (y * 7 & 7) < y - 54 ? H_A : H_B, (y & 1) ? 88 : 128);
    for (y = -(int)sun; y <= (int)sun; y++) {    /* the sun, cut by the heat */
        const float w = fm_sqrtf(sun * sun - (float)(y * y));
        if (y > 4 && ((y + (int)(mu.tm * 9.0f)) & 7) < y / 9) continue;
        hs((int)(164.0f - w), (int)(164.0f + w), 100 + y, lv(H_A, 15 - (y + (int)sun) / 14));
    }
    for (i = 0; i < 5; i++) {                    /* birds */
        const float X = 250.0f - (mu.tm * 21.0f + (float)i * 19.0f) + 280.0f * fm_floorf((mu.tm * 21.0f + (float)i * 19.0f) / 280.0f), Y = 50.0f + (float)(i * 11 % 17), f = 4.0f * wv(mu.tm * 1.7f + (float)i * 0.3f);
        line(X - 6.0f, Y - f, X, Y, 1.0f, 0x30); line(X, Y, X + 6.0f, Y - f, 1.0f, 0x30);
    }
    for (k = 0; k < 2; k++) {                    /* two ridges */
        const uint8_t c = lv(H_B, k ? 1 : 4);
        for (x = 0; x < SW; x += 2) {
            const float h = hills(((float)x + scrl * (k ? 0.32f : 0.12f)) * (k ? 0.045f : 0.028f), (uint32_t)k * 97u + 3u);
            int y0 = (k ? 168 : 146) - (int)(h * (k ? 42.0f : 36.0f));
            for (y = y0; y < (k ? 190 : 176); y++) { uint8_t *p = fb + y * SW + x; p[0] = c; p[1] = c; }
        }
    }
    for (y = 186; y < SH; y++) grow_(y, H_A, y < 190 ? 110 : 62 - (y - 190) / 2);           /* the river */
    for (i = 0; i < 12; i++) {
        const float s = 0.7f + 0.1f * (float)(i % 5), X = 240.0f - (scrl * s * 1.5f + (float)i * 71.0f) + 330.0f * fm_floorf((scrl * s * 1.5f + (float)i * 71.0f) / 330.0f);
        hs((int)X - 45, (int)X, 190 + i * 4, lv(H_A, 7 + i % 4 + (int)(4.0f * mu.env[L_SNARE])));
    }
    for (i = 0; i < 4; i++) {                    /* palms going past */
        const float d = scrl * 0.62f + (float)i * 92.0f, X = 310.0f - (d - 368.0f * fm_floorf(d / 368.0f));
        palm(X, 192.0f, 0.95f + 0.25f * (float)(i & 1), lv(H_C, 1 + (i & 1)), 3.0f * mu.env[L_SNARE]);
    }
}

/* ELECTRO: a city that is an equaliser, lightning on the snare */
static void scene_electro(void)
{
    int i, x, y;
    static float bolt[9];
    grad(0, 170, H_A, 1.0f, 7.5f);
    for (i = 0; i < 26; i++) { const uint32_t h = ax_hash((uint32_t)i * 7u + 1u); px((int)(h % 240u), (int)(h >> 9 & 127u), lv(H_B, (h >> 20 & 7u) + (((int)(mu.tm * 3.0f) + i) & 3 ? 4 : 8))); }
    ell(186.0f, 70.0f, 24.0f, 24.0f, H_C, 14, 8);                                            /* a moon with a grid */
    for (i = 0; i < 6; i++) { hs(162, 211, 52 + i * 8, lv(H_A, 5)); }
    if (mu.fired >> L_SNARE & 1u) for (i = 0; i < 9; i++) bolt[i] = (srf() - 0.5f) * 30.0f;
    if (mu.env[L_SNARE] > 0.35f) {
        const float X = 30.0f + (float)(ax_hash(mu.hits[L_SNARE]) % 90u);
        for (i = 0; i < 8; i++) { line(X + bolt[i], 14.0f + (float)i * 16.0f, X + bolt[i + 1], 30.0f + (float)i * 16.0f, 3.0f, lv(H_B, 15)); }
    }
    for (i = 0; i < 12; i++) {                   /* the towers: a layer each, rising with it */
        const uint32_t h = ax_hash((uint32_t)i * 53u + 9u);
        const float e = mu.env[(i * 5 + 3) % NL];
        const int w = 20, X = i * 20, H = 34 + (int)(h % 44u) + (int)(e * 26.0f), Y = 176 - H;
        rect(X, Y, w, H, lv(H_A, 1)); hs(X, X + w, Y, lv(H_B, 5 + (int)(9.0f * e)));
        for (y = 0; y < 3; y++) px(X + 10, Y - 1 - y, lv(H_B, 7));
        for (y = Y + 5; y < 172; y += 7)
            for (x = 0; x < 3; x++) {
                const uint32_t q = ax_hash((uint32_t)(y / 7 * 3 + x + i * 91) + (uint32_t)(mu.step * 0.25f) / 4u * 977u);
                if (q % 5u < 2u + (uint32_t)(e * 2.4f)) rect(X + 3 + x * 5, y, 3, 4, lv(q & 32u ? H_C : H_B, 8 + (int)(q >> 8 & 3u) + (int)(3.0f * e)));
            }
    }
    for (y = 176; y < SH; y++) grow_(y, H_A, 30 - (y - 176) / 4);
    for (i = 0; i < 9; i++) { const float z = (float)i + 1.0f - (mu.step * 0.125f - fm_floorf(mu.step * 0.125f)), Y = 176.0f + 40.0f / z; if (Y < 240.0f) hs(0, SW, (int)Y, lv(H_C, cl(12 - i, 3, 12))); }
    for (i = -8; i <= 8; i++) line(120.0f + 14.0f * (float)i, 176.0f, 120.0f + 60.0f * (float)i, 240.0f, 1.0f, lv(H_C, 6));
}

/* DRIFT: a long way out */
static void scene_drift(void)
{
    int i, x, y;
    grad(0, 240, H_A, 0.7f, 3.4f);
    for (i = 0; i < NPT; i++) {                  /* stars, three depths */
        pt[i].x -= mu.dt * (3.0f + 15.0f * pt[i].z * pt[i].z);
        if (pt[i].x < 0.0f) { pt[i].x += 240.0f; pt[i].y = srf() * 240.0f; }
        x = (int)pt[i].x; y = (int)pt[i].y;
        { const int l = 5 + (int)(8.0f * pt[i].z) + (int)(3.0f * wv(mu.tm * (0.3f + pt[i].z) + (float)i * 0.37f)); px(x, y, lv(H_A, l)); if (pt[i].z > 0.7f) { px(x + 1, y, lv(H_A, l - 4)); px(x - 1, y, lv(H_A, l - 4)); px(x, y + 1, lv(H_A, l - 4)); px(x, y - 1, lv(H_A, l - 4)); } }
    }
    for (i = 0; i < 3; i++) {                    /* the curtains: the chord lights them */
        const float am = (4.5f + 7.0f * mu.env[i == 0 ? L_CHORD : i == 1 ? L_LEAD : L_ATMOS]) * (0.6f + 0.6f * mu.en);
        for (x = 0; x < SW; x += 2) {
            const float f = (float)x * (1.0f / 240.0f), y0 = 44.0f + 22.0f * (float)i + 20.0f * wv(f * (0.7f + 0.2f * (float)i) + mu.tm * (0.030f + 0.011f * (float)i)) + 7.0f * wv(f * 2.3f - mu.tm * 0.05f);
            const int n = 30 + (int)(16.0f * wv(f * 5.0f + mu.tm * 0.09f + (float)i * 0.4f)), top = (int)y0;
            int k;
            const float vs = 0.75f + 0.25f * wv(f * 19.0f + mu.tm * 0.2f) + 0.2f * wv(f * 43.0f - mu.tm * 0.13f);
            for (k = 0; k < n; k += 1) {
                const int l = (int)(am * vs * (k < 9 ? (float)k * 0.111f : 1.0f - (float)(k - 9) / (float)(n - 9)));
                uint8_t *p = fb + (top + k) * SW + x;
                if (l > 0 && (unsigned)(top + k) < SH && (*p & 15) < l + 1) { const uint8_t c = lv(i == 2 ? H_C : H_B, l + 1); p[0] = c; p[1] = c; }
            }
        }
    }
    {   /* the planet, and its ring in two halves */
        const float X = 188.0f, Y = 88.0f + 3.0f * wv(mu.tm * 0.03f), R = 25.0f + 2.0f * mu.env[L_BASS];
        for (i = 0; i < 2; i++) {
            float a;
            if (i) { ell(X, Y, R, R, H_C, 13, 3); for (y = -14; y < 16; y += 7) { const float w = fm_sqrtf(R * R - (float)(y * y)); hsadd((int)(X - w), (int)(X + w), (int)Y + y, -2); hsadd((int)(X - w), (int)(X + w), (int)Y + y + 1, -1); } }
            for (a = i ? 0.0f : 0.5f; a < (i ? 0.5f : 1.0f); a += 0.004f) { const float cx = wv(a + 0.25f), sy = wv(a); int k; for (k = 0; k < 5; k++) { const float r = 38.0f + (float)k * 2.2f; px((int)(X + cx * r), (int)(Y + sy * r * 0.26f + cx * r * 0.22f), lv(H_C, k == 2 ? 5 : 12)); } }
        }
    }
    {   /* now and then, something falls */
        const float q = mu.tm * 0.11f - fm_floorf(mu.tm * 0.11f);
        if (q < 0.09f) { const float t = q / 0.09f, h = (float)(ax_hash((uint32_t)(mu.tm * 0.11f)) % 120u); for (i = 0; i < 16; i++) px((int)(230.0f - t * 170.0f + (float)i * 1.6f), (int)(20.0f + h * 0.4f + t * 60.0f - (float)i * 0.6f), lv(H_GREY, 15 - i)); }
    }
}
static void scene(int w)
{
    switch (w) {
    case W_DUB: scene_dub(); break;
    case W_TECHNO: scene_techno(); break;
    case W_PSY: scene_psy(); break;
    case W_DNB: scene_dnb(); break;
    case W_ELECTRO: scene_electro(); break;
    default: scene_drift(); break;
    }
}
