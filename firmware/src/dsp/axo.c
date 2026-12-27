/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's sound: the sampler, the kick, the voices, the echo, the plate, the master, and the clock that
 * plays compose.c's tunes. See axo.h. The hot path runs from RAM (app.ld: FAST), COLD code from flash. */
#include "axo.h"
#include "fastmath.h"
#if defined(EN_HOST)
#define COLD
#define EN_POOL
#define BARRIER() (void)0
#else
#define COLD __attribute__((section(".text.axo_cold"), noinline, minsize))
#define EN_POOL __attribute__((section(".pool")))
#define BARRIER() __asm__ volatile("" ::: "memory")
#endif
void *memset(void *, int, unsigned);
void *memcpy(void *, const void *, unsigned);
#include "drums.h"
#include "compose.c"

#define B 32                                     /* the control block */
#define SRI (1.0f / EN_SR)
#define PH (4294967296.0f / EN_SR)               /* Hz to a 32-bit phase step */
#define CL(x, a, b) ((x) < (a) ? (a) : (x) > (b) ? (b) : (x))

/* ---- state for the screen */
volatile uint8_t en_load, ax_playing, ax_world_now, ax_world_next, ax_sec, ax_sec_next, ax_recording, ax_chord_n, ax_beat, ax_chord_root, ax_filling, ax_mut_kind, ax_chord[4], ax_note_now[2];
volatile uint8_t ax_row, ax_rows, ax_chord_at;
volatile int8_t ax_prog[4];
volatile uint16_t ax_seed_now, ax_locks, ax_forced_on, ax_forced_off, ax_audible, ax_arp_at;
volatile uint8_t ax_arp_rate;
volatile float ax_move[2][2];
volatile uint32_t ax_stepn, ax_bar, ax_sec_bar, ax_sec_bars, ax_mut_n, ax_hits[NL], ax_scope_w;
volatile int8_t ax_mut_layer;
volatile float ax_glow[NL], ax_bpm, ax_duck, ax_rise, ax_energy, ax_level;
float ax_scope[256];
genome_t ax_g;

/* ---- parameters and commands */
static uint8_t par[NP];
static float pf[NP];                             /* the 0..100 ones as -1..1 around 50 */
enum { C_SET, C_PLAY, C_WORLD, C_REROLL, C_MUT, C_FORCE, C_AUTO, C_LOCK, C_GOTO, C_FX, C_NOTE, C_REC, C_STEP, C_FILT, C_GENOME, C_VISIT };
#define QN 256u
static uint32_t cq[QN];
static volatile uint32_t cq_w, cq_r;
static void post(uint32_t c, uint32_t a, uint32_t b)
{
    if (cq_w - cq_r >= QN) return;
    cq[cq_w % QN] = c << 24 | (a & 0xFFu) << 16 | (b & 0xFFFFu);
    BARRIER();
    cq_w++;
}
void ax_set(int p, int v) { post(C_SET, (uint32_t)p, (uint32_t)v); }
void ax_play(int on) { post(C_PLAY, (uint32_t)on, 0); }
void ax_world(int w, int seed) { post(C_WORLD, (uint32_t)w, (uint32_t)seed); }
void ax_visit(int d) { post(C_VISIT, (uint32_t)(d & 0xFF), 0); }
void ax_reroll(int l, int seed) { post(C_REROLL, (uint32_t)l, (uint32_t)seed); }
void ax_mutate(int back) { post(C_MUT, (uint32_t)back, 0); }
void ax_force(int l) { post(C_FORCE, (uint32_t)l, 0); }
void ax_auto(void) { post(C_AUTO, 0, 0); }
void ax_lock(int l) { post(C_LOCK, (uint32_t)l, 0); }
void ax_goto(int s) { post(C_GOTO, (uint32_t)s, 0); }
void ax_fx(uint32_t m) { post(C_FX, 0, m); }
void ax_note(int l, int d, int on) { post(C_NOTE, (uint32_t)l, (uint32_t)(d << 1 | (on != 0))); }
void ax_rec(int on) { post(C_REC, (uint32_t)on, 0); }
void ax_step(int l, int s) { post(C_STEP, (uint32_t)l, (uint32_t)s); }
void ax_filter(int v) { post(C_FILT, 0, (uint32_t)(v + 50)); }
static genome_t g_in;
void ax_genome(const genome_t *g) { g_in = *g; BARRIER(); post(C_GENOME, 0, 0); }

/* ---- small DSP */
static float sint[1025];
static inline float sn(uint32_t p)
{
    const uint32_t i = p >> 22;
    const float f = (float)(p & 0x3FFFFFu) * (1.0f / 4194304.0f), a = sint[i];
    return a + (sint[i + 1] - a) * f;
}
/* a phase moved by more than half a turn: in 256ths, so the whole swing fits an integer (past that, every
 * processor's float-to-int does something else) */
static inline uint32_t swing(float x) { return (uint32_t)(int32_t)(x * (1.0f / 256.0f)) << 8; }
/* a heavy moment on the FM-1 (en_load, main_fm1.c): what goes first is what is missed least. 1 the wind and half
 * the swarm; 2 the chords' first filter and their inner voice, a saw of the stacks; 3 the plate fades and rests */
static int shed, shed_t;
static void shedding(void)
{
    const int want = en_load > 93u ? 3 : en_load > 85u ? 2 : en_load > 77u ? 1 : 0;
    if (want > shed || (want && want == shed)) { shed = want; shed_t = 340; }
    else if (shed && --shed_t <= 0) { shed--; shed_t = 340; }        /* back a step every two seconds */
}
static uint32_t ns = 74565u;
static inline float noise(void) { ns = ns * 1664525u + 1013904223u; return (float)(int32_t)ns * (1.0f / 2147483648.0f); }
static inline float sclip(float x)               /* a soft clip, slope 1 at 0, flat at 1.5 */
{
    x = CL(x, -1.5f, 1.5f);
    return x - x * x * x * 0.148148f;
}
static inline float sawb(uint32_t p, uint32_t inc, float r)
{
    float s = (float)(int32_t)(p ^ 0x80000000u) * (1.0f / 2147483648.0f), t;
    if (p < inc) { t = (float)p * r; s -= t + t - t * t - 1.0f; }
    else if (p > 0u - inc) { t = (float)(int32_t)p * r; s -= t * t + t + t + 1.0f; }
    return s;
}
typedef struct { float a, b; } svf_t;
typedef struct { float a1, a2, a3, k; } svc_t;
static svc_t svc(float hz, float k)
{
    svc_t c;
    const float g = fm_tanf(FM_PI * CL(hz, 16.0f, 17000.0f) * SRI);
    c.k = k;
    c.a1 = 1.0f / (1.0f + g * (g + k));
    c.a2 = g * c.a1;
    c.a3 = g * c.a2;
    return c;
}
static inline float sv_lp(svf_t *s, const svc_t *c, float x)
{
    const float v3 = x - s->b, v1 = c->a1 * s->a + c->a2 * v3, v2 = s->b + c->a2 * s->a + c->a3 * v3;
    s->a = v1 + v1 - s->a; s->b = v2 + v2 - s->b;
    return v2;
}
static inline float sv_lps(svf_t *s, const svc_t *c, float x)     /* and with the resonance held by a clip */
{
    const float v3 = x - s->b, v1 = c->a1 * s->a + c->a2 * v3, v2 = s->b + c->a2 * s->a + c->a3 * v3;
    s->a = sclip((v1 + v1 - s->a) * 0.55f) * 1.818f; s->b = v2 + v2 - s->b;
    return v2;
}
static inline float sv_bp(svf_t *s, const svc_t *c, float x)
{
    const float v3 = x - s->b, v1 = c->a1 * s->a + c->a2 * v3, v2 = s->b + c->a2 * s->a + c->a3 * v3;
    s->a = v1 + v1 - s->a; s->b = v2 + v2 - s->b;
    return v1 * c->k;
}
static inline float sv_hp(svf_t *s, const svc_t *c, float x)
{
    const float v3 = x - s->b, v1 = c->a1 * s->a + c->a2 * v3, v2 = s->b + c->a2 * s->a + c->a3 * v3;
    s->a = v1 + v1 - s->a; s->b = v2 + v2 - s->b;
    return x - c->k * v1 - v2;
}
static void sv_flush(svf_t *s) { s->a = fm_flush(s->a); s->b = fm_flush(s->b); }
static float note_hz(float m) { return 440.0f * fm_exp2f((m - 69.0f) * (1.0f / 12.0f)); }
static float dcoef(float s) { return fm_expf(-1.0f / (s * EN_SR)); }      /* a decay of s seconds (1/e) */

/* ---- the buses of a control block */
static float bl[B], br[B], dl[B], dr[B], es[B], vs[B], kb[B];

