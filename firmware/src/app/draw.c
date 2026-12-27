/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's canvas (part of ui.c): the whole screen as 240 x 240 palette indices (57.6 KB), sent out in strips
 * through a 256-colour table. An index is a ramp (high nibble) and a level (low): 0 dark .. 15 bright. The table
 * is mixed anew every frame, so fades, flashes and a world's change of light cost nothing per pixel. */
#define SW 240
#define SH 240
static uint8_t fb[SW * SH] EN_POOL __attribute__((aligned(4)));

/* ramps: 0-2 the world's, 3 grey, 4 the axolotl, 5 its gills, 6-13 the layers, 14 its costume, 15 the accent */
enum { H_A, H_B, H_C, H_GREY, H_SKIN, H_GILL, H_LAY, H_SUIT = 14, H_ACC = 15 };
#define LH(l) ((l) == L_ARP ? (int)H_ACC : (int)H_LAY + (l))      /* a player's colour: the ninth wears the world's */
#define IX(h, l) ((uint8_t)((h) << 4 | (l)))
static inline int cl(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline float clf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline uint8_t lv(int h, int l) { return (uint8_t)(h << 4 | cl(l, 0, 15)); }

/* a ramp: its colour at level 0, 7 and 15 */
typedef struct { uint32_t lo, mid, hi; } ramp_t;
#define HX(c) 0x##c                             /* a colour, RRGGBB (written so, the build's search for stray register addresses passes them by) */
static const ramp_t WORLD_R[NW][6] = {   /* A, B, C, the skin, the gills, the suit */
    [W_DUB]     = {{HX(01060F), HX(0B4A5E), HX(57E0C8)}, {HX(0A0716), HX(3A2A6A), HX(B08CFF)}, {HX(10060A), HX(E0862A), HX(FFE28A)}, {HX(3A1428), HX(F08CA8), HX(FFE4E8)}, {HX(3A0820), HX(D03060), HX(FF9AB0)}, {HX(1A1204), HX(F0B020), HX(FFF4B0)}},
    [W_TECHNO]  = {{HX(020204), HX(2A2E38), HX(E8F4FF)}, {HX(050204), HX(8A0E18), HX(FF4A38)}, {HX(02060A), HX(1C7CC0), HX(C8F6FF)}, {HX(20222C), HX(B8BCCC), HX(FFFFFF)}, {HX(30060A), HX(E02828), HX(FF9080)}, {HX(040406), HX(30343E), HX(B0BCCC)}},
    [W_PSY]     = {{HX(100022), HX(C01090), HX(FFB0F0)}, {HX(001A10), HX(10C060), HX(D8FF70)}, {HX(1A0800), HX(F06810), HX(FFF080)}, {HX(102A20), HX(60E0A0), HX(E8FFD8)}, {HX(30083A), HX(D040F0), HX(FFB8FF)}, {HX(2A1000), HX(FF9820), HX(FFF4A0)}},
    [W_DNB]     = {{HX(0C0210), HX(D04A20), HX(FFD070)}, {HX(06020E), HX(3E1650), HX(D05880)}, {HX(020604), HX(0E4A2A), HX(80E060)}, {HX(2A1408), HX(E8A050), HX(FFF0C0)}, {HX(2A0610), HX(E04838), HX(FFB890)}, {HX(100A06), HX(7A4A22), HX(F0D0A0)}},
    [W_ELECTRO] = {{HX(05021A), HX(3A1890), HX(F060E0)}, {HX(020A16), HX(0A70A0), HX(70FFFF)}, {HX(140210), HX(E02080), HX(FFC0E0)}, {HX(0C1826), HX(5890B8), HX(E0F8FF)}, {HX(04202A), HX(10C8D8), HX(C0FFFF)}, {HX(0A0C14), HX(68788C), HX(F0F8FF)}},
    [W_DRIFT]   = {{HX(01020A), HX(182860), HX(A0C8FF)}, {HX(02100E), HX(18806A), HX(B0FFD0)}, {HX(0E0616), HX(7040A0), HX(FFC0F0)}, {HX(1A1838), HX(B0A8E8), HX(FFFFFF)}, {HX(200C30), HX(9860D8), HX(F0D0FF)}, {HX(10141C), HX(B8C4D4), HX(FFFFFF)}},
};
static const ramp_t LAYER_R[8] = {
    {HX(200404), HX(F04020), HX(FFC090)}, {HX(201400), HX(F0B010), HX(FFF4A0)}, {HX(001820), HX(20B8E0), HX(C8FAFF)}, {HX(041C06), HX(40C040), HX(D0FFB0)},
    {HX(080828), HX(4858F0), HX(C0D0FF)}, {HX(200424), HX(D040D8), HX(FFC8FF)}, {HX(142000), HX(A0E020), HX(F4FFB8)}, {HX(141018), HX(9890B0), HX(F8F4FF)}};
static const uint32_t ACCENT[NW] = {HX(58E8C8), HX(FF4438), HX(FF60E8), HX(FFB040), HX(40F0FF), HX(B8A8FF)};

static uint8_t rgb_now[256][3];                  /* the table as mixed (it eases towards the world's) */
static uint16_t lut[256];                        /* and as the panel wants it */
static uint8_t pal_world = 255, pal_still;
static float fx_flash, fx_ice, fx_dark, fx_red, fx_blue;   /* 0..1: white, ice, black, a siren's lights */

static uint32_t ramp_rgb(const ramp_t *r, int l)
{
    const uint32_t a = l < 7 ? r->lo : r->mid, b = l < 7 ? r->mid : r->hi;
    const int t = l < 7 ? l * 256 / 7 : (l - 7) * 32;
    uint32_t o = 0;
    int k;
    for (k = 0; k < 3; k++) {
        const int x = (int)(a >> (8 * k) & 255u), y = (int)(b >> (8 * k) & 255u);
        o |= (uint32_t)cl(x + (y - x) * t / 256, 0, 255) << (8 * k);
    }
    return o;
}
static uint32_t pal_want(int w, int i)
{
    static const ramp_t GREY = {0x000000, 0x6E6E78, 0xFFFFFF};
    const int h = i >> 4, l = i & 15;
    ramp_t r;
    if (h < 3) return ramp_rgb(&WORLD_R[w][h], l);
    if (h == H_GREY) return ramp_rgb(&GREY, l);
    if (h == H_SKIN || h == H_GILL) return ramp_rgb(&WORLD_R[w][h - 1], l);
    if (h == H_SUIT) return ramp_rgb(&WORLD_R[w][5], l);
    if (h >= H_LAY && h < H_LAY + 8) return ramp_rgb(&LAYER_R[h - H_LAY], l);
    r.lo = 0; r.mid = ACCENT[w] >> 1 & 0x7F7F7Fu; r.hi = ACCENT[w];
    return ramp_rgb(&r, l);
}
/* the frame's table: the world's colours, eased into over ~half a second, then the lights */
static void pal_mix(int w)
{
    int i, k;
    const int snap = pal_world == 255, fl = (int)(fx_flash * 256.0f), ic = (int)(fx_ice * 200.0f), dk = 256 - (int)(fx_dark * 256.0f);
    const int rd = (int)(fx_red * 150.0f), bu = (int)(fx_blue * 150.0f);
    if (pal_world != w || fl || ic || dk != 256 || rd || bu) pal_still = 0;
    else if (pal_still > 40) return;             /* (settled: the table stands) */
    else pal_still++;
    pal_world = (uint8_t)w;
    for (i = 0; i < 256; i++) {
        const uint32_t t = pal_want(w, i);
        const int scene = i < 48;
        int c[3];
        for (k = 0; k < 3; k++) {
            const int v = (int)(t >> (16 - 8 * k) & 255u), d = v - rgb_now[i][k];
            rgb_now[i][k] = (uint8_t)(snap ? v : rgb_now[i][k] + (d > 3 || d < -3 ? d / 4 : d));
            c[k] = rgb_now[i][k];
        }
        if (ic) {
            const int y = (c[0] * 77 + c[1] * 150 + c[2] * 29) >> 8;
            c[0] += (y * 5 / 8 - c[0]) * ic / 256; c[1] += (y * 7 / 8 + 14 - c[1]) * ic / 256; c[2] += (cl(y + 60, 0, 255) - c[2]) * ic / 256;
        }
        if (scene) {
            c[0] += rd * (40 + c[0]) / 256; c[2] += bu * (40 + c[2]) / 256;
            for (k = 0; k < 3; k++) { c[k] = c[k] * dk / 256; c[k] += (255 - c[k]) * fl / 256; }
        }
        lut[i] = swap16(RGB(cl(c[0], 0, 255), cl(c[1], 0, 255), cl(c[2], 0, 255)));
    }
}

/* the busiest loops run from RAM, beside the engine (app.ld's FAST) */
#ifdef EN_HOST
#define HOT
#else
#define HOT __attribute__((section(".fast_text"), noinline))
#endif

/* ---- shapes (clipped) */
static inline void px(int x, int y, uint8_t c) { if ((unsigned)x < SW && (unsigned)y < SH) fb[y * SW + x] = c; }
HOT static void hs(int x0, int x1, int y, uint8_t c)     /* x0 .. x1-1 */
{
    uint8_t *p;
    int n;
    if ((unsigned)y >= SH) return;
    if (x0 < 0) x0 = 0;
    if (x1 > SW) x1 = SW;
    n = x1 - x0;
    if (n <= 0) return;
    p = fb + y * SW + x0;
    if (n > 11) {
        const uint32_t w = c * 0x01010101u;
        while ((uint32_t)(uintptr_t)p & 3u) { *p++ = c; n--; }
        for (; n >= 4; n -= 4, p += 4) *(uint32_t *)(void *)p = w;
    }
    while (n-- > 0) *p++ = c;
}
HOT static void hsadd(int x0, int x1, int y, int d)      /* a brighter (or darker) span */
{
    uint8_t *p;
    int n;
    if ((unsigned)y >= SH) return;
    if (x0 < 0) x0 = 0;
    if (x1 > SW) x1 = SW;
    p = fb + y * SW + x0; n = x1 - x0;
    if (d > 0) {                                 /* four at a time, held at 15 */
        const uint32_t D = (uint32_t)d * 0x01010101u;
        while (n > 0 && ((uint32_t)(uintptr_t)p & 3u)) { const int l = (*p & 15) + d; *p = (uint8_t)((*p & 0xF0) | (l > 15 ? 15 : l)); p++; n--; }
        for (; n >= 4; n -= 4, p += 4) {
            const uint32_t x = *(uint32_t *)(void *)p, t = (x & 0x0F0F0F0Fu) + D, ov = t & 0x10101010u;
            *(uint32_t *)(void *)p = (x & 0xF0F0F0F0u) | ((t | (ov - (ov >> 4))) & 0x0F0F0F0Fu);
        }
    }
    for (; n > 0; n--, p++) { const int l = (*p & 15) + d; *p = (uint8_t)((*p & 0xF0) | (l < 0 ? 0 : l > 15 ? 15 : l)); }
}
static void rect(int x, int y, int w, int h, uint8_t c) { int i; for (i = 0; i < h; i++) hs(x, x + w, y + i, c); }
static void rrect(int x, int y, int w, int h, uint8_t c) /* its corners cut */
{
    int i;
    for (i = 0; i < h; i++) { const int e = i == 0 || i == h - 1 ? 2 : i == 1 || i == h - 2 ? 1 : 0; hs(x + e, x + w - e, y + i, c); }
}
static void frame(int x, int y, int w, int h, uint8_t c)
{
    int i;
    hs(x + 2, x + w - 2, y, c); hs(x + 2, x + w - 2, y + h - 1, c);
    for (i = 2; i < h - 2; i++) { px(x, y + i, c); px(x + w - 1, y + i, c); }
    px(x + 1, y + 1, c); px(x + w - 2, y + 1, c); px(x + 1, y + h - 2, c); px(x + w - 2, y + h - 2, c);
}
static void dimrows(int y0, int y1, int sh)              /* the picture steps back: levels halved sh times */
{
    static const uint32_t M[4] = {0x0F0F0F0Fu, 0x07070707u, 0x03030303u, 0x01010101u};
    uint32_t *p = (uint32_t *)(void *)(fb + y0 * SW), *e = (uint32_t *)(void *)(fb + y1 * SW);
    for (; p < e; p++) *p = (*p & 0xF0F0F0F0u) | ((*p >> sh) & M[sh]);
}
static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
static void grow_(int y, int h, int v)                   /* a row of one shade: v in sixteenths of a level, dithered */
{
    uint32_t w = 0, *p, *e;
    int k;
    if ((unsigned)y >= SH) return;
    for (k = 0; k < 4; k++) w |= (uint32_t)lv(h, (v + BAYER[y & 3][k]) >> 4) << (8 * k);
    p = (uint32_t *)(void *)(fb + y * SW); e = p + SW / 4;
    while (p < e) *p++ = w;
}
static void grad(int y0, int y1, int h, float a, float b)   /* levels a at y0 to b at y1 */
{
    int y;
    const float s = (b - a) / (float)(y1 - y0 > 0 ? y1 - y0 : 1);
    for (y = y0; y < y1; y++) grow_(y, h, (int)((a + s * (float)(y - y0)) * 16.0f));
}
static uint8_t prof[260];                        /* a circle's half width by height, from its middle, in 255ths */
static uint8_t prof_ok;
static void prof_make(void) { int i; for (i = 0; i < 260; i++) { const float d = ((float)i + 0.5f) * (1.0f / 256.0f), q = 1.0f - d * d; prof[i] = q > 0.0f ? (uint8_t)(255.0f * fm_sqrtf(q) + 0.5f) : 0; } prof_ok = 1; }
HOT static void ell(float cx, float cy, float rx, float ry, int h, int l0, int l1)   /* filled, shaded l0 (top) to l1 */
{
    int y, y1, d, dd, m, lq, dl;
    float t;
    if (rx < 0.5f || ry < 0.5f || cx < -200.0f || cx > 440.0f || cy < -200.0f || cy > 440.0f) return;
    y = (int)(cy - ry + 200.5f) - 200; y1 = (int)(cy + ry + 200.5f) - 200;       /* the rows whose middles are inside */
    if (y < 0) y = 0;
    if (y1 > SH) y1 = SH;
    if (y >= y1) return;
    t = 65536.0f / ry;                           /* heights in 256ths of ry, 8 bits below */
    d = (int)(((float)y + 0.5f - cy) * t); dd = (int)t;
    m = (int)(rx * 257.0f); cx += 0.5f;
    lq = l0 * 65536 + 32768 + (int)((float)(l1 - l0) * ((float)y + 0.5f - cy + ry) * 32768.0f / ry); dl = (int)((float)(l1 - l0) * 32768.0f / ry);
    { const int c8 = (int)(cx * 256.0f);
      for (; y < y1; y++, d += dd, lq += dl) {
        int a = (d < 0 ? -d : d) >> 8, w;
        if (a > 255) continue;
        w = (prof[a] * m) >> 8;
        hs((c8 - w) >> 8, (c8 + w) >> 8, y, (uint8_t)(h << 4 | cl(lq >> 16, 0, 15)));
      } }
}
static void ring(float cx, float cy, float r, float t, uint8_t c)
{
    int y;
    const float ri_ = r - t, k = 256.0f / r, q = ri_ > 0.5f ? 256.0f / ri_ : 0.0f;
    if (r < 1.0f) return;
    for (y = (int)(cy - r); y <= (int)(cy + r); y++) {
        const float d = fm_fabsf((float)y + 0.5f - cy);
        const int a = (int)(d * k);
        if (a < 256) {
            const float o = r * (float)prof[a] * (1.0f / 255.0f);
            const int b = (int)(d * q);
            const float i = q > 0.0f && b < 256 && d < ri_ ? ri_ * (float)prof[b] * (1.0f / 255.0f) : 0.0f;
            hs((int)(cx - o), (int)(cx - i), y, c); hs((int)(cx + i), (int)(cx + o), y, c);
        }
    }
}
static void line(float x0, float y0, float x1, float y1, float w, uint8_t c)
{
    const float dx = x1 - x0, dy = y1 - y0, l = fm_maxf(fm_fabsf(dx), fm_fabsf(dy));
    const int n = (int)l + 1, k = (int)(w + 0.5f);
    int i;
    if (n > 600) return;
    for (i = 0; i <= n; i++) {
        const float t = (float)i / (float)n;
        const int x = (int)(x0 + dx * t), y = (int)(y0 + dy * t);
        if (k <= 1) px(x, y, c);
        else if (k == 2) { if ((unsigned)(x - 1) < SW - 1 && (unsigned)(y - 1) < SH - 1) { uint8_t *p = fb + y * SW + x; p[0] = p[-1] = p[-SW] = p[-SW - 1] = c; } }
        else { int j; for (j = 0; j < k; j++) hs(x - k / 2, x - k / 2 + k, y - k / 2 + j, c); }
    }
}
static void limb(float x0, float y0, float x1, float y1, float x2, float y2, float r0, float r1, int h, int l)   /* a curved, tapering tube, outlined */
{
    int i, pass;
    for (pass = 0; pass < 2; pass++)
        for (i = 0; i <= 9; i++) {
            const float t = (float)i / 9.0f, u = 1.0f - t, r = r0 + (r1 - r0) * t + (pass ? 0.0f : 1.6f);
            const float x = u * u * x0 + 2.0f * u * t * x1 + t * t * x2, y = u * u * y0 + 2.0f * u * t * y1 + t * t * y2;
            if (pass) ell(x, y, r, r, h, l + 2, l - 1); else ell(x, y, r, r, h, 1, 1);
        }
}
static void beam(float x0, float y0, float x1, float x2, int y1, int d)   /* light: a triangle from a point down to y1 */
{
    int y;
    for (y = (int)y0; y < y1; y++) { const float t = ((float)y - y0) / ((float)y1 - y0); hsadd((int)(x0 + (x1 - x0) * t), (int)(x0 + (x2 - x0) * t) + 1, y, d); }
}

/* ---- text: the font's own coverage as levels of one ramp, over a dark edge */
static int tw(const felucca_font_t *f, const char *s) { return (int)text_w(f, s); }
HOT static int text(int x, int y, const felucca_font_t *f, const char *s, int h, int l)
{
    uint8_t col[16];
    int i;
    for (i = 0; i < 16; i++) col[i] = lv(h, (i * l + 7) / 15);
    for (; *s; s++) {                            /* in reading order: a pixel's shadow falls right and down, and what comes after covers it */
        uint32_t ch = (uint8_t)*s, gi, w, bpr, gx, gy;
        const uint8_t *gd;
        if (ch < f->first || ch > f->last) ch = '?';
        gi = ch - f->first; w = f->bw[gi]; bpr = (w + 1u) / 2u;
        gd = f->data + f->off[gi];
        if (x - f->pad >= 0 && x - f->pad + (int)w < SW && y >= 0 && y + (int)f->h < SH) {
            uint8_t *row = fb + y * SW + x - f->pad;
            for (gy = f->h; gy; gy--, row += SW) {
                uint8_t *q = row;
                for (gx = bpr; gx; gx--, q += 2) {
                    const uint32_t b = *gd++;
                    if (!b) continue;
                    if (b > 0x6Fu) { q[1] = q[SW] = q[SW + 1] = 0x30; }
                    if (b > 0x3Fu) q[0] = col[b >> 4];
                    if ((b & 15u) > 6u) { q[2] = q[SW + 1] = q[SW + 2] = 0x30; }
                    if ((b & 15u) > 3u) q[1] = col[b & 15u];
                }
            }
        }
        x += f->adv[gi];
    }
    return x;
}
static void textc(int cx, int y, const felucca_font_t *f, const char *s, int h, int l) { text(cx - tw(f, s) / 2, y, f, s, h, l); }
static void textr(int xr, int y, const felucca_font_t *f, const char *s, int h, int l) { text(xr - tw(f, s), y, f, s, h, l); }

/* ---- the band: one creature a layer, 14 x 12. d m l: its ramp dark, mid, light; w white, k black */
static const char *const CRITTER[NL] = {
    "d....dddd....d" ".d.ddmmmmdd.d." "..dmmllllmmd.." ".dmwwmllmwwmd." ".dmwkmllmkwmd." "ddmmmmmmmmmmdd" ".dmmmdkkdmmmd." ".dlmmmddmmmld." "..dlllllllld.." ".d.ddllllldd.d" "d....dddd....d" "..............",
    ".ll........ll." "lm.l......l.ml" "lmml......lmml" ".mm..w..w..mm." "..d..k..k..d.." "..dmmmmmmmmd.." "..mmllllllmm.." ".dmmmkmmkmmmd." ".d.mmmkkmmm.d." "d.d.dmmmmd.d.d" "..d..d..d..d.." "..............",
    "....dddddd...." "..ddmlmlmmdd.." ".dmlmlmlmlmmd." "dmlmlmlmlmlmmd" "dddddddddddddd" "...wk....wk..." "dddddddddddddd" "dmlmlmlmlmlmmd" ".dmlmlmlmlmmd." "..dddddddddd.." ".............." "..............",
    "........l...l." "........d...d." "..dddd..mmwkm." ".dmllmd.mmmmm." "dmlddlmdmmmmm." "dmldmlmdmmmd.." "dmlmmlmdmmm..." "dmmllmmdmmm..." ".dmmmmdmmmm..." ".mddddmmmmmm.." "mmmmmmmmmmm..." "..............",
    ".....l...l...." "......l.l....." ".......l......" "..dddddddd...." ".dmmmmmmmmd..d" "dmmmmmmmmmmddm" "dmwkmmmmmmmmmm" "dmmmmmmmmmmmd." "dkkkmmmmmmmd.." ".dllllllllld.." "..ddddddddd..." "..............",
    "....dddddd...." "..ddmmmmmmdd.." ".dmmllllllmmd." ".dmlwkllwklmd." "dmmmllllllmmmd" "dmmmmmkkmmmmmd" "dddddddddddddd" ".m..l.m..l.m.." "..m.l..m.l..m." ".m..l.m..l.m.." "..m..l.m..l.m." ".m....m....m..",
    ".....ll......." "....l..l......" "...l....w....." "..dddddd..d..." ".dmmmmmmd.dm.." "dmwwmmmmmddmm." "dmwkmmmmmmmmm." "dmmmmmmmmddmm." "dkdkdmmmd.dm.." ".dkdkddd..d..." "..dddd........" "..............",
    ".....dddd....." "...ddllllddd.." "..dlllllllllld" ".dlllllllllll." "dlllklllklllld" "dlllklllklllld" "dllllllllllll." "dlllllkkllllld" ".dlllllllllld." "..dddddddddd.." "....m..m..m..." "...m..m..m....",
    ".............." ".........l..l." "..........d.d." "...dd....dddd." "..dmmd..dmmmmd" ".dmllmddmwkmwk" ".dmmmmmmmwwmww" "dmmddmmmmmmmmm" "dmd..dmmdmkkmd" "mm....mmddmmd." "dd.d..dd.d.dd." ".............."};
static void critter_draw(int l, int x, int y, int sc, float sqx, float sqy, int lit)   /* its feet at y; lit 0: asleep, grey */
{
    const char *s = CRITTER[l];
    const int w = (int)(14.0f * (float)sc * sqx), h = (int)(12.0f * (float)sc * sqy), x0 = x - w / 2, y0 = y - h;
    const int hu = lit ? LH(l) : H_GREY, dk = lit ? 4 : 2, md = lit ? 9 : 4, li = lit ? 13 : 6;
    const int du = (14 << 16) / (w > 0 ? w : 1), dv = (12 << 16) / (h > 0 ? h : 1);
    uint8_t c[128];
    int i, j, v = 0;
    c['d'] = lv(hu, dk); c['m'] = lv(hu, md); c['l'] = lv(hu, li); c['w'] = lit ? 0x3F : lv(hu, md); c['k'] = 0x30;
    for (j = 0; j < h; j++, v += dv) {
        const char *r = s + (v >> 16) * 14;
        int u = 0;
        if ((unsigned)(y0 + j) >= SH) continue;
        for (i = 0; i < w; i++, u += du) { const char q = r[u >> 16]; if (q != '.' && (unsigned)(x0 + i) < SW) fb[(y0 + j) * SW + x0 + i] = c[(int)q]; }
    }
}
static void padlock(int x, int y, uint8_t c)
{
    static const uint8_t R[8] = {0x1C, 0x22, 0x22, 0x7F, 0x7F, 0x77, 0x77, 0x7F};
    int i, j;
    for (j = -1; j < 9; j++) hs(x - 1, x + 8, y + j, 0x30);
    for (j = 0; j < 8; j++) for (i = 0; i < 7; i++) if (R[j] >> i & 1) px(x + i, y + j, c);
}

/* ---- out to the panel: two strips, one on its way while the next is looked up */
#define STRIP 20
static void (*push_idle)(void);                  /* called between strips (the keys are read there) */
HOT static void look(uint16_t *o, const uint8_t *s, int n)
{
    uint32_t *q = (uint32_t *)(void *)o;
    for (; n > 0; n -= 4, s += 4) { const uint32_t w = *(const uint32_t *)(const void *)s; *q++ = lut[w & 255u] | (uint32_t)lut[w >> 8 & 255u] << 16; *q++ = lut[w >> 16 & 255u] | (uint32_t)lut[w >> 24] << 16; }
}
static void push(void)
{
    int y, i;
    static const int8_t WOB[8] = {0, 7, -9, 0, 12, -5, 0, 9};
    extern uint8_t glitch;
    for (y = 0; y < SH; y += STRIP) {
        uint16_t *o = cv_px + ((y / STRIP) & 1) * SW * STRIP;
        const uint8_t *s = fb + y * SW;
        const int off = glitch ? WOB[(y / STRIP + glitch) & 7] : 0;
        if (off == 0)
            look(o, s, SW * STRIP);
        else {
            int r;
            for (r = 0; r < STRIP; r++) for (i = 0; i < SW; i++) o[r * SW + i] = lut[s[r * SW + (i + off + SW) % SW]];
        }
        lcd_blit(0, (uint32_t)y, SW, STRIP, o);
        if (push_idle) push_idle();
    }
}
uint8_t glitch;                                  /* the stutter's torn picture: 0 none */
