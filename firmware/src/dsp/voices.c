/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's harder voices (part of axo.c): the 303, the squelch, hard sync, a mouth, and the basses with teeth. All of them
 * make one block of plain sound; mono_run gives it its envelope. Sounds are chosen in BP and LP */
typedef struct { float y[4], hf, ac, dc, lp, tone, fb1, fb2, z; svf_t n1, n2, n3, n4, f1, f2, f3; uint32_t s; float t; int len; uint8_t cnt; } xs_t;
static xs_t xs[4];
/* the wavetable: eight frames of 512, harmonics up to the 120th so a bass stays clean. Every frame is a full, loud spectrum with
 * dips combed out of it, and the frames move the dips. Never a peak: one narrow band that stands out and slides is a wah pedal,
 * and a bass with one quacks */
#define WTN 512
static int16_t wt[8][WTN] EN_POOL, wl_t[2][8][256] EN_POOL;
COLD static void wt_init(void)
{
    int f, h, i;
    for (f = 0; f < 8; f++) {
        float pk = 0.0f, *t = rv_f;              /* (borrows a line of the plate, still silent) */
        for (h = 1; h <= 120; h++) {
            const float H = (float)h, c = fm_sin_turns(fm_sqrtf(H) * (0.55f + 0.16f * (float)f) - (float)(int)(fm_sqrtf(H) * (0.55f + 0.16f * (float)f)));
            float a = fm_exp2f(-0.42f * fm_log2f(H)) * (h < 4 ? 1.0f : 0.35f + 0.65f * c * c) * (1.0f - 0.6f * H / 120.0f), ph = H * H * 0.0033f;
            ph -= (float)(int)ph;
            for (i = 0; i < WTN; i++) t[i] += a * sn((uint32_t)i * (uint32_t)(4294967296ull / WTN) * (uint32_t)h + ((uint32_t)(ph * 65535.0f) << 16));
        }
        for (i = 0; i < WTN; i++) { const float y = fm_fabsf(t[i]); if (y > pk) pk = y; }
        for (i = 0; i < WTN; i++) { wt[f][i] = (int16_t)(t[i] / pk * 30000.0f); t[i] = 0.0f; }
    }
    /* and the one the lines turn on: round, hollow, dull saw, saw, pulse, a mouth, a comb, struck glass. Every partial starts in
     * step in every frame, so between two frames there is a sound and not a hole. Twice: with 40 partials, and 16 for high notes */
    for (f = 0; f < 16; f++) {
        float pk = 0.0f, *t = rv_f;
        for (h = 1; h <= (f & 8 ? 16 : 40); h++) {
            const float H = (float)h, x = H * 0.125f - (float)(int)(H * 0.125f), y = H * 0.21f - (float)(int)(H * 0.21f), q = fm_sin_turns(x), c = fm_sin_turns(y);
            float a = 0.0f;
            switch (f & 7) {
            case 0: a = h == 1 ? 1.0f : h == 2 ? 0.18f : h == 3 ? 0.10f : 0.0f; break;
            case 1: a = h & 1 ? fm_exp2f(-1.45f * fm_log2f(H)) : 0.0f; break;
            case 2: a = fm_exp2f(-1.5f * fm_log2f(H)); break;
            case 3: a = 1.0f / H; break;
            case 4: a = 1.5f * fm_fabsf(q) / H; break;
            case 5: a = (h == 1 ? 0.8f : 0.0f) + 0.9f * fm_expf(-0.30f * (H - 4.0f) * (H - 4.0f)) + 0.45f * fm_expf(-0.12f * (H - 11.0f) * (H - 11.0f)); break;
            case 6: a = (0.15f + 1.2f * c * c) * fm_exp2f(-0.65f * fm_log2f(H)); break;
            default: a = h == 1 ? 1.0f : h == 3 ? 0.45f : h == 7 ? 0.55f : h == 11 ? 0.32f : h == 16 ? 0.22f : 0.0f; break;
            }
            for (i = 0; i < 256; i++) t[i] += a * sn((uint32_t)i * 16777216u * (uint32_t)h);
        }
        for (i = 0; i < 256; i++) { const float y = fm_fabsf(t[i]); if (y > pk) pk = y; }
        for (i = 0; i < 256; i++) { wl_t[f >> 3][f & 7][i] = (int16_t)(t[i] / pk * 30000.0f); t[i] = 0.0f; }
    }
}
static inline float wlr(const int16_t *a, const int16_t *b, uint32_t p, float m)
{
    const uint32_t i = p >> 24, j = (i + 1u) & 255u;
    const float f = (float)(p & 0xFFFFFFu) * (1.0f / 16777216.0f), x = (float)a[i] + (float)(a[j] - a[i]) * f, y = (float)b[i] + (float)(b[j] - b[i]) * f;
    return (x + (y - x) * m) * (1.0f / 30000.0f);
}
static inline float wtr(const int16_t *a, const int16_t *b, uint32_t p, float m)
{
    const uint32_t i = p >> 23, j = (i + 1u) & (WTN - 1u);
    const float f = (float)(p & 0x7FFFFFu) * (1.0f / 8388608.0f), x = (float)a[i] + (float)(a[j] - a[i]) * f, y = (float)b[i] + (float)(b[j] - b[i]) * f;
    return (x + (y - x) * m) * (1.0f / 30000.0f);
}
static inline float hard(float x) { x = CL(x, -1.0f, 1.0f); return 1.5f * (x - x * x * x * 0.33333f); }
static void hard_voice(mono_t *v, const tone_t *t, float hz, float lfo, float *o)
{
    xs_t *s = &xs[v == &bass ? 0 : v == &lead[0] ? 1 : v == &arpv ? 3 : 2];
    const patch_t *p = &t->p;
    int i;
    const uint32_t i1 = (uint32_t)(hz * PH), i2 = (uint32_t)(hz * (1.0f + p->det) * PH);
    const float r1 = 1.0f / (float)(i1 | 1u), r2 = 1.0f / (float)(i2 | 1u);
    if (v->fe > 0.999f && v->at > 0.5f) {        /* a new note */
        s->ac = s->ac * 0.55f + (v->vel > 0.86f ? 0.8f : 0.0f); s->t = 0.0f; s->len = v->gate > 1 ? v->gate : 1;
        s->cnt = (ax_stepn & 31u) == 0u ? 0 : (uint8_t)(s->cnt + 1u);
        if (p->wave == WV_WOB || p->wave == WV_VOWEL) { v->p1 = v->p2 = 0; if (v->a < 0.2f) v->ps = 0; }      /* every hit the same hit */
    }
    switch (p->wave) {
    case WV_WOB: case WV_VOWEL: {
        /* a wub, in two parts. Under it a sine that only holds the note: it drops into it from above, fast, which is the punch,
         * and nothing else ever touches it. Over it two oscillators, in step on the hit and drifting apart after it, crushed,
         * through a steep filter with no resonance, pressed level (what a studio does with multiband compression) and crushed
         * again. The filter says the word: shut, open at once, shut again (w-u-b), once a stab, two or three times a long note.
         * The growl is the same with its phase bent by a sine, and its dips swept */
        const int wob = p->wave == WV_WOB;
        const float len = s->len > 0 ? (float)s->len : 1.0f, st = len / steplen, tm = s->t, hit = fm_expf(-tm * (1.0f / 1000.0f));
        const float n = (st < 7.0f ? 1.0f : 2.0f) + ((ax_sec_bar & 3u) == 3u && st >= 7.0f ? 1.0f : 0.0f), sw_ = len / n;
        float u = tm / sw_, w, fr, bend;
        const uint32_t ia = (uint32_t)(hz * (1.0f + 1.5f * hit * hit * hit) * PH), ib = (uint32_t)(hz * (1.0f + p->det) * (1.0f + 1.5f * hit * hit * hit) * PH), is = (uint32_t)(hz * (1.0f + 2.5f * hit * hit * hit) * PH);
        const int16_t *a, *b;
        svc_t c1, c2, hp = svc(120.0f, 1.4f), nt;
        u -= (float)(int)u; if (tm >= len) u = 1.0f;
        w = u * sw_ * (1.0f / 900.0f);           /* 20 ms to open */
        if (w > 1.0f) { w = CL(1.30f - (u - 900.0f / sw_) * (wob ? 1.50f : 1.36f), 0.0f, 1.0f); w = w * w * (3.0f - 2.0f * w); }
        fr = CL((wob ? 1.0f : 0.5f) + (wob ? 3.0f : 6.0f) * w, 0.0f, 6.99f);
        bend = (wob ? 0.35f : 2.1f) * w * 683565275.0f;
        i = (int)fr; a = wt[i]; b = wt[i + 1]; fr -= (float)i;
        { const float fc = 130.0f * fm_exp2f((wob ? 5.3f : 5.0f) * w + t->cut); c1 = svc(fc, 1.85f); c2 = svc(fc, 1.10f); }
        nt = svc(500.0f * fm_exp2f(2.2f * w), 0.8f);
        for (i = 0; i < B; i++) {
            const uint32_t m = swing(sn(v->ps) * bend);
            float x = hard((wtr(a, b, v->p1 + m, fr) + 0.75f * wtr(a, b, v->p2 + m, fr)) * t->drv), e;
            v->p1 += ia; v->p2 += ib;
            if (!wob) x -= 0.85f * sv_bp(&s->n1, &nt, x);
            x = sv_lp(&s->n2, &c1, x); x = sv_lp(&s->n4, &c2, x);
            x = sv_hp(&s->n3, &hp, x);
            e = fm_fabsf(x); s->lp += (e - s->lp) * (e > s->lp ? 0.02f : 0.0009f);
            x = hard(x * p->fmi / (s->lp + 0.16f)) * (0.10f + 0.90f * (w > 0.45f ? 1.0f : w * 2.2f));
            o[i] = x * p->fmr + p->sub * (1.0f + 0.35f * hit) * sn(v->ps); v->ps += is;
        }
        s->t = tm + (float)B;
    } break;
    case WV_ACID: {      /* a ladder with the loop bent, run twice a sample; accents pile up; the pedal comes after it */
        const float ac = s->ac, fe = v->fe, oct = t->cut + p->env * fe * (0.55f + 0.45f * v->vel) + 1.1f * ac * fe * (1.6f - fe) + lfo * t->lfo_d;
        const float fc = 100.0f * fm_exp2f(CL(oct, 0.2f, 6.6f)), g = fm_tanf(FM_PI * fc * SRI * 0.5f), G = g / (1.0f + g), k = 3.9f * CL(p->res + 0.08f * ac, 0, 1.04f), G2 = G * G, G4 = G2 * G2, dn = 1.0f / (1.0f + k * G4), rr_ = 1.0f / (1.0f + g);
        const float post = p->fmi, sqr = p->fmr - 1.0f;      /* fmr: 1 a saw .. 2 a square */
        for (i = 0; i < B; i++) {
            float x = sawb(v->p1, i1, r1), y = 0; int q;
            if (sqr > 0.02f) x = (x - sqr * sawb(v->p1 + 0x78000000u, i1, r1)) * (1.0f - 0.25f * sqr);
            v->p1 += i1; x *= t->drv;
            for (q = 0; q < 2; q++) {
                const float S = rr_ * (s->y[3] + G * (s->y[2] + G * (s->y[1] + G * s->y[0])));
                float u = sclip((x - k * ((G4 * x + S) * dn - s->hf)) * 0.5f) * 2.0f, e;
                e = (u - s->y[0]) * G; u = e + s->y[0]; s->y[0] = u + e;
                e = (u - s->y[1]) * G; u = e + s->y[1]; s->y[1] = u + e;
                e = (u - s->y[2]) * G; u = e + s->y[2]; s->y[2] = u + e;
                e = (u - s->y[3]) * G; u = e + s->y[3]; s->y[3] = u + e;
                y = u;
            }
            s->hf += (y - s->hf) * 0.010f;                       /* the loop loses its lows */
            y *= 1.0f + 0.45f * k;
            { float d = y - 0.0f; s->dc += (d - s->dc) * 0.014f; d -= 0.5f * s->dc; d = hard(d * post + 0.12f); s->lp += (d - s->lp) * 0.29f; s->tone += (s->lp - s->tone) * 0.0012f; o[i] = (s->lp - s->tone) * 0.8f + 0.25f * sclip(s->dc * 2.0f); }
        }
    } break;
    case WV_NEURO: {     /* a reese through two drives with two notches wandering between them; the sub kept clean */
        const float a = sn(t->lph), b = sn(t->lph * 3u + 0x30000000u);
        const svc_t c1 = svc(420.0f * fm_exp2f(1.3f * a), 0.55f), c2 = svc(1300.0f * fm_exp2f(1.1f * b), 0.5f), c3 = svc(100.0f * fm_exp2f(t->cut + 0.8f * b + p->env * v->fe), 1.0f), ch_ = svc(120.0f, 1.3f);
        const uint32_t i3 = (uint32_t)(hz * (1.0f - p->det * 0.93f) * PH); const float r3 = 1.0f / (float)(i3 | 1u);
        for (i = 0; i < B; i++) {
            float x = (sawb(v->p1, i1, r1) + sawb(v->p2, i2, r2) - sawb(v->p3, i3, r3)) * 0.5f;
            v->p1 += i1; v->p2 += i2; v->p3 += i3;
            x = hard(x * 1.4f); x -= sv_bp(&s->n1, &c1, x); x -= sv_bp(&s->n2, &c2, x);
            x = hard(x * p->drv); x = sv_lp(&s->n3, &c3, x); x = sv_hp(&s->n4, &ch_, x);
            o[i] = x * 0.8f + p->sub * sn(v->ps); v->ps += i1;
        }
    } break;
    case WV_SQL: {       /* the squelch: a sine bent by itself, through two resonant bands that fall fast, then the pedal */
        const float fe = v->fe, fc = 100.0f * fm_exp2f(CL(t->cut + p->env * fe * (0.6f + 0.4f * v->vel) + lfo * t->lfo_d, 0, 6.8f)), fb = p->fmi * 0.16f * 1073741824.0f;
        const svc_t c1 = svc(fc, 0.22f), c2 = svc(fc * 1.35f, 0.40f);
        const uint32_t im = (uint32_t)(hz * p->fmr * PH);
        for (i = 0; i < B; i++) {
            const float md = sn(v->p2 + swing((s->fb1 + s->fb2) * 0.5f * fb)); float x;
            s->fb2 = s->fb1; s->fb1 = md; v->p2 += im;
            x = sn(v->p1 + swing(md * (0.4f + fe) * 5.0e8f)); v->p1 += i1;
            x += 0.35f * sawb(v->p1, i1, r1); x = hard((sv_bp(&s->f1, &c1, x) * 4.5f + sv_bp(&s->f2, &c2, x) * 2.5f) * p->drv);
            o[i] = x * 0.8f;
        }
    } break;
    case WV_SYNC: {      /* hard sync: the follower swept by the envelope, started again by the leader */
        const float ra = 1.02f + p->env * v->fe + 0.5f * (1.0f + lfo) * t->lfo_d + 1.9f * t->mo; const uint32_t is = (uint32_t)(hz * ra * PH); const float rs = 1.0f / (float)(is | 1u);
        const svc_t c = svc(100.0f * fm_exp2f(t->cut + 1.2f * v->fe), 0.8f);
        for (i = 0; i < B; i++) {
            float x = sawb(s->s, is, rs);
            const uint32_t was = v->p1;
            v->p1 += i1; s->s += is;
            if (v->p1 < was) { const float fr = (float)v->p1 * r1; const uint32_t n = (uint32_t)(fr * (float)is); const float jump = ((float)(int32_t)(s->s ^ 0x80000000u) - (float)(int32_t)(n ^ 0x80000000u)) * (1.0f / 2147483648.0f); s->z -= 0.5f * jump * (1.0f - fr) * (1.0f - fr); s->s = n; }
            x += s->z; s->z = 0; x = sv_lps(&s->f1, &c, x * 0.7f);
            o[i] = hard(x * p->drv) * 0.8f;
        }
    } break;
    case WV_MOUTH: {      /* three bands of a mouth over a pulse */
        static const float F[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}};
        static const uint8_t SAY[8] = {0, 3, 4, 2, 1, 0, 4, 2};
        const int a = SAY[(ax_stepn >> 1) & 7u], b = SAY[((ax_stepn >> 1) + 1u) & 7u];
        const float pos = CL(((float)(ax_stepn & 1u) + 1.0f - left_ / steplen) * 0.5f, 0, 1.0f), fs = fm_exp2f(0.7f * (t->mo - 0.5f));      /* (a small head, a big one) */
        const svc_t c1 = svc(fs * (F[a][0] + (F[b][0] - F[a][0]) * pos), 0.18f), c2 = svc(fs * (F[a][1] + (F[b][1] - F[a][1]) * pos), 0.12f), c3 = svc(fs * (F[a][2] + (F[b][2] - F[a][2]) * pos), 0.10f);
        for (i = 0; i < B; i++) {
            float x = sawb(v->p1, i1, r1) + 0.6f * sawb(v->p2, i2, r2), y; v->p1 += i1; v->p2 += i2;
            y = sv_bp(&s->f1, &c1, x) * 1.3f + sv_bp(&s->f2, &c2, x) * 1.5f + sv_bp(&s->f3, &c3, x) * 1.2f;
            o[i] = hard(y * p->drv) * 0.8f + 0.12f * x;
        }
    } break;
    case WV_TABLE: {     /* the table that turns: where it is comes from the bars (mo), and each note pushes it on a little and lets it back */
        const float at_ = CL(t->mo + p->fmi * (v->fe - 0.3f), 0.0f, 1.0f) * 6.99f, ty = p->fmr * t->mo;
        const float fc = 100.0f * fm_exp2f(CL(t->cut + fm_log2f(hz * 0.01f) * 0.35f + p->env * v->fe * (0.4f + 0.6f * v->vel) + lfo * t->lfo_d, 0.0f, 7.2f));
        const int n = (int)at_;
        const int16_t *a = wl_t[hz > 480.0f][n], *b = wl_t[hz > 480.0f][n + 1 > 7 ? 7 : n + 1];
        const float m = at_ - (float)n, lpk = 1.0f - 0.8f * ty, bpk = 1.3f * ty;
        const svc_t c1 = svc(fc, 1.3f), c2 = svc(fc, t->k);
        for (i = 0; i < B; i++) {
            float x = sv_lp(&s->n1, &c1, (wlr(a, b, v->p1, m) + wlr(a, b, v->p2, m)) * 0.8f * t->drv);
            const float v3 = x - s->n2.b, v1 = c2.a1 * s->n2.a + c2.a2 * v3, v2 = s->n2.b + c2.a2 * s->n2.a + c2.a3 * v3;
            v->p1 += i1; v->p2 += i2;
            s->n2.a = sclip((v1 + v1 - s->n2.a) * 0.55f) * 1.818f; s->n2.b = v2 + v2 - s->n2.b;
            o[i] = hard(v2 * lpk + v1 * bpk) * 0.85f;
        }
    } break;
    default: for (i = 0; i < B; i++) o[i] = 0.0f;
    }
    s->hf = fm_flush(s->hf); s->dc = fm_flush(s->dc); s->lp = fm_flush(s->lp); s->tone = fm_flush(s->tone);
    for (i = 0; i < 4; i++) s->y[i] = fm_flush(s->y[i]);
    sv_flush(&s->n1); sv_flush(&s->n2); sv_flush(&s->n3); sv_flush(&s->n4); sv_flush(&s->f1); sv_flush(&s->f2); sv_flush(&s->f3);
}