/* ---- the sampler: the drum library, mu-law in flash */
static float mu[256];
#define NSV 9
typedef struct { uint32_t pos, inc, end, frac; const uint8_t *d; float gl, gr, e, ed, es, vs, lp, z; int8_t rev; uint8_t layer; } sv_t;
static sv_t sv[NSV];
static uint8_t sv_i;
/* a hit: sample, layer, level, pan -1..1, pitch in semitones, decay (s, 0: whole), sends */
static void hit(int s, int layer, float vel, float pan, float semi, float dec, float e, float v)
{
    sv_t *q;
    int i, slot = -1;
    if (layer == L_HAT)                          /* the hats choke each other */
        for (i = 0; i < NSV; i++)
            if (sv[i].d && sv[i].layer == L_HAT) { sv[i].ed = 0.9955f; }
    for (i = 0; i < NSV && slot < 0; i++)
        if (!sv[i].d) slot = i;
    if (slot < 0) { slot = sv_i; sv_i = (uint8_t)((sv_i + 1) % NSV); }
    q = &sv[slot];
    q->d = SMPD + SMP[s].off;
    q->pos = 0; q->frac = 0; q->rev = 0;
    q->inc = (uint32_t)((float)SMP[s].inc * fm_exp2f(semi * (1.0f / 12.0f)));
    q->end = SMP[s].len;
    q->gl = vel * (1.0f - (pan > 0.0f ? pan : 0.0f)); q->gr = vel * (1.0f + (pan < 0.0f ? pan : 0.0f));
    q->e = 1.0f; q->ed = dec > 0.0f ? dcoef(dec) : 1.0f;
    q->es = e; q->vs = v; q->lp = 1.0f; q->z = 0.0f; q->layer = (uint8_t)layer;
}
static float lay_g[NL], lay_t[NL];               /* each layer's fader: now, wanted */
static void sampler(void)
{
    int k, i;
    for (k = 0; k < NSV; k++) {
        sv_t *q = &sv[k];
        const uint8_t *d = q->d;
        uint32_t pos = q->pos, fr = q->frac;
        const uint32_t inc = q->inc, end = q->end;
        float e = q->e;
        const float g = lay_g[q->layer], ed = q->ed, gl = q->gl * g, gr = q->gr * g, se = q->es * (gl + gr) * 0.5f, sv_ = q->vs * (gl + gr) * 0.5f;
        if (!d) continue;
        for (i = 0; i < B; i++) {
            const uint32_t at = q->rev ? end - 1u - pos : pos;
            const float a = mu[d[at]], s = (a + (mu[d[q->rev && at ? at - 1u : at + 1u]] - a) * (float)fr * (1.0f / 65536.0f)) * e;
            dl[i] += s * gl; dr[i] += s * gr; es[i] += s * se; vs[i] += s * sv_;
            e *= ed;
            fr += inc; pos += fr >> 16; fr &= 0xFFFFu;
            if (pos >= end) { d = 0; break; }
        }
        q->pos = pos; q->frac = fr; q->e = e;
        q->d = e < 0.0006f ? 0 : d;
    }
}

/* ---- the kick: a sine falling onto the key's low note, a click, a drive */
typedef struct { float snap, snapt, body, bodyt, dec, drv, click, lp, vol; } kp_t;
static const kp_t KP[7] = {{0},
    /* WARM   */ {260, .0050f, 62, .030f, .165f, 1.25f, .10f, 2600, 1.00f},
    /* 909    */ {900, .0032f, 150, .026f, .150f, 1.90f, .30f, 9000, .92f},
    /* TIGHT  */ {2600, .0030f, 210, .017f, .085f, 1.75f, .42f, 12000, .95f},
    /* JUNGLE */ {700, .0036f, 135, .022f, .085f, 2.10f, .38f, 9000, .98f},
    /* 808    */ {320, .0040f, 70, .020f, .300f, 1.40f, .22f, 5000, .95f},
    /* DUST   */ {150, .0060f, 40, .040f, .170f, 1.10f, .06f, 1200, .95f}};
static struct { uint32_t ph; float f0, e1, d1, e2, d2, a, da, vel, z, at, cl; const kp_t *p; float drv, lpc; } kk;
static float duck, duck_h, duck_s, bass_x = 1.0f, bass_x0 = 1.0f;      /* duck_s: the snare's; bass_x: what the bass gives way beyond the rest */
static float key_low;                            /* the key's note in 41..62 Hz */
static uint8_t trial;                            /* for comparing by ear (web/engine_host.c h_trial): 1 the rumble in any tune, 2 in none */
static uint8_t rumbles;                          /* this tune's kick has one (play.c) */
static void rumble_hit(void);
static void kick_fire(float vel)
{
    const kp_t *p = &KP[par[P_KIT] ? par[P_KIT] : ax_g.kit ? ax_g.kit : 1];
    kk.p = p;
    kk.f0 = key_low * fm_exp2f(pf[P_DTUNE] * 0.5f);
    kk.e1 = p->snap * (1.0f + 0.7f * pf[P_PUNCH]); kk.d1 = dcoef(p->snapt);
    kk.e2 = p->body * (1.0f + 0.4f * pf[P_PUNCH]); kk.d2 = dcoef(p->bodyt);
    kk.a = 1.0f; kk.da = dcoef(p->dec * fm_exp2f(pf[P_DDEC] * 1.1f));
    kk.vel = vel; kk.ph = 0; kk.at = 0.0f;
    kk.drv = p->drv * (1.0f + 0.8f * (pf[P_PUNCH] > 0 ? pf[P_PUNCH] : pf[P_PUNCH] * 0.4f));
    kk.lpc = 1.0f - fm_expf(-FM_TWO_PI * p->lp * SRI);
    if (p->click > 0.0f)
        hit(S_CLICK, L_KICK, p->click * vel * (0.5f + 0.5f * (1.0f + pf[P_PUNCH])), 0, 0, 0, 0, 0);
    duck_h = 1.0f;
    if (rumbles) rumble_hit();
    ax_glow[L_KICK] = 1.0f; ax_hits[L_KICK]++;
}
static void kick_run(void)
{
    int i;
    const float g = lay_g[L_KICK] * (kk.p ? kk.p->vol : 0.0f) * kk.vel;
    if (kk.a < 0.0004f || !kk.p) { for (i = 0; i < B; i++) kb[i] = 0.0f; return; }
    for (i = 0; i < B; i++) {
        float x;
        kk.ph += (uint32_t)((kk.f0 + kk.e1 + kk.e2) * PH);
        kk.e1 *= kk.d1; kk.e2 *= kk.d2; kk.a *= kk.da;
        kk.at += (1.0f - kk.at) * 0.03f;
        x = sclip(sn(kk.ph) * kk.a * kk.drv * 1.12f) * kk.at;
        kk.z += (x - kk.z) * kk.lpc;
        kb[i] = kk.z * g;
    }
}

/* ---- the mono voice: bass and lead */
enum { WV_SAW, WV_SQ, WV_SAW3, WV_FM, WV_TRI, WV_EP, WV_PWM, WV_HARD, WV_ACID = WV_HARD, WV_WOB, WV_VOWEL, WV_NEURO, WV_SQL, WV_SYNC, WV_MOUTH, WV_TABLE };      /* from WV_HARD: voices.c */
typedef struct { uint8_t wave; float det, sub, fmr, fmi, fmd, cut, env, fdec, res, drv, adec, sus, lfo, lfn, wide, vol, att, rel, vib, air, gl; } patch_t;
/* att, rel: a sample's share of the way (0: quick); vib: its depth; air: the reverb send (0: the usual); gl: the slide from
 * note to note, seconds
 * cut: octaves over 100 Hz; env: octaves; res 0..1; lfn: the LFO's cycle in sixteenths */
static const patch_t BP[11] = {{0},
    /* SUB    */ {WV_FM, 0, .0f, 1, .55f, .25f, 2.2f, 0, .1f, .0f, 1.35f, .9f, .75f, .1f, 32, 0, 0.75f},
    /* ROUND  */ {WV_TRI, 0, .45f, 1, 0, .1f, 1.0f, 1.6f, .16f, .30f, 1.5f, .5f, .55f, .35f, 24, 0, 0.68f},
    /* ROLLER */ {WV_SAW, 0, .30f, 1, 0, .1f, .75f, 2.7f, .060f, .34f, 1.7f, .16f, .25f, .25f, 64, 0, 1.33f},
    /* ACID   */ {WV_SAW, 0, .28f, 1, 0, .1f, 1.1f, 2.5f, .15f, .80f, 1.9f, .35f, .5f, .7f, 64, .10f, 1.13f},
    /* REESE  */ {WV_SAW3, .013f, .98f, 1, 0, .1f, 2.2f, .3f, .3f, .22f, 1.8f, 1.5f, .9f, .9f, 32, .55f, 0.67f},
    /* NEURO  */ {WV_NEURO, .012f, 1.25f, 0, 1.0f, .1f, 5.6f, .9f, .3f, .2f, 4.5f, 1.5f, .95f, 0, 24, .50f, 0.42f},
    /* RUBBER */ {WV_SQ, 0, .35f, 1, 0, .1f, 1.2f, 2.3f, .085f, .42f, 1.6f, .24f, .25f, .3f, 32, .08f, 1.01f},
    /* 808    */ {WV_FM, 0, .0f, 1, .35f, .06f, 3.0f, 0, .1f, .0f, 1.9f, .55f, .15f, 0, 32, 0, 0.68f},
    /* a wavetable's: fmr the top's share, fmi its second drive */
    /* WUB    */ {WV_WOB, .0050f, 1.12f, .92f, 1.25f, .1f, 0, 0, .3f, .2f, 2.4f, 1.5f, 1.0f, 0, 64, .38f, 0.56f},
    /* GROWL  */ {WV_VOWEL, .0040f, 1.12f, .88f, 1.25f, .1f, 0, 0, .3f, .2f, 2.4f, 1.5f, 1.0f, 0, 64, .38f, 0.56f}};
static const patch_t LP[19] = {{0},
    /* ACID     */ {WV_ACID, 0, 0, 1, 3.4f, .1f, 2.1f, 3.0f, .15f, .93f, 1.0f, .40f, .45f, .8f, 64, .35f, 0.58f},      /* fmi: the pedal after the filter */
    /* SQUELCH  */ {WV_SQL, 0, 0, 1.0f, 1.0f, .1f, 1.9f, 3.8f, .085f, .5f, 1.6f, .22f, .30f, .8f, 48, .45f, 0.74f},
    /* PLUCK    */ {WV_SAW3, .007f, 0, 1, 0, .1f, 2.7f, 2.8f, .070f, .25f, 1.2f, .17f, .05f, .5f, 128, .60f, 1.16f},
    /* BELL     */ {WV_FM, .002f, 0, 3.5f, 1.5f, .18f, 6.0f, 0, .1f, .0f, 1.0f, .45f, .0f, .2f, 64, .55f, 0.44f},
    /* PING     */ {WV_FM, 0, 0, 2, 1.0f, .035f, 4.8f, .8f, .1f, .1f, 1.0f, .11f, .0f, .3f, 96, .40f, 0.72f},
    /* ROBOT    */ {WV_FM, 0, 0, 1.5f, 3.0f, .09f, 5.0f, 1.0f, .1f, .35f, 1.5f, .15f, .2f, .8f, 12, .40f, 0.46f},
    /* SUPERSAW */ {WV_SAW3, .011f, 0, 1, 0, .1f, 4.2f, 1.6f, .20f, .12f, 1.1f, .30f, .45f, .5f, 128, .80f, 0.79f},
    /* MELODICA */ {WV_SQ, .0f, 0, 1, 0, .1f, 3.3f, .6f, .35f, .08f, 1.1f, .80f, .75f, .25f, 64, .30f, 0.60f},
    /* for a melody. Smooth: three saws, one dead in tune, under a low filter, sliding from note to note */
    /* VELVET   */ {WV_SAW3, .0036f, .30f, 1, 0, .1f, 2.35f, 1.1f, .32f, .20f, 1.5f, 1.0f, .74f, .22f, 64, .50f, 0.55f, .0050f, .00022f, .0042f, .42f, .045f},
    /* RHODES   */ {WV_EP, 0, 0, 1, 0, .34f, 3.5f, .7f, .25f, .04f, 1.15f, 1.1f, .14f, .12f, 48, .60f, 0.44f, .0080f, .00020f, 0, .38f, 0},
    /* REED     */ {WV_PWM, 0, .20f, 1, 0, .1f, 2.45f, .9f, .28f, .16f, 1.4f, .90f, .72f, .60f, 40, .45f, 0.46f, .0036f, .00024f, .0048f, .44f, .035f},
    /* SILK     */ {WV_SAW3, .0050f, 0, 1, 0, .1f, 2.15f, .7f, .40f, .10f, 1.1f, 1.2f, .82f, .35f, 96, .75f, 0.68f, .0014f, .00016f, .0022f, .48f, 0},
    /* with teeth: driven, moving, an octave down where the weight is */
    /* SNARL    */ {WV_SAW3, .0100f, .35f, 1, 0, .1f, 2.75f, 1.5f, .22f, .34f, 3.4f, 1.0f, .82f, .70f, 4, .55f, 0.37f, .0130f, .00040f, .0020f, .26f, .040f},
    /* RAZOR    */ {WV_PWM, 0, .25f, 1, 0, .1f, 3.05f, 1.7f, .16f, .48f, 3.8f, .80f, .78f, .85f, 6, .50f, 0.33f, .0130f, .00045f, .0030f, .24f, .055f},
    /* SYNC     */ {WV_SYNC, 0, 0, 1, 0, .1f, 4.6f, 2.6f, .14f, .2f, 1.8f, .30f, .40f, .5f, 32, .40f, 0.50f},
    /* MOUTH    */ {WV_MOUTH, .006f, 0, 1, 0, .1f, 3.0f, 0, .1f, .2f, 1.4f, .60f, .75f, .5f, 32, .40f, 0.64f},
    /* a wavetable that turns, for lines that never sit still. fmi: how far each note pushes along it; fmr: how far the filter goes from low to band */
    /* MORPH    */ {WV_TABLE, .0060f, 0, .45f, .22f, .1f, 3.0f, 2.0f, .110f, .38f, 1.5f, .24f, .30f, .30f, 64, .60f, 0.62f},
    /* PRISM    */ {WV_TABLE, .0030f, 0, 1.0f, .55f, .1f, 2.7f, 2.9f, .075f, .62f, 2.2f, .17f, .12f, .45f, 24, .55f, 0.70f}};