/* ---- a world's own effects. They are the first to go when the FM-1 is short of time (fxw fades them) */
static float fxw = 1.0f;
static uint32_t xr = 99991u;
static inline uint32_t xrnd(void) { xr = xr * 1664525u + 1013904223u; return xr >> 8; }
static struct { float z[2][6], fb[2]; uint32_t ph; } phs;
static void fx_phaser(float *l, float *r, float rate, float wet)      /* dub: six slow all-passes on the chords, at half rate */
{
    int i, k, e;
    const float g0 = 1.0f - 0.28f * wet;
    phs.ph += (uint32_t)(rate * PH) * B;
    for (e = 0; e < 2; e++) {
        float *x = e ? r : l;
        const float g = fm_tanf(FM_PI * 520.0f * fm_exp2f(1.9f + 1.9f * sn(phs.ph + (e ? 0x38000000u : 0u))) * SRI), a = (g - 1.0f) / (g + 1.0f);
        float *z = phs.z[e], fb = phs.fb[e];
        for (i = 0; i < B; i += 2) {
            float y = (x[i] + x[i + 1]) * 0.5f + 0.55f * fb;
            for (k = 0; k < 6; k++) { const float o = a * y + z[k]; z[k] = y - a * o; y = o; }
            x[i] = (x[i] + (fb + y) * 0.5f * wet) * g0; x[i + 1] = (x[i + 1] + y * wet) * g0; fb = y;
        }
        phs.fb[e] = fm_flush(fb); for (k = 0; k < 6; k++) z[k] = fm_flush(z[k]);
    }
}
#define SPN 1000
static float sp_b[SPN] EN_POOL, sp_z[24][2]; static int sp_w; static float sp_lp, sp_hp, sp_p;
static void fx_spring(float amt)                 /* half rate; stretched all-passes in a loop: the drip */
{
    int i, k;
    for (i = 0; i < B; i += 2) {
        float x = (vs[i] + vs[i + 1]) * 0.5f, y; const float back = sp_b[sp_w];
        sp_hp += (x - sp_hp) * 0.05f; x = x - sp_hp + back * 0.62f;
        for (k = 0; k < 24; k++) { const float o = 0.62f * x + sp_z[k][0]; sp_z[k][0] = sp_z[k][1]; sp_z[k][1] = x - 0.62f * o; x = o; }
        sp_lp += (x - sp_lp) * 0.55f; sp_b[sp_w] = sp_lp; if (++sp_w >= SPN) sp_w = 0;
        y = back * amt; bl[i] += (sp_p + y) * 0.5f; br[i] += (sp_p + y) * 0.45f; bl[i + 1] += y; br[i + 1] += y * 0.9f; sp_p = y;
    }
    for (k = 0; k < 24; k++) { sp_z[k][0] = fm_flush(sp_z[k][0]); sp_z[k][1] = fm_flush(sp_z[k][1]); }
}
static int16_t sh_b[2048] EN_POOL; static uint32_t sh_w; static float sh_r, sh_h;
static void fx_shimmer(float amt)                /* the plate's tail an octave up, back into the plate */
{
    int i;
    for (i = 0; i < B; i += 2) {
        const float x = (rv.ol + rv.or_) * 0.5f; float y = 0; int e;
        sh_b[sh_w & 2047u] = (int16_t)(CL(x, -1.6f, 1.6f) * 20000.0f);
        for (e = 0; e < 2; e++) { float p = sh_r + (float)e * 1024.0f; int n; float w; if (p >= 2048.0f) p -= 2048.0f; w = p * (1.0f / 1024.0f); w = w > 1.0f ? 2.0f - w : w; n = (int)p; y += w * (float)sh_b[(sh_w - (uint32_t)(2047 - n)) & 2047u]; }
        sh_r += 1.0f; if (sh_r >= 2048.0f) sh_r -= 2048.0f; sh_w++;
        sh_h += (y * (1.0f / 20000.0f) - sh_h) * 0.5f; vs[i] += sh_h * amt; vs[i + 1] += sh_h * amt;
    }
}
static struct { float p, s, e, de, pan; } gr[6];
static void fx_grains(float amt)                 /* six short windows on the echo's tape */
{
    int i, k;
    for (k = 0; k < 4; k++) {
        if (gr[k].e >= 1.0f || gr[k].de == 0.0f) { gr[k].e = 0; gr[k].de = 1.0f / (2200.0f + 2600.0f * (float)(xrnd() & 255u) / 255.0f); gr[k].p = (float)((ec.w + EN_ - 3000 - (int)(xrnd() % 15000u)) % EN_); gr[k].s = (xrnd() & 3u) == 0 ? 2.0f : (xrnd() & 1u) ? 1.0f : 0.5f; gr[k].pan = (float)(xrnd() & 255u) / 255.0f; }
        for (i = 0; i < B; i += 2) {
            const int n = (int)gr[k].p, m = n + 1 >= EN_ ? 0 : n + 1; const float f = gr[k].p - (float)n, w = 4.0f * gr[k].e * (1.0f - gr[k].e), y = ((float)e_l[n] + ((float)e_l[m] - (float)e_l[n]) * f) * w * amt * (1.0f / 20000.0f);
            gr[k].p += gr[k].s; if (gr[k].p >= (float)EN_) gr[k].p -= (float)EN_; gr[k].e += gr[k].de; if (gr[k].e > 1.0f) gr[k].e = 1.0f;
            bl[i] += y * (1.0f - gr[k].pan); bl[i + 1] += y * (1.0f - gr[k].pan); br[i] += y * gr[k].pan; br[i + 1] += y * gr[k].pan; vs[i] += y * 0.3f;
        }
    }
}
/* techno: the rumble. Not an echo (a loop rings at its own pitch, whatever the tune's key is): a low note of the kick's own,
 * struck again on each sixteenth the kick leaves empty, swelling towards the next one, roughened by slow noise */