#define WL 1024u
typedef struct {
    uint32_t p1, p2, p3, ps;
    float f, ft, a, at, fe, fd, me, md, ad, sus, vel, acc, gl;
    int gate;
    svf_t s1, s2;
    float hp, age;
    uint32_t vph;
    uint8_t live;
} mono_t;
typedef struct { patch_t p; float cut, k, drv, lfo_d, wide, dec, rel, mo; uint32_t lph, pw; } tone_t;      /* mo: where its sound is on its way, 0..1; pw: a pulse's width moved */
static mono_t bass, lead[2], arpv;
static tone_t tb, tl, ta;
static int16_t wbuf[3][WL];
static uint32_t wpos, wph;
static void mono_on(mono_t *v, const tone_t *t, float hz, float vel, int gate, int slide, float glide)
{
    const patch_t *p = &t->p;
    v->ft = hz;
    if (!slide || v->a < 0.01f) {
        v->f = glide > 0.0f && v->a > 0.01f ? v->f : hz;
        v->fe = 1.0f; v->me = 1.0f; v->at = 1.0f;
        if (v->a < 0.01f) { v->p1 = v->ps = 0; v->p2 = 0x55555555u; v->p3 = 0xAAAAAAAAu; }
    }
    v->gl = slide ? 1.0f - fm_expf(-(float)B / (0.030f * EN_SR)) : glide > 0.0f ? 1.0f - fm_expf(-(float)B / (glide * EN_SR)) : 1.0f;
    v->fd = fm_expf(-(float)B / (p->fdec * t->dec * EN_SR));
    v->md = fm_expf(-(float)B / (p->fmd * t->dec * EN_SR));
    v->ad = 1.0f - fm_expf(-1.0f / (p->adec * t->dec * EN_SR));
    v->sus = p->sus; v->age = 0.0f;
    v->vel = vel;
    v->gate = gate;
}
static void hard_voice(mono_t *v, const tone_t *t, float hz, float lfo, float *o);
static void mono_run(mono_t *v, const tone_t *t, float *out)
{
    const patch_t *p = &t->p;
    uint32_t i1, i2, i3, is, im;
    float r1, r2, r3, a = v->a, at = v->at, w = 0, wd, sub = p->sub, drv;
    const float rel = v->gate > 0 ? 0.0f : t->rel, up = p->att > 0.0f ? p->att : 0.013f;
    float lfo = sn(t->lph), hz, fmi;
    svc_t c1, c2;
    const uint32_t pw = 0x80000000u + swing(lfo * 5.4e8f) - t->pw, sq = 0x73333333u - t->pw;
    int i;
    if (a < 0.0003f && v->gate <= 0) { for (i = 0; i < B; i++) out[i] = 0.0f; v->a = 0.0f; return; }
    v->f += (v->ft - v->f) * v->gl;
    hz = v->f;
    if (p->vib > 0.0f) {                         /* a held note begins to sing: the vibrato comes in late */
        v->age += (float)B / EN_SR; v->vph += (uint32_t)(5.2f * PH) * B;
        hz *= 1.0f + p->vib * CL((v->age - 0.22f) * 3.0f, 0.0f, 1.0f) * sn(v->vph);
    }
    if (p->wave >= WV_HARD) {
        hard_voice(v, t, hz, lfo, out);
        v->fe *= v->fd;
        for (i = 0; i < B; i++) {
            if (rel > 0.0f) a -= a * rel;
            else if (at > 0.5f) { a += (1.12f - a) * up; if (a >= 1.0f) at = 0.0f; }
            else a += (v->sus - a) * v->ad;
            out[i] *= a * v->vel;
        }
        v->a = a; v->at = at; v->gate -= B;
        return;
    }
    i1 = (uint32_t)(hz * PH); i2 = (uint32_t)(hz * (1.0f + p->det) * PH); i3 = (uint32_t)(hz * (1.0f - p->det * 0.93f) * PH);
    is = p->wave == WV_FM ? i1 : (uint32_t)(hz * PH); im = (uint32_t)(hz * p->fmr * PH);
    r1 = 1.0f / (float)(i1 | 1u); r2 = 1.0f / (float)(i2 | 1u); r3 = 1.0f / (float)(i3 | 1u);
    {
        const float key = fm_log2f(hz * 0.01f) * 0.35f;
        const float oct = t->cut + key + p->env * v->fe * (0.45f + 0.55f * v->vel) + lfo * t->lfo_d;
        const float fc = 100.0f * fm_exp2f(CL(oct, -1.5f, 7.4f));
        c1 = svc(fc, 1.35f); c2 = svc(fc, t->k);
    }
    fmi = p->fmi * (0.25f + 0.75f * v->me) * (1.0f + 0.55f * lfo * (t->lfo_d > 1.0f ? 1.0f : t->lfo_d)) * 683565275.0f;   /* radians to phase */
    if (p->wave == WV_FM && hz > 900.0f) fmi *= 900.0f / hz;
    drv = t->drv;
    v->fe *= v->fd; v->me *= v->md;
    wd = v->sus;
    for (i = 0; i < B; i++) {
        float x;
        switch (p->wave) {
        case WV_SAW: x = sawb(v->p1, i1, r1) * 0.8f; break;
        case WV_SQ: x = (sawb(v->p1, i1, r1) - sawb(v->p1 + sq, i1, r1)) * 0.62f; break;
        case WV_SAW3: if (shed > 1) { x = (sawb(v->p1, i1, r1) + sawb(v->p2, i2, r2)) * 0.52f; v->p2 += i2; v->p3 += i3; break; } x = (sawb(v->p1, i1, r1) + sawb(v->p2, i2, r2) + sawb(v->p3, i3, r3)) * 0.42f; v->p2 += i2; v->p3 += i3; break;
        case WV_EP: { const float m = v->me + p->fmi; x = sn(v->p1) + 0.46f * m * sn(v->p1 * 2u) + 0.16f * m * m * sn(v->p1 * 3u); x += 0.16f * x * x; } break;      /* a struck tine: its overtones die first */
        case WV_PWM: x = (sawb(v->p1, i1, r1) - sawb(v->p1 + pw, i1, r1)) * 0.6f; break;
        case WV_TRI: { const float s = (float)(int32_t)v->p1 * (1.0f / 2147483648.0f); x = 1.3f * (1.0f - 2.0f * (s < 0 ? -s : s)); } break;
        default: x = sn(v->p1 + swing(sn(v->p2) * fmi)); v->p2 += im; break;
        }
        v->p1 += i1;
        x = sv_lp(&v->s1, &c1, x * drv);
        x = sclip(sv_lps(&v->s2, &c2, x));
        if (sub > 0.0f) { x = x * (1.0f - sub * 0.35f) + sub * sn(v->ps); v->ps += is; }
        if (rel > 0.0f) a -= a * rel;
        else if (at > 0.5f) { a += (1.12f - a) * up; if (a >= 1.0f) at = 0.0f; }
        else a += (wd - a) * v->ad;
        out[i] = x * a * v->vel;
    }
    (void)w;
    v->a = a; v->at = at;
    v->gate -= B;
    sv_flush(&v->s1); sv_flush(&v->s2);
}

/* ---- the chords: four notes through one stereo filter */
typedef struct { uint8_t mode; float det, cut, env, fdec, res, att, adec, sus, rel, fmr, fmi, hp, vol, lfo; } cpatch_t;
static const cpatch_t CP[9] = {{0},
    /* DUB STAB */ {0, .0055f, 1.9f, 2.4f, .090f, .55f, .002f, .13f, .06f, .09f, 0, 0, 190, 0.74f, .8f},
    /* ORGAN    */ {2, 0, 4.0f, .6f, .10f, .10f, .003f, .20f, .30f, .06f, 0, 0, 170, 0.44f, .3f},
    /* E.PIANO  */ {4, 0, 3.9f, .5f, .30f, .04f, .004f, .90f, .22f, .22f, .42f, .16f, 140, 0.25f, .12f},
    /* PAD      */ {3, .0019f, 2.35f, .4f, .90f, .12f, .28f, 1.5f, .90f, .60f, 0, 0, 150, 0.32f, .45f},
    /* STRINGS  */ {3, .0025f, 3.15f, .3f, .60f, .05f, .15f, 1.5f, .88f, .42f, 0, 0, 230, 0.29f, .30f},
    /* RAVE     */ {0, .0100f, 4.0f, 1.7f, .14f, .22f, .002f, .22f, .30f, .07f, 0, 0, 220, 0.56f, .4f},
    /* GLASS    */ {1, .0028f, 5.0f, .3f, .50f, .05f, .060f, 1.6f, .50f, .80f, 2, .9f, 200, 0.18f, .4f},
    /* VELVET   */ {4, 0, 3.4f, .3f, .80f, .04f, .20f, 1.5f, .92f, .65f, .50f, .26f, 130, 0.165f, .25f}};
/* modes 3 and 4 are clean: one oscillator dead in tune, no distortion where the notes are already mixed (it would make
 * pitches the chord does not have), and their width is a slow chorus */
static struct {
    uint32_t p[4][3], i[4][3];
    float r[4][2], a, fe, fd, me, md, ad, vel, attc;
    int gate, atk;
    svf_t l1, r1, l2, r2, hl, hr;
    float cut, k, wide, lfo_d;
    uint32_t lph;
    cpatch_t cp;
    uint8_t n;
    float pend[4]; uint8_t np;
} ch;
static float chord_pan[4] = {-.95f, .55f, -.5f, .95f};
static void chord_notes(void)                    /* the voices onto ax_chord */
{
    int k;
    const float tune = pf[P_TUNE] * 1.0f;
    ch.n = ax_chord_n;
    for (k = 0; k < ch.n; k++) {
        const float hz = note_hz((float)ax_chord[k] + tune);
        ch.i[k][0] = (uint32_t)(hz * (1.0f + ch.cp.det) * PH);
        ch.i[k][1] = ch.cp.mode == 0 ? (uint32_t)(hz * (1.0f - ch.cp.det) * PH) : (uint32_t)(hz * (ch.cp.mode == 1 ? ch.cp.fmr : 2.0f) * (1.0f - ch.cp.det) * PH);
        ch.i[k][2] = (uint32_t)(hz * 3.0f * PH);
        if (ch.cp.mode == 3) { ch.i[k][0] = (uint32_t)(hz * PH); ch.i[k][1] = (uint32_t)(hz * (1.0f + (k & 1 ? ch.cp.det : -ch.cp.det)) * PH); }
        if (ch.cp.mode == 4) { ch.i[k][0] = (uint32_t)(hz * PH); ch.i[k][1] = ch.i[k][0] * 2u; ch.i[k][2] = ch.i[k][0] * 3u; }
        ch.r[k][0] = 1.0f / (float)(ch.i[k][0] | 1u);
        ch.r[k][1] = 1.0f / (float)(ch.i[k][1] | 1u);
    }
}
static void chord_on(float vel, int gate)
{
    const float dec = fm_exp2f(pf[P_CLEN] * 1.6f + (float)(ax_g.g[G_CDEC] - 50) * 0.012f);
    chord_notes();
    ch.fe = 1.0f; ch.me = 1.0f; ch.atk = 1; ch.vel = vel; ch.gate = gate;
    ch.fd = fm_expf(-(float)B / (ch.cp.fdec * dec * EN_SR));
    ch.md = fm_expf(-(float)B / (0.35f * dec * EN_SR));
    ch.ad = 1.0f - fm_expf(-1.0f / (ch.cp.adec * dec * EN_SR));
    ch.attc = 1.0f - fm_expf(-1.0f / (ch.cp.att * EN_SR));
}
static float chL[B], chR[B];
#define CHN 1024u
static int16_t chb[CHN];
static uint32_t chw, chp;
static void chorus(float amt)                    /* two taps breathing against each other, under four cents */
{
    int i, e;
    const float m = 0.62f * amt;
    float d[2], s = sn(chp) * 34.0f;
    chp += (uint32_t)(0.42f * PH) * B;
    s = 1.0f * s; d[0] = 430.0f + s; d[1] = 517.0f - s;
    {
        const float s1 = sn(chp) * 34.0f, st[2] = {(s1 - s) / (float)B, (s - s1) / (float)B};
        for (i = 0; i < B; i++) {
            float o[2];
            chb[chw & (CHN - 1u)] = (int16_t)(CL((chL[i] + chR[i]) * 0.5f, -1.9f, 1.9f) * 17000.0f);
            for (e = 0; e < 2; e++) {
                const int n = (int)d[e];
                const float f = d[e] - (float)n, a = (float)chb[(chw - (uint32_t)n) & (CHN - 1u)], b = (float)chb[(chw - (uint32_t)n - 1u) & (CHN - 1u)];
                o[e] = (a + (b - a) * f) * (m / 17000.0f); d[e] += st[e];
            }
            chL[i] = chL[i] * 0.85f + o[0]; chR[i] = chR[i] * 0.85f + o[1];
            chw++;
        }
    }
}
static void chord_run(void)
{
    int i, k;
    const int lite = shed > 1, clean = ch.cp.mode >= 3;
    const float in = clean ? 0.45f : 1.3f;
    float a = ch.a, lfo;
    const float rel = 1.0f - fm_expf(-1.0f / (ch.cp.rel * EN_SR));
    svc_t c1, c2, ch_hp;
    for (i = 0; i < B; i++) chL[i] = chR[i] = 0.0f;
    if (a < 0.0002f && ch.gate <= 0) { ch.a = 0.0f; return; }
    lfo = sn(ch.lph);
    {
        const float oct = ch.cut + ch.cp.env * ch.fe * (0.5f + 0.5f * ch.vel) + lfo * ch.lfo_d;
        const float fc = 100.0f * fm_exp2f(CL(oct, -.5f, 7.3f));
        c1 = svc(fc, 1.2f); c2 = svc(fc, ch.k);
        ch_hp = svc(ch.cp.hp, 1.2f);
    }
    ch.fe *= ch.fd;
    for (k = 0; k < ch.n; k++) {
        if (shed > 1 && k == 1 && ch.n > 3) continue;
        const float pn = chord_pan[k] * ch.wide * (clean ? 0.45f : 1.0f), g1 = 0.30f * (1.0f - pn), g2 = 0.30f * (1.0f + pn);
        uint32_t p0 = ch.p[k][0], p1 = ch.p[k][1], p2 = ch.p[k][2];
        const uint32_t i0 = ch.i[k][0], i1 = ch.i[k][1], i2 = ch.i[k][2];
        if (ch.cp.mode == 0) {
            const float r0 = ch.r[k][0], r1 = ch.r[k][1];
            for (i = 0; i < B; i++) {            /* a saw to each side: wide, and mono-safe */
                const float x = sawb(p0, i0, r0), y = sawb(p1, i1, r1);
                p0 += i0; p1 += i1;
                chL[i] += x * g1 + y * g2 * 0.35f; chR[i] += y * g2 + x * g1 * 0.35f;
            }
        } else if (ch.cp.mode == 3) {
            const float r0 = ch.r[k][0], r1 = ch.r[k][1];
            for (i = 0; i < B; i++) {
                const float x = sawb(p0, i0, r0) + 0.7f * sawb(p1, i1, r1);
                p0 += i0; p1 += i1;
                chL[i] += x * g1; chR[i] += x * g2;
            }
        } else if (ch.cp.mode == 4) {
            const float m = ch.cp.sus > 0.5f ? 1.0f : ch.me, h2 = ch.cp.fmr * (0.25f + 0.75f * m), h3 = ch.cp.fmi * m * m;
            for (i = 0; i < B; i++) {
                float x = sn(p0) + h2 * sn(p1) + h3 * sn(p2);
                x += 0.10f * x * x;              /* the warmth is each note's own */
                p0 += i0; p1 += i1; p2 += i2;
                chL[i] += x * g1 * 1.3f; chR[i] += x * g2 * 1.3f;
            }
        } else if (ch.cp.mode == 1) {
            const float fi = ch.cp.fmi * (0.2f + 0.8f * ch.me) * 683565275.0f;
            for (i = 0; i < B; i++) {
                const float x = sn(p0 + swing(sn(p1) * fi));
                p0 += i0; p1 += i1;
                chL[i] += x * g1 * 1.5f; chR[i] += x * g2 * 1.5f;
            }
        } else {
            for (i = 0; i < B; i++) {
                const float x = sn(p0) + 0.6f * sn(p1) + 0.35f * sn(p2);
                p0 += i0; p1 += i1; p2 += i2;
                chL[i] += x * g1; chR[i] += x * g2;
            }
        }
        ch.p[k][0] = p0; ch.p[k][1] = p1; ch.p[k][2] = p2;
    }
    ch.me *= ch.md;
    for (i = 0; i < B; i++) {
        float x = chL[i], y = chR[i];
        if (ch.gate <= 0) a -= a * rel;
        else if (ch.atk) { a += (1.08f - a) * ch.attc; if (a >= 1.0f) ch.atk = 0; }
        else a += (ch.cp.sus - a) * ch.ad;
        x = sv_lps(&ch.l2, &c2, lite ? x * in : sv_lp(&ch.l1, &c1, x * in));
        y = sv_lps(&ch.r2, &c2, lite ? y * in : sv_lp(&ch.r1, &c1, y * in));
        chL[i] = sclip(sv_hp(&ch.hl, &ch_hp, x)) * a * ch.vel;
        chR[i] = sclip(sv_hp(&ch.hr, &ch_hp, y)) * a * ch.vel;
    }
    if (clean) { for (i = 0; i < B; i++) { chL[i] *= 2.9f; chR[i] *= 2.9f; } chorus(lite ? 0.0f : ch.wide); }
    ch.a = a; ch.gate -= B;
    sv_flush(&ch.l1); sv_flush(&ch.l2); sv_flush(&ch.r1); sv_flush(&ch.r2); sv_flush(&ch.hl); sv_flush(&ch.hr);
}

/* ---- the atmosphere: a breathing swarm of sines on the chord, wind through resonances tuned to it,
 * dust, critters, the riser and the siren */