static struct { uint32_t ph; float t, n, nz, lp, z; svf_t f; uint8_t on; } rm;
static void rumble_hit(void) { rm.t = 0.0f; rm.on = 1; rm.ph = 0; }
static void fx_rumble(float amt)
{
    static const float LV[4] = {0.0f, 0.78f, 0.86f, 1.0f};
    int i, k;
    const svc_t c = svc(170.0f * 4.0f, 0.9f);
    const uint32_t inc = (uint32_t)(key_low * 4.0f * PH);
    const float give = 1.0f - 0.55f * CL(bass.a, 0.0f, 1.0f) * lay_g[L_BASS];
    if (!rm.on) return;
    for (i = 0; i < B; i += 4) {
        const float q = rm.t / steplen; const int s16 = (int)q; const float in = (q - (float)s16) * steplen;
        float e = s16 > 0 && s16 < 4 ? LV[s16] * CL(in * (1.0f / 420.0f), 0.0f, 1.0f) * fm_expf(-in * (1.0f / 3400.0f)) : 0.0f, y;
        rm.n += ((float)(int32_t)(xrnd() << 8) * (1.0f / 2147483648.0f) - rm.n) * 0.030f; rm.nz += (rm.n - rm.nz) * 0.030f;
        rm.lp += (e - rm.lp) * 0.05f;
        y = sn(rm.ph + swing(rm.nz * 1.3e9f)) + 5.0f * rm.nz; rm.ph += inc;
        y = hard(y * 1.5f * (0.35f + 0.65f * rm.lp)) * rm.lp;
        y = sv_lp(&rm.f, &c, y) * amt * give;
        for (k = 0; k < 4; k++) { const float x = rm.z + (y - rm.z) * (float)(k + 1) * 0.25f; dl[i + k] += x; dr[i + k] += x; }
        rm.z = y; rm.t += 4.0f;
    }
    if (rm.t > steplen * 5.0f && rm.lp < 0.001f) rm.on = 0;
    rm.n = fm_flush(rm.n); rm.nz = fm_flush(rm.nz); rm.lp = fm_flush(rm.lp); sv_flush(&rm.f);
}