#define NSW 6
static struct { uint32_t p, i; float a, t, pan, f, ft; float z; uint8_t n, off; } sw[NSW];      /* n: its note; off: the chord has left it */
static svf_t wn[4], ris1, ris2;
static float wind_a, wind_t, wind_f[2] = {600, 900}, wind_ft[2] = {600, 900}, dust_e, dust_z, boom, boom_p;
static uint32_t boom_ph;
static struct { uint32_t p, q; float f0, f1, k, a, d, fm, pan, vib; int n; } cr;
static struct { uint32_t p, l; float a; } sir;
static uint32_t ars = 77;                        /* the performance's own dice */
static uint32_t ar(void) { ars ^= ars << 13; ars ^= ars >> 17; ars ^= ars << 5; return ars; }
static float arf(void) { return (float)(ar() >> 8) * (1.0f / 16777216.0f); }
static uint32_t fxm;                             /* the effects held */
static float rise, riseg;                        /* the riser: how far, how loud */
static void swarm_turn(void)                     /* now and then a voice of the swarm breathes elsewhere */
{
    const int k = (int)(ar() % NSW), n = ax_chord_n ? ax_chord_n : 1;
    const float up = (ar() & 3u) == 0 ? 24.0f : 12.0f;
    sw[k].t = arf() < 0.35f ? 0.0f : 0.25f + 0.75f * arf();
    if (sw[k].off && sw[k].a >= 0.05f) sw[k].t = 0.0f;
    if (sw[k].a < 0.05f) { sw[k].n = ax_chord[ar() % (uint32_t)n]; sw[k].off = 0; sw[k].ft = note_hz((float)sw[k].n + (k < 2 ? 0.0f : up) + pf[P_TUNE]) * (1.0f + (arf() - .5f) * .006f); sw[k].f = sw[k].ft; }
    sw[k].pan = arf() * 1.6f - 0.8f;
    wind_t = 0.15f + 0.85f * arf();
    wind_ft[k & 1] = note_hz((float)ax_chord[ar() % (uint32_t)n] + 12.0f * (float)(1 + (ar() & 1u)));
    if (ax_g.sung) wind_ft[k & 1] = note_hz(60.0f + (float)((ax_g.key + (k & 1) * 7) % 12) + pf[P_TUNE]);      /* where the chords move the wind keeps to the key's first and fifth */
}
static void swarm_leave(void)                    /* the chord has moved: voices whose note is not in the new one go */
{
    int k, j;
    for (k = 0; k < NSW; k++) {
        int in = 0;
        for (j = 0; j < ax_chord_n; j++) if ((ax_chord[j] + 120 - sw[k].n) % 12 == 0) in = 1;
        if (!in) { sw[k].t = 0.0f; sw[k].off = 1; }
    }
}
static void critter(int w)
{
    const float r = arf();
    cr.a = 0.5f + 0.5f * r; cr.pan = arf() * 1.8f - 0.9f; cr.p = cr.q = 0; cr.vib = 0; cr.fm = 0; cr.k = 0;
    switch (w) {
    case W_DUB: cr.f0 = 500 + 500 * r; cr.f1 = cr.f0 * 2.2f; cr.d = .10f; break;                          /* a bubble */
    case W_TECHNO: cr.f0 = 1800 + 900 * r; cr.f1 = cr.f0; cr.d = .035f; cr.fm = 2.5f; break;              /* a relay */
    case W_PSY: cr.f0 = r < .5f ? 4200 : 300; cr.f1 = r < .5f ? 260 : 3600; cr.d = .16f; cr.fm = 1.8f; cr.vib = 26; break;
    case W_DNB: cr.f0 = 2300 + 1500 * r; cr.f1 = cr.f0 * (r < .5f ? 1.5f : .7f); cr.d = .075f; cr.vib = 34; break;   /* a bird */
    case W_ELECTRO: cr.f0 = 600 + 1500 * r; cr.f1 = cr.f0 * .5f; cr.d = .09f; cr.fm = 3.0f; cr.vib = 18; break;      /* a droid */
    default: cr.f0 = 170 + 160 * r; cr.f1 = cr.f0 * (r < .5f ? 1.9f : .6f); cr.d = .85f; cr.vib = 5; break;          /* a whale */
    }
    cr.n = (int)(cr.d * 5.0f * EN_SR);
    cr.d = dcoef(cr.d);
}
static void atmos_run(int w)
{
    const float g = lay_g[L_ATMOS], air = CL((float)WD[w].air * 0.01f + 0.5f * pf[P_AIR] + (float)(ax_g.g[G_AIR] - 50) * 0.003f, 0.0f, 1.2f);
    int i, k;
    if (g > 0.001f && air > 0.01f) {
        const int n = shed ? 3 : NSW;
        for (k = 0; k < n; k++) {
            const float a0 = sw[k].a, da = (sw[k].t - a0) * (sw[k].off ? 0.0060f : 0.0009f) / (float)B;
            float a = a0;
            const float gg = 0.085f * g * air, l = (1.0f - sw[k].pan) * gg, r = (1.0f + sw[k].pan) * gg;
            uint32_t p = sw[k].p;
            const uint32_t inc = (uint32_t)(sw[k].f * PH);
            if (a < 0.002f && sw[k].t <= 0.0f) { sw[k].a = 0.0f; continue; }
            float z = sw[k].z;
            for (i = 0; i < B; i += 2) {         /* (soft low sines: half the rate, a line between) */
                const float s0 = sn(p), s = (s0 + 0.35f * s0 * s0 * s0) * a, h = (s + z) * 0.5f;
                p += inc * 2u; a += da * 2.0f; z = s;
                bl[i] += h * l; br[i] += h * r; bl[i + 1] += s * l; br[i + 1] += s * r;
                vs[i] += s * gg * 1.6f; vs[i + 1] += s * gg * 1.6f; es[i] += s * gg * 0.5f; es[i + 1] += s * gg * 0.5f;
            }
            sw[k].p = p; sw[k].a = a; sw[k].z = z;
        }
        wind_a += (wind_t - wind_a) * 0.0006f;
        wind_f[0] += (wind_ft[0] - wind_f[0]) * 0.0004f; wind_f[1] += (wind_ft[1] - wind_f[1]) * 0.0004f;
        if (!shed) {
            const svc_t a = svc(wind_f[0], 0.10f), b = svc(wind_f[1], 0.08f);
            const float gg = 0.42f * g * air * wind_a, hi = 0.05f * g * air * (0.3f + wind_a);
            static float h1, h2;
            for (i = 0; i < B; i++) {
                const float x = noise(), y = sv_bp(&wn[0], &a, x), z = sv_bp(&wn[1], &b, x);
                bl[i] += (y + 0.3f * z) * gg; br[i] += (z + 0.3f * y) * gg; vs[i] += (y + z) * gg * 0.7f;
                { const float u = noise(); h1 += (x - h1) * 0.5f; h2 += (u - h2) * 0.5f; bl[i] += (x - h1) * hi; br[i] += (u - h2) * hi; }   /* the sea air */
            }
            sv_flush(&wn[0]); sv_flush(&wn[1]);
        }
    }
    if (WD[w].crackle && g > 0.001f && ax_playing) {   /* dust on the needle */
        const float gg = 0.0032f * (float)WD[w].crackle * g;
        for (i = 0; i < B; i++) {
            float x;
            if ((ar() & 0x3FFFu) == 0u) dust_e = 0.25f + 0.75f * arf();
            x = noise() * (dust_e + 0.018f);
            dust_e *= 0.93f;
            dust_z += (x - dust_z) * 0.5f;
            bl[i] += dust_z * gg; br[i] += x * gg * 0.8f;
        }
    }
    if (cr.n > 0) {
        const float gg = 0.16f * cr.a * (0.35f + g * 0.65f);
        const float t = 1.0f - cr.a, hz = cr.f0 + (cr.f1 - cr.f0) * CL(t * 1.4f, 0.0f, 1.0f);
        const uint32_t inc = (uint32_t)(hz * (1.0f + (cr.vib > 0 ? 0.14f * sn(cr.q) : 0.0f)) * PH);
        const float l = 1.0f - cr.pan, r = 1.0f + cr.pan, fm = cr.fm * 683565275.0f;
        const float dd = fm_expf(-(float)B * (1.0f - cr.d));
        for (i = 0; i < B; i++) {
            const float s = sn(cr.p + swing(sn(cr.p + (cr.p >> 1)) * fm)) * gg;
            cr.p += inc;
            bl[i] += s * l * 0.4f; br[i] += s * r * 0.4f; es[i] += s * 0.9f; vs[i] += s * 0.8f;
        }
        cr.q += (uint32_t)(cr.vib * PH) * B;
        cr.a *= dd;
        cr.n -= B;
        if (cr.a < 0.003f) cr.n = 0;
    }
    if (riseg > 0.003f) {                        /* the riser: noise through a band climbing, a tone under it */
        const svc_t a = svc(250.0f * fm_exp2f(rise * 5.0f), 0.28f - 0.12f * rise);
        const float gg = riseg * (0.05f + 0.34f * rise * rise);
        for (i = 0; i < B; i++) {
            const float x = noise(), y = noise();
            bl[i] += sv_bp(&ris1, &a, x) * gg; br[i] += sv_bp(&ris2, &a, y) * gg;
            vs[i] += (x + y) * gg * 0.10f;
        }
        sv_flush(&ris1); sv_flush(&ris2);
    }
    if (boom > 0.002f) {                         /* the drop's sub boom */
        for (i = 0; i < B; i++) {
            const float s = sn(boom_ph) * boom;
            boom_ph += (uint32_t)((key_low + boom_p) * PH);
            boom_p *= 0.99985f; boom *= 0.99996f;
            bl[i] += s * 0.30f; br[i] += s * 0.30f; vs[i] += s * 0.12f;
        }
        boom *= 0.9975f;
    }
    {
        const float want = (fxm >> FX_SIREN) & 1u ? 1.0f : 0.0f;
        sir.a += (want - sir.a) * 0.02f;
        if (sir.a > 0.002f) {
            const float l = sn(sir.l), hz = note_hz(60.0f + (float)(ax_g.key % 12)) * fm_exp2f(l * 0.33f + 0.3f);
            const uint32_t inc = (uint32_t)(hz * PH);
            sir.l += (uint32_t)(ax_bpm * (1.0f / 60.0f) * PH) * B;
            for (i = 0; i < B; i++) {
                const float s = sclip(sn(sir.p) * 2.2f) * 0.17f * sir.a;
                sir.p += inc;
                bl[i] += s; br[i] += s; es[i] += s * 1.1f; vs[i] += s * 0.4f;
            }
        }
    }
}

/* ---- the tape echo, at half rate: ping-pong, a band-pass and a soft clip in the loop */
#define EN_ 23000
static int16_t e_l[EN_] EN_POOL, e_r[EN_] EN_POOL;
static struct { int w; float t, tt, fb, fbt, wow, hl, hr, ll, lr, in, pl, pr, lpc, wet, throw_; uint32_t wph; } ec;
static void echo_run(int w)
{
    int i;
    const float wob = sn(ec.wph) * (w == W_DUB || w == W_DRIFT ? 9.0f : 3.0f);
    const int frozen = (fxm >> FX_FREEZE) & 1u;
    const float in = frozen ? 0.0f : 1.0f, fb = frozen ? 1.02f : ec.fb;
    ec.wph += (uint32_t)(0.31f * PH) * B;
    ec.t += CL(ec.tt - ec.t, -ec.t * 0.004f, ec.t * 0.004f);     /* a tape changing speed */
    ec.fb += (ec.fbt - ec.fb) * 0.02f;
    for (i = 0; i < B; i += 2) {
        const float x = (es[i] + es[i + 1]) * 0.5f * in;
        float rp = (float)ec.w - (ec.t + wob), a, b, l, r;
        int k, k1;
        if (rp < 0.0f) rp += (float)EN_;
        k = (int)rp; rp -= (float)k;
        if (k >= EN_) k -= EN_;
        k1 = k + 1 >= EN_ ? 0 : k + 1;
        a = (float)e_l[k] * (1.0f - rp) + (float)e_l[k1] * rp;
        b = (float)e_r[k] * (1.0f - rp) + (float)e_r[k1] * rp;
        a *= (1.0f / 20000.0f); b *= (1.0f / 20000.0f);
        ec.ll += (a - ec.ll) * ec.lpc; ec.lr += (b - ec.lr) * ec.lpc;
        ec.hl += (ec.ll - ec.hl) * 0.045f; ec.hr += (ec.lr - ec.hr) * 0.045f;
        l = ec.ll - ec.hl; r = ec.lr - ec.hr;
        a = sclip(x * 0.85f + r * fb); b = sclip(x * 0.35f + l * fb);
        e_l[ec.w] = (int16_t)(a * 20000.0f); e_r[ec.w] = (int16_t)(b * 20000.0f);
        if (++ec.w >= EN_) ec.w = 0;
        l *= ec.wet; r *= ec.wet;
        bl[i] += (ec.pl + l) * 0.5f; br[i] += (ec.pr + r) * 0.5f;
        bl[i + 1] += l; br[i + 1] += r;
        vs[i] += (l + r) * 0.14f; vs[i + 1] += (l + r) * 0.14f;
        ec.pl = l; ec.pr = r;
    }
    ec.ll = fm_flush(ec.ll); ec.lr = fm_flush(ec.lr); ec.hl = fm_flush(ec.hl); ec.hr = fm_flush(ec.hr);
}

/* ---- the plate, at half rate: four diffusers into a figure of eight (after Dattorro's published design) */
#define D(n) (((n) * 7409 + 5000) / 10000)
enum { RP = 700, RA = D(142), RB = D(107), RC = D(379), RD = D(277), RE = D(672) + 24, RF = D(4453), RG = D(1800), RH = D(3720),
       RI = D(908) + 24, RJ = D(4217), RK = D(2656), RL = D(3163) };
static float rv_p[RP] EN_POOL, rv_a[RA] EN_POOL, rv_b[RB] EN_POOL, rv_c[RC] EN_POOL, rv_d[RD] EN_POOL, rv_e[RE] EN_POOL, rv_f[RF] EN_POOL,
    rv_g[RG] EN_POOL, rv_h[RH] EN_POOL, rv_i[RI] EN_POOL, rv_j[RJ] EN_POOL, rv_k[RK] EN_POOL, rv_l[RL] EN_POOL;
static struct { int p, a, b, c, d, e, f, g, h, i, j, k, l; float bw, d1, d2, dec, damp, wet, ol, or_, hp, wett, pl, pr; uint32_t lfo; } rv;
static inline float ap(float *buf, int *w, int n, float x, float g)
{
    const float d = buf[*w], y = d - g * x;
    buf[*w] = x + g * y;
    if (++*w >= n) *w = 0;
    return y;
}
static inline float dly(float *buf, int *w, int n, float x) { const float y = buf[*w]; buf[*w] = x; if (++*w >= n) *w = 0; return y; }
static inline float tapr(const float *buf, int w, int n, int back) { int k = w - 1 - back; if (k < 0) k += n; return buf[k]; }
static inline float apm(float *buf, int *w, int n, float x, float g, float back)
{
    int k = (int)back, a, b;
    const float f = back - (float)k;
    float d, y;
    a = *w - k; if (a < 0) a += n;
    b = a - 1; if (b < 0) b += n;
    d = buf[a] * (1.0f - f) + buf[b] * f;
    y = d - g * x;
    buf[*w] = x + g * y;
    if (++*w >= n) *w = 0;
    return y;
}
static void verb_run(void)
{
    static float vg = 1.0f;
    int i;
    vg += ((shed > 2 ? 0.0f : 1.0f) - vg) * 0.02f;
    if (shed > 2 && vg < 0.004f) return;
    const float m = sn(rv.lfo) * 7.0f, m2 = sn(rv.lfo + 0x40000000u) * 7.0f, dec = (fxm >> FX_FREEZE) & 1u ? 0.985f : rv.dec;
    rv.lfo += (uint32_t)(0.63f * PH) * B;
    for (i = 0; i < B; i += 2) {
        float x = (vs[i] + vs[i + 1]) * 0.5f, l, r, y;
        rv.hp += (x - rv.hp) * 0.045f; x -= rv.hp;           /* no lows in the plate */
        x = dly(rv_p, &rv.p, RP, x);
        rv.bw += (x - rv.bw) * 0.75f;
        x = ap(rv_a, &rv.a, RA, rv.bw, 0.75f); x = ap(rv_b, &rv.b, RB, x, 0.75f);
        x = ap(rv_c, &rv.c, RC, x, 0.625f); x = ap(rv_d, &rv.d, RD, x, 0.625f);
        l = x + dec * rv.or_; r = x + dec * rv.ol;
        y = apm(rv_e, &rv.e, RE, l, -0.7f, (float)(RE - 14) + m); y = dly(rv_f, &rv.f, RF, y);
        rv.d1 += (y - rv.d1) * rv.damp; y = ap(rv_g, &rv.g, RG, rv.d1 * dec, 0.5f); rv.ol = dly(rv_h, &rv.h, RH, y);
        y = apm(rv_i, &rv.i, RI, r, -0.7f, (float)(RI - 14) + m2); y = dly(rv_j, &rv.j, RJ, y);
        rv.d2 += (y - rv.d2) * rv.damp; y = ap(rv_k, &rv.k, RK, rv.d2 * dec, 0.5f); rv.or_ = dly(rv_l, &rv.l, RL, y);
        l = 0.6f * (tapr(rv_j, rv.j, RJ, D(266)) + tapr(rv_j, rv.j, RJ, D(2974)) - tapr(rv_k, rv.k, RK, D(1913)) + tapr(rv_l, rv.l, RL, D(1996)) -
                    tapr(rv_f, rv.f, RF, D(1990)) - tapr(rv_g, rv.g, RG, D(187)) - tapr(rv_h, rv.h, RH, D(1066)));
        r = 0.6f * (tapr(rv_f, rv.f, RF, D(353)) + tapr(rv_f, rv.f, RF, D(3627)) - tapr(rv_g, rv.g, RG, D(1228)) + tapr(rv_h, rv.h, RH, D(2673)) -
                    tapr(rv_j, rv.j, RJ, D(2111)) - tapr(rv_k, rv.k, RK, D(335)) - tapr(rv_l, rv.l, RL, D(121)));
        l *= rv.wet * vg; r *= rv.wet * vg;
        bl[i] += (rv.pl + l) * 0.5f; br[i] += (rv.pr + r) * 0.5f;
        bl[i + 1] += l; br[i + 1] += r;
        rv.pl = l; rv.pr = r;
    }
    rv.d1 = fm_flush(rv.d1); rv.d2 = fm_flush(rv.d2); rv.ol = fm_flush(rv.ol); rv.or_ = fm_flush(rv.or_); rv.hp = fm_flush(rv.hp); rv.bw = fm_flush(rv.bw);
}

/* ---- the clock, the form, the notes */
static void fx_phaser(float *l, float *r, float rate, float wet);
static float fxw;
#include "fresh.c"
#include "play.c"
#include "voices.c"

/* ---- the master: the DJ filter, the stutter and tape stop, a glue compressor, a soft limiter */
#define MN 11025                                 /* half a second at half rate */
static int16_t mb[MN * 2];
static struct { int w; float rp, rate, mix; int len, from; uint8_t on; float env, g, dj; svf_t l, r, l2, r2; float dcl, dcr, sl, sr, hl, hr, tl, tr; } ms;
#ifdef EN_HOST
static int raw_;                                 /* (the tools': the mix before the master) */
#endif
static void master_run(int32_t *o, float gain)
{
    int i;
    const int stut = (fxm >> FX_STUTTER) & 1u, tape = (fxm >> FX_TAPE) & 1u, gate = (fxm >> FX_GATE) & 1u;
    float pk = 0.0f, dj = djf ? (float)djf * 0.02f : arr_dj;
    const float dirt = (float)par[P_DIRT] * 0.01f, drv = 1.0f + dirt * dirt * 3.0f, mk = 1.0f / (1.0f + dirt * dirt * 1.35f), tilt = pf[P_COLOUR] * 0.32f, pres = ax_g.world == W_DRIFT ? 0.75f : ax_g.world == W_DUB ? 0.45f : 0.38f;
    svc_t c = {0, 0, 0, 0};
    int fm = 0;
    ms.dj += (dj - ms.dj) * 0.03f;
    if (ms.dj < -0.02f) { c = svc(18000.0f * fm_exp2f(ms.dj * 7.2f), 0.72f); fm = 1; }
    else if (ms.dj > 0.02f) { c = svc(22.0f * fm_exp2f(ms.dj * 8.2f), 0.72f); fm = 2; }
    if ((stut || tape) && !ms.on) {
        ms.on = 1; ms.from = ms.w; ms.rate = 1.0f;
        ms.len = (int)(steplen * (ax_bpm > 150.0f ? 1.0f : 0.5f) * (float)(ax_bpm > 150.0f ? 1 : 2) * 0.5f);
        ms.len = CL(ms.len, 400, MN - 64);
        ms.rp = stut ? 0.0f : 0.0f;
    } else if (!stut && !tape) ms.on = 0;
    ms.mix += ((ms.on ? 1.0f : 0.0f) - ms.mix) * 0.12f;
    for (i = 0; i < B; i++) {
        const float dg = 1.0f - duck_b[i] ;
        float l = bl[i] * dg + dl[i] + kb[i], r = br[i] * dg + dr[i] + kb[i];
        if (fm == 1) { l = sv_lp(&ms.l, &c, l); r = sv_lp(&ms.r, &c, r); }
        else if (fm == 2) { l = sv_hp(&ms.l, &c, l); r = sv_hp(&ms.r, &c, r); }
        ms.dcl += (l - ms.dcl) * 0.0030f; ms.dcr += (r - ms.dcr) * 0.0030f; l -= ms.dcl; r -= ms.dcr;   /* no DC, nothing under ~20 Hz */
#ifdef EN_HOST
        if (raw_) { o[2 * i] = (int32_t)(l * gain * 0.25f); o[2 * i + 1] = (int32_t)(r * gain * 0.25f); continue; }
#endif
        /* the desk's fixed curve: the last octave of sub held back, the top opened from ~3 kHz */
        ms.sl += (l - ms.sl) * 0.0075f; ms.sr += (r - ms.sr) * 0.0075f; l -= 0.34f * ms.sl; r -= 0.34f * ms.sr;
        ms.hl += (l - ms.hl) * 0.35f; ms.hr += (r - ms.hr) * 0.35f; l += pres * (l - ms.hl); r += pres * (r - ms.hr);
        ms.tl += (l - ms.tl) * 0.10f; ms.tr += (r - ms.tr) * 0.10f;   /* the tilt round ~700 Hz */
        l += tilt * (l - 2.0f * ms.tl) * 0.8f; r += tilt * (r - 2.0f * ms.tr) * 0.8f;
        l = sclip(l * drv * 0.70f) * mk * 1.428f; r = sclip(r * drv * 0.70f) * mk * 1.428f;
        bl[i] = l; br[i] = r;
        l = fm_fabsf(l); r = fm_fabsf(r);
        if (l > pk) pk = l;
        if (r > pk) pk = r;
    }
#ifdef EN_HOST
    if (raw_) return;
#endif
    if (!fm) { ms.l.a = ms.l.b = ms.r.a = ms.r.b = 0.0f; }
    ms.env += (pk - ms.env) * (pk > ms.env ? 0.10f : 0.006f);
    {
        const float th = 0.62f - 0.22f * (float)par[P_GLUE] * 0.01f;
        const float want = ms.env > th ? fm_powf(th / ms.env, 0.35f + 0.25f * (float)par[P_GLUE] * 0.01f) : 1.0f;
        ms.g += (want - ms.g) * 0.2f;
    }
    {
        const float mkup = 1.04f + 0.28f * (float)par[P_GLUE] * 0.01f, g = ms.g * mkup;
        float lv = 0.0f;
        static float gsm = 1.0f;                 /* the gate: open in 1.2 ms, shut in 3 (no click), rounded */
        for (i = 0; i < B; i++) {
            float l = bl[i] * g, r = br[i] * g;
            if (gate || gsm < 1.0f) {
                gsm += !gate || gate_open(i) ? 0.019f : -0.0075f; gsm = CL(gsm, 0.0f, 1.0f);
                l *= gsm * gsm * (3.0f - 2.0f * gsm); r *= gsm * gsm * (3.0f - 2.0f * gsm);
            }
            if (!(i & 1) && !ms.on) {
                mb[ms.w * 2] = (int16_t)(CL(l, -1.6f, 1.6f) * 20000.0f); mb[ms.w * 2 + 1] = (int16_t)(CL(r, -1.6f, 1.6f) * 20000.0f);
                if (++ms.w >= MN) ms.w = 0;
            }
            if (ms.mix > 0.004f) {
                int k;
                float a, b;
                k = ms.from - (stut ? ms.len : 1) + (int)ms.rp;
                if (!stut) k = ms.from - 1 - (int)((float)(MN / 2) * 0.0f) + (int)ms.rp;
                while (k < 0) k += MN;
                while (k >= MN) k -= MN;
                a = (float)mb[k * 2] * (1.0f / 20000.0f); b = (float)mb[k * 2 + 1] * (1.0f / 20000.0f);
                if (stut) { ms.rp += 0.5f; if (ms.rp >= (float)ms.len) ms.rp = 0.0f; }
                else { ms.rp -= 0.5f * ms.rate; ms.rate *= 0.99993f; if (ms.rp < -(float)(MN - 200)) ms.rate = 0.0f; a *= ms.rate; b *= ms.rate; }
                l += (a - l) * ms.mix; r += (b - r) * ms.mix;
            }
            {   /* the limiter: straight to 0.62, then bent under 0.985 */
                const float al = fm_fabsf(l), ab = fm_fabsf(r);
                if (al > 0.62f) l = (l > 0 ? 1.0f : -1.0f) * (0.62f + 0.365f * fm_tanhf((al - 0.62f) * 2.74f));
                if (ab > 0.62f) r = (r > 0 ? 1.0f : -1.0f) * (0.62f + 0.365f * fm_tanhf((ab - 0.62f) * 2.74f));
            }
            if (!(i & 3)) { ax_scope[ax_scope_w & 255u] = (l + r) * 0.5f; ax_scope_w++; }
            lv += l * l + r * r;
            o[2 * i] = (int32_t)(l * gain); o[2 * i + 1] = (int32_t)(r * gain);
        }
        ax_level += (fm_sqrtf(lv * (0.5f / (float)B)) - ax_level) * 0.05f;
    }
}

void en_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    const float gain = (float)gain_q12 * (8388000.0f / 4096.0f);
    uint32_t at;
    drain();
    shedding();
    control();
    for (at = 0; at < n; at += B) {
        int i;
        for (i = 0; i < B; i++) bl[i] = br[i] = dl[i] = dr[i] = es[i] = vs[i] = 0.0f;
        clock_run();
        kick_run();
        voices_run();
        atmos_run(ax_world_now);
        sampler();
        for (i = 0; i < B; i++) if (kick_es > 0.0f) { es[i] += kb[i] * kick_es; }
        fxw += ((shed ? 0.0f : 1.0f) - fxw) * 0.02f;
        fx_rumble(0.74f * lay_g[L_KICK] * fxw);
        if (fxw > 0.01f && ax_world_now == W_DRIFT) fx_shimmer(0.55f * fxw);
        echo_run(ax_world_now);
        if (fxw > 0.01f && ax_world_now == W_DRIFT) fx_grains(0.8f * fxw);
        if (fxw > 0.01f && ax_world_now == W_DUB) fx_spring(0.9f * fxw);
        verb_run();
        master_run(out + 2u * at, gain);
    }
}

COLD void en_init(void)
{
    int i;
    for (i = 0; i <= 1024; i++) sint[i] = fm_sin_turns((float)i * (1.0f / 1024.0f));
    for (i = 0; i < 256; i++) {
        const float y = (float)(i - 128) * (1.0f / 127.0f), a = fm_fabsf(y);
        const float m = (fm_exp2f(a * 8.0f) - 1.0f) * (1.0f / 255.0f);
        mu[i] = y < 0.0f ? -m : m;
    }
    for (i = 0; i < NP; i++) { par[i] = AX_P[i].def; pf[i] = ((float)par[i] - 50.0f) * 0.02f; }
    ec.t = ec.tt = 8000.0f; ec.lpc = 0.4f;
    rv.damp = 0.6f; rv.dec = 0.6f;
    ms.g = 1.0f; ms.env = 0.0f;
    wt_init();
    song_init();
}
