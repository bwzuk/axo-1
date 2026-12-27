/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's player (part of axo.c): the clock, the form (sections, builds, drops, fills), evolution, and
 * turning the genes into notes. */
static genome_t home, nextg, hist[8];
#define NPAST 8
static EN_POOL genome_t past[NPAST];              /* the tunes heard, as they were left (the last: this one) */
static volatile uint8_t past_n, past_at;
static int8_t pend_at = -1;                      /* the next one is this one of them */
COLD int ax_past(int d, int *w, int *number)
{
    const int i = past_at + d;
    if (i < 0 || i >= past_n) return 0;
    *w = past[i].world; *number = past[i].seed;
    return 1;
}
static uint8_t hist_n, live_rec, start_req, pend_world, pend_goto = 0xFF, ext_on;
static int djf;
static float steplen = 5000.0f, left_ = 0.0f, arr_dj, duck_b[B], kick_es, filt_arr;
static uint32_t stepn, bar, row, sec_bar, sec_bars, cycles;
static uint8_t gap, fill, fill_kind, live_n[3];
static uint32_t live_until[NL];                  /* a layer played by hand rests its part till this step */
static uint32_t locks;
static uint8_t mixing;                          /* the next tune's drums are already in */
static uint8_t hole;                            /* the bass rests: the end of sixteen bars */
static float gs[NG];                            /* the timbre genes, gliding */
static uint16_t fon, foff;                       /* forced on, off */
static float drift[4], drift_t[4];               /* slow wanders: the bass's, chord's, lead's filters, the space */
#define NEV 48
typedef struct { int t, gate; float vel, x; uint8_t type, l; int8_t deg; uint8_t f; } ev_t;
static ev_t evq[NEV];
enum { E_NONE, E_KICK, E_SMP, E_BASS, E_LEAD, E_CHORD, E_CRIT, E_ARP, E_OFF };
#ifdef AX_LOG                                    /* the tests' ear: step, kind, a lead's length and layer and degree, note */
static int32_t ax_log[1 << 18]; static int ax_logn;
static int note_bass(int deg);
static int note_lead(int deg);
static void logit(int type, int l, int deg) { if (ax_logn < 1 << 16) { int32_t *q = ax_log + 4 * ax_logn++; q[0] = (int32_t)stepn; q[1] = type; q[2] = l << 8 | (deg & 255); q[3] = type == E_BASS ? note_bass(deg) : type == E_LEAD ? note_lead(deg) : type == E_ARP ? (int)(ax_chord[0] | ax_chord[1] << 8 | ax_chord[2] << 16) | ax_chord[3] << 24 : 0; } }
#else
#define logit(a, b, c) (void)0
#endif
static void ev(int type, int l, float t, float vel, int deg, int gate, float x, int f)
{
    int i;
    logit(type, l | (type == E_LEAD ? (int)((float)gate / steplen + 0.5f) << 8 : 0), deg);
    for (i = 0; i < NEV; i++)
        if (!evq[i].type) {
            evq[i].type = (uint8_t)type; evq[i].l = (uint8_t)l; evq[i].t = (int)t; evq[i].vel = vel; evq[i].deg = (int8_t)deg;
            evq[i].gate = gate; evq[i].x = x; evq[i].f = (uint8_t)f;
            return;
        }
}
static const row_t *form(void) { return &fm[row]; }
static int cur_scale(void) { return par[P_SCALE] ? par[P_SCALE] - 1 : ax_g.scale; }
static int cur_key(void) { return par[P_KEY] ? par[P_KEY] - 1 : ax_g.key; }
static int bass_root(void) { return 28 + (cur_key() + 8) % 12; }         /* E1 .. Eb2 */
COLD static void midi(int ch_, int note, int vel) { if (par[P_MIDI]) en_midi_out((uint32_t)((vel ? 0x90 : 0x80) | ch_), (uint32_t)(note & 127), (uint32_t)vel); }

/* ---- the chord: a stack on the degree, each voice taken to the octave nearest where it was */
static int cur_deg;
static float vpos[4] = {55, 60, 64, 69};
/* where the chords move: of all the ways to lay the four notes out, the one nearest the last, open at the bottom, with no
 * two notes rubbing. The bass has the root, so the hand need not */
COLD static void chord_voice(int deg, int ext, int sc, int key)
{
    static const int8_t ST[5][4] = {{0, 2, 4, 6}, {0, 2, 4, 7}, {0, 2, 4, 6}, {2, 4, 6, 8}, {0, 3, 4, 6}}, SEV[4] = {4, 6, 8, 10};
    int pc_[4], c, k, j, low = 1 << 20, best[4] = {55, 60, 64, 69};
    for (k = 0; k < 4; k++) {
        int st = deg == 6 && ext >= 2 ? SEV[k] : ST[ext][k];
        const int iv = ax_semi(sc, deg + st) - ax_semi(sc, deg);
        if (iv == 13 || (iv == 6 && st == 4)) st = 7;
        pc_[k] = (key + ax_semi(sc, deg + st)) % 12;
    }
    for (c = 0; c < 81; c++) {
        int n[4], q = c, cost = 0;
        for (k = 0; k < 4; k++) { n[k] = 48 + pc_[k] + 12 * (q % 3); q /= 3; }
        for (k = 1; k < 4; k++) for (j = k; j && n[j] < n[j - 1]; j--) { const int t = n[j]; n[j] = n[j - 1]; n[j - 1] = t; }
        for (k = 0; k < 4; k++) { const int d = n[k] - (int)vpos[k], h = n[k] - (54 + 5 * k); cost += (d < 0 ? -d : d) * 3 + (h < 0 ? -h : h); }
        if (n[0] < 52) cost += (52 - n[0]) * 8;
        if (n[3] > 74) cost += (n[3] - 74) * 8;
        for (k = 0; k < 3; k++) { const int d = n[k + 1] - n[k]; if (d < 2) cost += d ? 40 : 60; if (d < 3 && k == 0) cost += 16; if (d > 9) cost += (d - 9) * 6; }
        if (n[0] < 56 && n[1] - n[0] < 5) cost += 14;
        if (n[3] - n[0] > 17) cost += (n[3] - n[0] - 17) * 5;
        if (cost < low) { low = cost; for (k = 0; k < 4; k++) best[k] = n[k]; }
    }
    for (k = 0; k < 4; k++) { ax_chord[k] = (uint8_t)best[k]; vpos[k] = (float)best[k]; }
    ax_chord_n = 4;
    ax_chord_root = (uint8_t)((key + ax_semi(sc, deg) + 120) % 12);
    swarm_leave();
}
COLD static void chord_make(int deg)
{
    static const int8_t STACK[5][4] = {{0, 2, 4, 7}, {0, 2, 4, 7}, {0, 2, 4, 6}, {2, 4, 6, 8}, {0, 3, 4, 6}};
    const int ext = par[P_CCOL] ? par[P_CCOL] : ax_g.cext, sc = cur_scale(), key = cur_key();
    int k, j, notes[4];
    cur_deg = deg;
    if (ax_g.world != W_TECHNO) { chord_voice(deg, ext, sc, key); return; }
    for (k = 0; k < 4; k++) {
        int st = STACK[ext][k];
        const int d0 = ax_g.par ? 0 : deg, iv = ax_semi(sc, d0 + st) - ax_semi(sc, d0);
        if (iv == 13 || (iv == 6 && st == 4)) st = 7;        /* no flat ninth, no flat fifth: the root instead */
        int m = 48 + key + (ax_g.par ? ax_semi(sc, st) + ax_semi(sc, deg) : ax_semi(sc, deg + st));
        const float home_ = 54.0f + 5.0f * (float)k;
        const float want = vpos[k] * 0.6f + home_ * 0.4f;
        while ((float)m > want + 6.0f) m -= 12;
        while ((float)m < want - 6.0f) m += 12;
        for (j = 0; j < k; j++) if (notes[j] == m) m += 12;
        notes[k] = m;
        vpos[k] = (float)m;
    }
    for (k = 0; k < 4; k++) ax_chord[k] = (uint8_t)notes[k];
    ax_chord_n = 4;
    ax_chord_root = (uint8_t)((key + ax_semi(sc, deg) + 120) % 12);
}
/* a degree over the chord's root: in the scale, or (chords moved in parallel) in the chord's own transposition of it */
static int over(int root, int deg) { const int sc = cur_scale(); return ax_g.par ? ax_semi(sc, root) + ax_semi(sc, deg) : ax_semi(sc, root + deg); }
static int note_bass(int deg)
{
    int m = bass_root() + over(cur_deg > 4 ? cur_deg - 7 : cur_deg, deg) + 12 * (par[P_BOCT] - 1);
    while (m < 26) m += 12;
    while (m > 86) m -= 12;                      /* (a key at the top of somebody's piano) */
    return m;
}
static int lead_root(void) { return 0; }      /* a song's hook stays put while the chords move under it */
static const int8_t LOCT[19] = {0, 24, 24, 36, 36, 36, 24, 36, 36, 36, 36, 36, 36, 24, 24, 24, 24, 24, 24};
static int lead_snd(void) { return par[P_LSND] ? par[P_LSND] : ax_g.lsnd; }
static int note_lead(int deg)
{
    int m = bass_root() + LOCT[lead_snd()] + over(lead_root(), deg) + 12 * (par[P_LRNG] - 1);
    while (m > 96) m -= 12;
    return m;
}

/* ---- movement. What a lead's sound does by itself while the notes repeat: its filter takes a path a few bars long and a
 * quicker pulse on top, and the sound turns into something else and back, slower than the phrases. Once a render block */
static float arc_;
COLD static void motion(void)
{
    static const float FAR[NW] = {.95f, 1.15f, 1.35f, .95f, 1.20f, 1.15f};
    static const uint8_t BARS[7] = {1, 2, 4, 8, 16, 32, 12}, PER[6] = {3, 4, 6, 8, 12, 16}, MB[5] = {8, 12, 16, 24, 32};
    static float cut_[2];
    const float in = CL(1.0f - left_ / steplen, 0.0f, 1.0f), q = (float)(sec_bar * 16u + ((stepn - 1u) & 15u)) + in, all = (float)((bar & 1023u) * 16u + ((stepn - 1u) & 15u)) + in;
    int k;
    for (k = 0; k < 2; k++) {
        const uint8_t *m = ax_g.mot[k];
        const float mk = 1.0f + pf[k ? P_AMOT : P_LMOT], far_ = FAR[ax_g.world] * (0.45f + 0.0075f * (float)m[4]) * mk;
        const int shape = !k && par[P_LSHP] ? par[P_LSHP] - 1 : m[0];
        float x = q / (16.0f * (float)BARS[!k && par[P_LSPD] ? par[P_LSPD] - 1 : m[1]]), c, w, o;
        x -= (float)(int)x;
        switch (shape) {
        case 0: { const float y = CL(x * 1.12f, 0.0f, 1.0f); c = y * y * (3.0f - 2.0f * y) * 2.0f - 1.0f; } break;      /* it opens, and starts again shut */
        case 1: c = -sn((uint32_t)(x * 65535.0f) * 65536u + 0x40000000u); break;
        case 2: c = (float)(ax_hash((uint32_t)((int)(q * 0.25f) & 15) * 31u + ax_g.raw + (uint32_t)k) & 255u) * (1.0f / 127.5f) - 1.0f; break;      /* another place each beat, the same sixteen */
        default: c = 0.65f * sn((uint32_t)(x * 65535.0f) * 65536u) + 0.35f * sn((uint32_t)((all / 80.0f - (float)(int)(all / 80.0f)) * 65535.0f) * 65536u); break;      /* a tide, and another that takes five bars */
        }
        w = q / (float)PER[m[2] % 6];
        w = sn((uint32_t)((w - (float)(int)w) * 65535.0f) * 65536u) * (float)m[3] * 0.0065f * mk * (0.35f + 0.65f * x);      /* the pulse grows through the path */
        o = (c > 0.0f ? c * 1.25f : c * 0.70f) * far_ + w;
        cut_[k] += (o - cut_[k]) * 0.22f;
        x = all / (16.0f * (float)MB[m[5] % 5]); x -= (float)(int)x;
        x = 0.5f + 0.5f * mk * (-sn((uint32_t)(x * 65535.0f) * 65536u + 0x40000000u) * 0.86f + 0.30f * w) + pf[k ? P_AMRP : P_LMRP] * 0.6f;
        ax_move[k][0] = CL(cut_[k] * 0.6f, -1.0f, 1.0f);
        ax_move[k][1] = ax_move[k][1] + (CL(x, 0.0f, 1.0f) - ax_move[k][1]) * 0.15f;
    }
    arc_ = cut_[0];
    if (ax_g.world != W_TECHNO && cut_[1] > 1.6f) cut_[1] = 1.6f;
    ax_move[1][0] = CL(cut_[1] * 0.6f, -1.0f, 1.0f);
}
/* ---- sounds from genes and knobs, once a render block */
COLD static void line_tone(tone_t *t, int snd, int k, float cut, int res, int dec, float en)      /* the lead's (k 0), the arp's */
{
    const float mo = ax_move[k][1], u = mo * 2.0f - 1.0f, soft = LP[snd].air > 0.0f && snd < 13 ? 0.70f : 1.0f;      /* what sings changes less */
    patch_t *p = &t->p;
    *p = LP[snd];
    t->mo = mo; t->pw = 0;
    switch (p->wave) {                           /* what turning means, for each kind of sound */
    case WV_SAW3: p->det *= fm_exp2f(u * soft * 0.9f); p->drv *= fm_exp2f(u * soft * 0.5f); break;
    case WV_SQ: case WV_PWM: t->pw = (uint32_t)(mo * soft * 0.30f * 65535.0f) << 16; break;
    case WV_FM: p->fmi *= fm_exp2f(u * 0.9f); break;
    case WV_EP: p->fmd *= fm_exp2f(u); p->fmi = 0.75f * mo; break;      /* the tine rings on, and lets go */
    case WV_ACID: p->fmr = 1.0f + mo; p->fmi *= fm_exp2f(u * 0.5f); break;
    case WV_SQL: p->fmi *= fm_exp2f(u * 1.2f); break;
    default: break;
    }
    t->cut = p->cut + cut + en * 1.1f + ax_move[k][0] * (1.0f / 0.6f) * (soft < 1.0f ? 0.85f : 1.0f) + filt_arr;
    {   /* the resonance climbs as a build does, and a little as the filter opens */
        const float r = CL(p->res + ((float)res - 50.0f) * 0.004f + pf[k ? P_ARES : P_LRES] * 0.4f + soft * (0.20f * rise + 0.10f * ax_move[k][0]), 0.0f, 0.965f);
        t->k = 2.0f - 1.88f * r;
        if (p->wave == WV_ACID) p->res = CL(p->res + soft * 0.05f * ax_move[k][0], 0.0f, 0.99f);
    }
    t->drv = p->drv;
    t->lfo_d = p->lfo * (0.6f + 0.6f * (1.0f + pf[k ? P_AMOT : P_LMOT]));
    t->dec = fm_exp2f(pf[k ? P_ADEC : P_LDEC] * 1.8f + ((float)dec - 50.0f) * 0.014f);
    t->wide = p->wide; t->rel = p->rel > 0.0f ? p->rel : 0.0022f;
    t->lph += (uint32_t)(4294967296.0f / (p->lfn * steplen)) * 256u;
}
COLD static void tones(void)
{
    const int bs = par[P_BSND] ? par[P_BSND] : ax_g.bsnd, cs = par[P_CSND] ? par[P_CSND] : ax_g.csnd;
    const float col = pf[P_COLOUR] * 0.9f, en = ax_energy - 0.72f;
    const float mv = 0.25f + 0.0095f * (float)par[P_EVOLVE];
    float arc = 0.0f;                            /* a song's long breath: the filters open and close once in 32 bars */
    int i;
    for (i = 0; i < NG; i++) gs[i] += ((float)ax_g.g[i] - gs[i]) * 0.0006f;
    arc = -sn((uint32_t)(((sec_bar & 31u) * 16u + (stepn & 15u)) << 23) + 0x40000000u) * (ax_g.world == W_TECHNO ? 0.75f : 0.35f) * mv * 1.5f;
    motion();
    tb.p = BP[bs];
    tb.cut = tb.p.cut + (gs[G_BCUT] - 50.0f) * 0.016f + pf[P_BCUT] * 2.4f + col * 0.6f + en * 0.7f + drift[0] * mv * 0.6f + 0.4f * filt_arr;
    {
        const float res = CL(tb.p.res + (gs[G_BRES] - 50.0f) * 0.003f, 0.0f, 0.96f);
        tb.k = 2.0f - 1.86f * res;
    }
    tb.drv = tb.p.drv * fm_exp2f(pf[P_BDRV] * 1.3f);
    tb.lfo_d = tb.p.lfo * (1.0f + pf[P_BMOT] * (pf[P_BMOT] > 0.0f ? 2.0f : 1.0f));
    tb.dec = fm_exp2f(pf[P_BLEN] * 1.2f + (gs[G_BDEC] - 50.0f) * 0.010f);
    tb.wide = tb.p.wide; tb.rel = 0.0035f;
    tb.lph += (uint32_t)(4294967296.0f / (tb.p.lfn * steplen)) * 256u;
    line_tone(&tl, lead_snd(), 0, (gs[G_LCUT] - 50.0f) * 0.020f + pf[P_LCUT] * 2.4f + col, (int)gs[G_LRES], (int)gs[G_LDEC], en);
    line_tone(&ta, par[P_ASND] ? par[P_ASND] : ax_g.arp.snd, 1, ((float)ax_g.arp.cut - 50.0f) * 0.020f + pf[P_ACUT] * 2.4f + col, ax_g.arp.res, ax_g.arp.dec, en);
    ch.cp = CP[cs];
    ch.cut = ch.cp.cut + (gs[G_CCUT] - 50.0f) * 0.022f + pf[P_CCUT] * 2.6f + col + en * 1.4f + arc * 0.8f + filt_arr;
    {
        const float res = CL(ch.cp.res + (gs[G_CRES] - 50.0f) * 0.004f, 0.0f, 0.94f);
        ch.k = 2.0f - 1.86f * res;
    }
    ch.lfo_d = ch.cp.lfo * (1.0f + pf[P_CMOT] * (pf[P_CMOT] > 0.0f ? 1.6f : 1.0f));
    ch.wide = (float)par[P_CWID] * 0.0125f;
    if (ch.wide > 1.0f) ch.wide = 1.0f;
    ch.lph += (uint32_t)(4294967296.0f / (56.0f * steplen)) * 256u;
}
/* the faders: who plays now. trims: each layer's level to sit at 0 dB in the balance table */
static const float TRIM[NL] = {.55f, .50f, .46f, .46f, .50f, .62f, .40f, .72f, .36f};
static uint32_t dens_hash(int l, int s) { return ax_hash((uint32_t)(s + l * 64 + ax_g.seed * 1024)) % 100u; }
static int half_(void) { return sec_bar * 2u >= sec_bars; }
static void audience(void)
{
    const row_t *r = form();
    uint32_t m = half_() ? r->m1 : r->m0;
    const int role = ax_g.arp.role, arp_ = role && (r->part >> (2 * role + half_()) & 1u);
    static const uint8_t THR[NL] = {4, 22, 10, 34, 8, 0, 28, 0, 30};
    const int e = par[P_ENERGY];
    uint32_t a = 0;
    int l;
    if (ax_g.hook && (m & LD)) m |= C_;
    if (arp_) { if (role == 2 && (r->sec == SEC_GROOVE || r->sec == SEC_BUILD)) m &= ~(uint32_t)LD; m |= 1u << L_ARP; }      /* the arp has the floor */
    for (l = 0; l < NL; l++) {
        int on = (m >> l) & 1;
        if (e < THR[l]) on = 0;
        if (e > 84 && r->sec != SEC_BREAK && r->sec != SEC_BUILD && r->sec != SEC_INTRO && (l != L_ARP || role)) on = 1;
        if (gap && l != L_ATMOS && l != L_CHORD) on = 0;
        if (hole && l == L_BASS) on = 0;
        if (l == L_KICK && (((fxm >> FX_NOKICK) & 1u) || (fill_kind == 1 && fill))) on = 0;
        if ((fon >> l) & 1) on = !(gap && l == L_KICK);
        if ((foff >> l) & 1) on = 0;
        if (l == L_BASS && ((fxm >> FX_NOKICK) & 1u)) on = 0;
        if (live_until[l] > stepn && l >= L_BASS) on = 1;
        if (on) a |= 1u << l;
    }
    if (!ax_playing) a = 0;
    ax_audible = (uint16_t)a;
    for (l = 0; l < NL; l++) {
        const float v = (float)par[l == L_ARP ? P_VOL8 : P_VOL0 + l] * (1.0f / 70.0f);
        float g = v * v * TRIM[l] * (float)WD[ax_g.world].mix[l] * 0.01f;
        if (l == L_ARP && role != 2 && ((a >> L_LEAD) & 1u)) g *= 0.76f;      /* it backs the lead */
        if (l == L_SNARE || l == L_HAT) g *= 1.0f + 0.35f * pf[l == L_HAT ? P_HATS : P_PUNCH];
        lay_t[l] = ((a >> l) & 1) || (live_until[l] > stepn) ? g : l >= L_CHORD || l == L_BASS ? 0.0f : g;
    }
}
static void control(void)
{
    int l;
    const world_t *w = &WD[ax_g.world];
    const row_t *r = form();
    const float pos = sec_bars ? ((float)sec_bar + (float)(stepn & 15u) * 0.0625f) / (float)sec_bars : 0.0f;
    const float tens = (float)par[P_TENS] * 0.01f;
    float bpm = par[P_TEMPO] ? (float)par[P_TEMPO] : (float)ax_g.bpm;
    float want;
    if (bpm < 50.0f) bpm = 50.0f;
    if (ext_on && ax_bpm > 40.0f) bpm = ax_bpm;
    else ax_bpm = bpm;
    steplen = EN_SR * 15.0f / bpm;
    want = ((float)r->e0 + ((float)r->e1 - (float)r->e0) * pos) * 0.01f + ((float)par[P_ENERGY] - 60.0f) * 0.0045f;
    ax_energy += (CL(want, 0.05f, 1.1f) - ax_energy) * 0.05f;
    /* a build: the lows thin out, the filters open, the riser climbs. A break: it starts under water */
    rise = r->sec == SEC_BUILD && ax_playing ? pos : 0.0f;
    ax_rise = rise;
    {
        const float wr = ax_g.world == W_DUB || ax_g.world == W_DRIFT ? 0.45f : 1.0f;
        const float held = (fxm >> FX_RISER) & 1u ? 1.0f : 0.0f;
        static float hr;
        hr = held > 0.0f ? hr + (1.0f - hr) * 0.006f : hr * 0.9f;
        if (hr > rise) rise = hr;
        want = gap ? 0.0f : rise > 0.01f ? (hr > 0.02f ? 1.0f : wr * tens * 1.5f) : 0.0f;
        riseg += (want - riseg) * 0.08f;
        arr_dj = r->sec == SEC_BUILD ? pos * pos * 0.42f * tens * wr : r->sec == SEC_BREAK && pos < 0.3f ? -(0.3f - pos) * 0.75f * tens : 0.0f;
        if (hr > 0.02f && arr_dj < hr * 0.3f) arr_dj = hr * 0.3f;
        filt_arr = r->sec == SEC_BUILD ? pos * 1.5f * tens : r->sec == SEC_BREAK ? -0.5f + pos : 0.0f;
    }
    for (l = 0; l < 4; l++) {                    /* slow wanders, a new place every few seconds */
        if ((ar() & 0x3FFu) == 0u) drift_t[l] = arf() * 2.0f - 1.0f;
        drift[l] += (drift_t[l] - drift[l]) * 0.0016f;
    }
    audience();
    for (l = 0; l < NL; l++) {
        const float k = lay_t[l] < lay_g[l] ? (l >= L_CHORD ? 0.030f : l == L_BASS ? 0.20f : 0.9f) : l >= L_CHORD ? 0.035f : 0.9f;
        lay_g[l] += (lay_t[l] - lay_g[l]) * k;
        ax_glow[l] *= l >= L_BASS ? 0.965f : 0.93f;
    }
    tones();
    {   /* the space */
        static const uint8_t ET[8] = {3, 1, 2, 3, 4, 5, 6, 8};
        const float sp = pf[P_SPACE];
        int t = par[P_ETIME] ? ET[par[P_ETIME]] : w->etime;
        float tt = (float)t * steplen * 0.5f;
        while (tt > (float)(EN_ - 64)) tt *= 0.5f;
        ec.tt = tt;
        ec.fbt = CL((float)w->efb * 0.01f + pf[P_EFB] * 0.45f + sp * 0.12f + ec.throw_ * 0.18f, 0.0f, 1.04f);
        ec.lpc = CL(0.42f + pf[P_COLOUR] * 0.15f + drift[3] * 0.16f + (ax_g.world == W_PSY || ax_g.world == W_DNB ? 0.16f : 0.0f), 0.12f, 0.8f);
        want = (float)w->echo * 0.0135f * (1.0f + pf[P_ECHO]) * (1.0f + 0.7f * sp);
        ec.wet += (want - ec.wet) * 0.05f;
        want = (float)w->verb * 0.0215f * (1.0f + pf[P_VERB]) * (1.0f + 0.8f * sp) * (r->sec == SEC_BREAK ? 1.35f : 1.0f);
        rv.wet += (want - rv.wet) * 0.03f;
        rv.dec = CL(0.30f + (float)w->vsize * 0.0062f + pf[P_VSIZE] * 0.25f + sp * 0.06f, 0.1f, 0.965f);
        rv.damp = 0.62f + pf[P_COLOUR] * 0.22f;
        ec.throw_ *= 0.985f;
        if (fxm & 1u) ec.throw_ = 1.0f;
    }
    kick_es = (fxm & 1u) ? 0.0f : 0.0f;
    {
        const int kl = bass_root();
        key_low = note_hz((float)(kl > 35 ? kl - 5 : kl) + pf[P_TUNE]);
    }
    ax_duck = duck;
    ax_row = (uint8_t)row; ax_sec = r->sec; ax_sec_bar = sec_bar; ax_sec_bars = sec_bars; ax_bar = bar; ax_stepn = stepn;
    ax_locks = (uint16_t)locks; ax_forced_on = fon; ax_forced_off = foff; ax_filling = fill;
}

/* ---- evolution */
static void mark(int l, int kind) { ax_mut_layer = (int8_t)l; ax_mut_kind = (uint8_t)kind; BARRIER(); ax_mut_n++; }
COLD static void remember(void)
{
    if (hist_n == 8) { int i; for (i = 0; i < 7; i++) hist[i] = hist[i + 1]; hist_n = 7; }
    hist[hist_n++] = ax_g;
}
COLD static void evolve(int hits)
{
    int k, l = 0, tries;
    pen++; rg = ar() | 1u;
    remember();
    for (k = 0; k < hits; k++) {
        for (tries = 0; tries < 12; tries++) {
            static const uint8_t SONGP[2][6] = {{L_LEAD, L_LEAD, L_CHORD, L_BASS, L_LEAD, L_BASS}, {L_HAT, L_PERC, L_SNARE, L_HAT, L_PERC, L_ATMOS}};
            l = ax_g.arp.role && pc(30) ? L_ARP : SONGP[k & 1][ri(6)];
            if (!((locks >> l) & 1u)) break;
        }
        if (tries == 12) return;
        mark(l, song_vary(&ax_g, &home, l));
        ax_g.gen++;
    }
}
COLD static void sec_enter(void)
{
    const row_t *r = form();
    static const uint8_t MUL[3] = {1, 2, 4};
    sec_bar = 0;
    sec_bars = (uint32_t)(r->bars * MUL[par[P_FLEN]]) / 2u;
    if (sec_bars < 2u) sec_bars = 2u;
    if ((r->sec == SEC_DROP || r->sec == SEC_PEAK) && ax_g.world != W_DRIFT) {
        ev(E_SMP, L_ATMOS, 0, .55f, S_CRASH, 0, 0, 1);
        boom = 0.45f + 0.004f * (float)par[P_TENS]; boom_p = 60.0f; boom_ph = 0;
    } else if (r->sec == SEC_BREAK) {
        ec.throw_ = 1.0f;
        ev(E_SMP, L_ATMOS, 0, .38f, S_CRASH, 0, -3, 1);
    }
}
COLD static int deal(int w) { return mode_ != AX_PICKED && ready[w][0] ? ready[w][0] : ax_deal(w, deal_at[w], 1); }
COLD void ax_dice(uint32_t r) { deck = r; luck = (uint16_t)(ax_hash(r + 77u) | 1u); if (r) ars = ax_hash(r ^ 0x5bd1e995u) | 1u; }
COLD static void adopt(const genome_t *g, int fresh)
{
    int i;
    if (g->world != ax_g.world) for (i = 0; i < NG; i++) gs[i] = (float)g->g[i];
    if (past_n) past[past_at] = home;            /* what was heard is kept as it was left */
    if (pend_at >= 0) past_at = (uint8_t)pend_at;
    else {
        if (past_n) past_at++;
        if (past_at == NPAST) { for (i = 0; i < NPAST - 1; i++) past[i] = past[i + 1]; past_at--; }
        past_n = (uint8_t)(past_at + 1);
    }
    pend_at = -1;
    ax_g = *g; home = *g; past[past_at] = *g;
    hist_n = 0; mixing = 0;
    make_form(g->world, deck ? ar() | 1u : 0u);
    ax_world_now = g->world; ax_seed_now = g->seed;
    if (g->seed < NBEST) deal_at[g->world] = g->seed;
    if (fresh) { locks = 0; }
    for (i = 0; i < 4; i++) ax_prog[i] = ax_g.prog[i];
    chord_make(ax_g.prog[0]);
}
COLD static void new_tune(int w, int seed)
{
    pen++; grow(&nextg, w, seed);
    adopt(&nextg, 1);
}
/* a DJ's way out of a song: eight bars before it ends the next one's drums come in, and the tempo leans over; its key is
 * the old one or a fifth away. The rest changes hands on the section line */
COLD static void mix_in(void)
{
    static const uint8_t NEAR[4] = {0, 0, 5, 7};
    int l;
    pen++; grow(&nextg, ax_g.world, deal(ax_g.world));
    nextg.key = (uint8_t)((ax_g.key + NEAR[ar() & 3u]) % 12);
    for (l = 0; l < 4; l++) if (!((locks >> l) & 1u)) ax_g.d[l] = nextg.d[l];
    memcpy(ax_g.smp, nextg.smp, 4);
    mixing = 1;
}
COLD static void row_find(int sec)
{
    uint32_t k;
    for (k = 1; k <= ax_rows; k++) {
        const uint32_t i = (row + k) % ax_rows;
        if (fm[i].sec == sec) { row = i; return; }
    }
}
COLD static void bar_start(void)                 /* everything that is decided on a bar line */
{
    int e = par[P_EVOLVE];
    const int was_gap = gap;
    gap = 0; fill = 0; fill_kind = 0; hole = 0;
    if (start_req) { start_req = 0; sec_enter(); }
    else if (pend_world) {
        pend_world = 0;
        adopt(&nextg, 1);
        row = 0; row_find(ax_g.world == W_DRIFT ? SEC_GROOVE : SEC_DROP);             /* browsing the worlds: each shows itself at once */
        sec_enter();
    } else if (pend_goto != 0xFF) { row_find(pend_goto); pend_goto = 0xFF; ax_sec_next = 0xFF; sec_enter(); }
    else {
        if (++sec_bar >= sec_bars) {
            if (par[P_HOLD]) sec_bar = sec_bars / 2u;
            else {
                if (++row >= ax_rows) {
                    row = 1; cycles++;
                    if (!par[P_JOUR]) make_form(ax_g.world, deck ? ar() | 1u : 0u);      /* it stays, and is told another way */
                    if (par[P_JOUR]) {
                        int w = ax_g.world;
                        if (mixing) { adopt(&nextg, 1); goto mixed; }
                        if (par[P_JOUR] == 2) w = (w + 1) % NW;
                        if (par[P_JOUR] == 3) w = (w + 1 + (int)(ar() % (NW - 1))) % NW;
                        new_tune(w, deal(w));
                    mixed:
                        ax_world_next = (uint8_t)w;
                    }
                }
                sec_enter();
            }
        }
    }
    (void)was_gap;
    /* the chords move */
    {
        static const uint8_t HB[6] = {4, 1, 2, 4, 8, 16};
        const int hb = HB[par[P_CBARS] ? par[P_CBARS] : ax_g.cbars], bpart = form()->part & 1;
        const int at = (int)((sec_bar * 2u / (uint32_t)hb) % ax_g.nprog);          /* the loop starts with the section: a drop lands on its first chord */
        int i;
        for (i = 0; i < 4; i++) ax_prog[i] = bpart ? ax_g.progb[i] : ax_g.prog[i];
        if (hb == 4 && (sec_bar & 7u) == 7u && ax_g.turn[bpart] >= 0) ax_prog[3] = ax_g.turn[bpart];
        ax_chord_at = (uint8_t)at;
        if (live_until[L_CHORD] <= stepn && live_until[L_ARP] <= stepn) chord_make(ax_prog[at]);
    }
    {                                            /* a song: on the phrase, from the tune as written, and out with a mix */
        static const uint8_t EV[2][5] = {{32, 16, 16, 8, 4}, {16, 16, 8, 8, 4}};
        const uint32_t every = EV[ax_g.world >= W_PSY && ax_g.world <= W_ELECTRO][e < 20 ? 0 : e < 40 ? 1 : e < 65 ? 2 : e < 88 ? 3 : 4];
        if (e > 0 && sec_bar && sec_bar % every == 0u) evolve(e < 25 ? 1 : e < 80 ? 2 : 4);
        if (row == ax_rows - 1u && sec_bars - sec_bar == (sec_bars > 8u ? 8u : 4u) && par[P_JOUR] == 1 && !par[P_HOLD] && !mixing) mix_in();
        if (mixing && nextg.bpm != ax_g.bpm) {
            const int d = nextg.bpm - ax_g.bpm, by = away(d, -(int)(sec_bars - sec_bar), (int)(sec_bars - sec_bar)) ? 2 : 1;      /* in time for the change */
            ax_g.bpm = (uint8_t)(ax_g.bpm + (d > 0 ? by : -by));
        }
    }
    /* the phrase's last bar: a fill, or the breath before a drop */
    {
        const row_t *r = form(), *nx = &fm[row + 1u < ax_rows ? row + 1u : 1u];
        const int last = sec_bar + 1u == sec_bars;
        if (r->sec == SEC_BUILD && last && par[P_TENS] > 25 && (nx->sec == SEC_DROP || nx->sec == SEC_PEAK)) fill = 2;   /* the gap comes on beat 4 */
        else if (ax_g.world != W_DRIFT) {        /* a fill says something when it is rare */
            const uint32_t ln = ax_g.world <= W_TECHNO ? 15u : 7u;
            if ((last || (sec_bar & ln) == ln) && r->sec != SEC_BREAK && r->sec != SEC_INTRO && par[P_TENS] > 5) fill = 1;
        }
    }
}

/* ---- a sixteenth */
static int hz_gate(float steps) { return (int)(steps * steplen); }
static float human(int l) { return ((float)(ax_hash(stepn * 31u + (uint32_t)l) & 255u) * (1.0f / 255.0f) - 0.5f); }
/* the lead's sixteenth: a melody, a riff or a loop */
COLD static void lead_step(uint32_t at, float sw)
{
    const int slot = (int)(sec_bar / 2u & 3u), sung = ax_g.sung, say = sung ? ax_g.form >> (2 * slot) & 3 : ax_g.altn[1] && (sec_bar & 3u) >= 2u;
    const mlane_t *m = say == 1 ? &ax_g.alt[1] : &ax_g.m[1];
    const int k = (int)(at % m->len), h = (int)dens_hash(L_LEAD, k);
    int on = say != 2 && (m->on >> k & 1u), dn = par[P_LBUSY];
    if (on && h < (50 - dn) * 2 && !(m->acc >> k & 1u)) on = 0;
    if (!on && say != 2 && dn > 55 && h < dn - 50 && !(sung && (k & 1))) on = 1;
    if (on) {
        const float hu = (float)par[P_LHUM] * 0.01f;
        const int nx = (k + 1) % m->len, sl = (m->sld >> nx) & 1u && (m->on >> nx) & 1u;
        int deg = m->deg[k];
        int n = 1;
        if (sung) {
            n = held(m, k);
            deg = ax_g.mel[form()->part & 1][slot][deg & 7];
        } else if (m->gate == 95) while (n < 14 && !((m->on >> ((k + n) % m->len)) & 1u)) n++;
        if (m->gate == 95) {
            if (n >= 4 && fits(cur_scale(), cur_deg, deg) >= 7 && fits(cur_scale(), cur_deg, deg - 1) < 7) deg--;       /* other chords than it was written on (a knob, a hand): it gives way */
        }
        ev(E_LEAD, L_LEAD, sw + hu * 0.20f * steplen * fm_fabsf(human(6)), (((m->acc >> k) & 1u) ? 1.0f : 0.76f) * (1.0f + hu * 0.5f * human(7)), deg,
           sl ? hz_gate(1.25f) : m->gate == 95 ? hz_gate((float)n - 0.2f) : hz_gate((float)m->gate * 0.012f + (ax_g.world == W_DRIFT || ax_g.lsnd == 8 ? 1.6f : 0.0f)), 0, (int)((m->sld >> k) & 1u));
    }
}
static int arp_on(int k, int T) { return T == 12 || T == 8 || (ax_g.arp.on >> (k % ax_g.arp.non) & 1u); }
COLD static int arp_pick(int k, uint32_t when)   /* the k-th note of the run: how far up the chord, 4 an octave */
{
    const arp_t *A = &ax_g.arp;
    const int oc = par[P_AOCT], span = 4 * (oc ? oc : 2);
    int r;
    switch (par[P_APAT]) {
    case 1: return k % span;
    case 2: return span - 1 - k % span;
    case 3: r = k % (2 * span - 2); return r >= span ? 2 * span - 2 - r : r;
    case 4: return k & 1 ? 1 + (k / 2) % (span - 1) : 0;
    case 5: return k * 3 % (span + 1) % span;
    case 6: return (int)(ax_hash((uint32_t)k * 7u + ax_g.raw + when) % (uint32_t)span);
    default: r = A->sel[k % A->nsel]; return oc == 1 ? r & 3 : r + 4 * (A->oct[k % A->noct] + (oc == 3 && k / A->nsel % 3 == 2));
    }
}
COLD int ax_arp_look(int n, int *vel, int *gate) /* the n-th note of the bar being played, for the picture: how high; -99 a rest */
{
    const arp_t *A = &ax_g.arp;
    const int T = ax_arp_rate ? ax_arp_rate : 16, k = ax_arp_at / T * T + n;
    if (!A->nsel || !arp_on(k, T)) return -99;
    *vel = A->vel[k % A->nvel]; *gate = CL(A->gate[k % A->ngate] + (par[P_AGATE] - 50) * 9 / 10, 12, 98);
    return arp_pick(k, (stepn ? stepn - 1u : 0u) / 64u);
}
/* the arp's notes in this sixteenth. The chord it is given is the one being played, by the band or by a hand */
COLD static void arp_step(uint32_t at, float sw, int heard)
{
    static const uint8_t RATE[6] = {0, 8, 12, 16, 24, 32};
    const arp_t *A = &ax_g.arp;
    const int sec = form()->sec, s = (int)(at & 15u);
    int T = par[P_ARATE] ? RATE[par[P_ARATE]] : A->rate ? A->rate : 16, c[4], i, j, n;
    if (!A->nsel) return;
    if (!par[P_ARATE] && sec == SEC_BREAK && A->half) T /= 2;
    for (i = 0; i < 4; i++) c[i] = ax_chord[i];
    for (i = 1; i < 4; i++) for (j = i; j && c[j] < c[j - 1]; j--) { const int t = c[j]; c[j] = c[j - 1]; c[j - 1] = t; }
    ax_arp_rate = (uint8_t)T;
    for (n = (s * T + 15) / 16; n * 16 < (s + 1) * T; n++) {
        const int k = (int)(at / 16u % A->run) * T + n, on = arp_on(k, T);
        const float tick = 16.0f / (float)T, t = ((float)(n * 16) / (float)T - (float)s) * steplen + (T == 16 || T == 8 ? sw : 0.0f);
        int v, m, g, sl;
        ax_arp_at = (uint16_t)k;
        if (!on || !heard) continue;            /* (unheard it keeps count) */
        v = arp_pick(k, at / 64u);
        m = c[v & 3] + 12 * (v >> 2);
        while (m > 91) m -= 12;
        while (m < 48) m += 12;
        g = CL(A->gate[k % A->ngate] + (sec == SEC_BREAK ? 26 : sec == SEC_DROP || sec == SEC_PEAK ? -4 : 0) + (par[P_AGATE] - 50) * 9 / 10, 12, 98);      /* it breathes out in a break */
        sl = T >= 16 && (A->tie >> (k & 15) & 1u);
        ev(E_ARP, L_ARP, t + (ax_hash((uint32_t)(s * 13) + ax_g.raw) % 5u == 0u ? 0.05f * steplen : 0.0f), (float)A->vel[k % A->nvel] * 0.0095f, m,
           hz_gate(tick * (T >= 16 && (A->tie >> ((k + 1) & 15) & 1u) ? 1.2f : (float)g * 0.01f)), 0, sl);
        if ((T == 16 && (A->rat >> s & 1u) && (sec_bar & 3u) == 3u) || (T == 16 && sec == SEC_BUILD && sec_bar + 1u == sec_bars && s >= 8 && !gap))      /* a stutter: once in four bars, and into the drop */
            ev(E_ARP, L_ARP, t + steplen * 0.5f, 0.72f, m, hz_gate(0.35f), 0, 0);
    }
}
static float swing_of(void) { return steplen * CL((float)WD[ax_g.world].swing * 0.011f + pf[P_SWING] * 0.30f, 0.0f, 0.42f); }
static void on_step(void)
{
    const int first = (stepn & 15u) == 0u ? (bar_start(), 1) : 0;
    const uint32_t s16 = stepn & 15u, s32 = (sec_bar * 16u + s16) & 31u, b32 = 1u << s32;
    const float sw = (stepn & 1u) ? swing_of() : 0.0f;
    const int busy = par[P_DBUSY], sec = form()->sec;
    const float en = (float)(sec_bar * 2u >= sec_bars ? form()->e1 : form()->e0) * 0.01f + ((float)par[P_ENERGY] - 60.0f) * 0.0045f;
    const uint32_t at = sec_bar * 16u + s16;      /* a song's phrases start with the section */
    uint32_t a;
    int l;
    (void)first;
    if (fill == 2 && s16 == (ax_g.world == W_DNB ? 14u : 12u)) { gap = 1; ec.throw_ = 1.0f; }
    if (fill == 1 && s16 == 8) { fill_kind = (uint8_t)(1 + ar() % 5u); if (sec == SEC_BUILD) fill_kind = 2; }
    if (fill == 1 && fill_kind == 1 && s16 == 15) fill_kind = 0;
    hole = ax_g.world == W_DNB && s16 >= 8 && (sec_bar & 15u) == 15u && fill;
    audience();
    a = ax_audible;
    ax_beat = (uint8_t)(s16 >> 2);
    /* half-bar chord changes */
    if (s16 == 8 && (par[P_CBARS] ? par[P_CBARS] : ax_g.cbars) == 1 && live_until[L_CHORD] <= stepn && live_until[L_ARP] <= stepn)
        chord_make(ax_prog[ax_chord_at = (uint8_t)((sec_bar * 2u + 1u) % ax_g.nprog)]);
    /* the drums */
    for (l = L_KICK; l <= L_PERC; l++) {
        const dlane_t *d = &ax_g.d[l];
        int on = (d->on & b32) != 0, acc = (d->acc & b32) != 0, gho = (d->gho & b32) != 0, rat = (d->rat & b32) != 0;
        const int h = (int)dens_hash(l, (int)s32);
        int dn = busy + (int)((en - 0.72f) * 60.0f);
        float vel, t;
        if (l > L_KICK) {                        /* Busy, and the arrangement's energy: notes come and go in a fixed order */
            if (on && !acc && h < (50 - dn) * 2) on = 0;
            if (!on && l != L_SNARE && dn > 56 && h < (dn - 56)) { on = 1; gho = 1; }
            if (!on && l == L_SNARE && dn > 66 && ax_g.world >= W_DNB && h < (dn - 66) / 2) { on = 1; gho = 1; }
        } else if (gho && busy < 40) on = 0;
        if (fill == 1 && s16 >= 8 && sec != SEC_BREAK) {
            if (fill_kind == 2 && l == L_SNARE) { on = 1; acc = s16 >= 14; gho = s16 < 12; }
            if (fill_kind == 3 && l == L_HAT && (s16 & 1)) { on = 1; rat = 1; }
            if (fill_kind == 4 && l == L_PERC) { on = 1; }
            if (fill_kind == 5 && l == L_KICK && s16 >= 12) { on = (s16 != 13); }
        }
        if (l == L_SNARE) {                      /* the build's roll, twice as fast each time it matters */
            const uint32_t to = sec_bars - sec_bar;
            const int roll = ((fxm >> FX_ROLL) & 1u) || (sec == SEC_BUILD && to <= 2u && par[P_TENS] > 30 && ax_g.world != W_DRIFT && !(ax_g.world == W_DUB && par[P_TENS] < 75));
            if (roll && !gap && !((foff >> L_SNARE) & 1)) {
                const float v = (fxm >> FX_ROLL) & 1u ? 0.6f : 0.32f + 0.4f * ax_rise;
                const int fast = to == 1u && s16 >= 8;
                if (to == 1u || !(stepn & 1u) || ((fxm >> FX_ROLL) & 1u)) {
                    ev(E_SMP, L_SNARE, 0, v, ax_g.smp[0], 0, ax_rise * 5.0f, 2);
                    if (fast) ev(E_SMP, L_SNARE, steplen * 0.5f, v * 0.85f, ax_g.smp[0], 0, ax_rise * 5.0f, 2);
                }
                continue;
            }
        }
        if (!on || !((a >> l) & 1u)) continue;
        vel = acc ? 1.0f : gho ? 0.36f : 0.74f;
        vel *= 1.0f + 0.16f * human(l);
        t = sw + (l == L_KICK ? 0.0f : fm_fabsf(human(l + 8)) * steplen * 0.05f);
        if (l == L_KICK) { ev(E_KICK, l, 0, gho ? 0.62f : 1.0f, 0, 0, 0, 0); continue; }
        if (l == L_HAT) {
            const int open = acc;
            ev(E_SMP, l, t, vel * (open ? 0.72f : 0.62f), open ? ax_g.smp[2] : ax_g.smp[1], 0, 0, open ? 3 : 0);
            if (rat) { ev(E_SMP, l, t + steplen * 0.5f, vel * 0.42f, ax_g.smp[1], 0, 2, 0); }
            /* the ride joins the peak */
            continue;
        }
        if (l == L_SNARE) { ev(E_SMP, l, t, vel, gho && ax_g.kit == 4 ? S_GHOST : ax_g.smp[0], 0, 0, gho ? 0 : 4); continue; }
        ev(E_SMP, l, t, vel * 0.8f, ax_g.smp[3], 0, (float)((int)(ax_hash(s16 * 5u + ax_g.seed) % 5u) - 2), 5);
        if (rat) ev(E_SMP, l, t + steplen * 0.5f, vel * 0.5f, ax_g.smp[3], 0, 0, 5);
    }
    if ((sec == SEC_PEAK || (sec == SEC_DROP && en > 0.85f)) && ((a >> L_HAT) & 1u) && ax_g.world != W_DRIFT && ax_g.world != W_DUB && (s16 & (ax_g.world == W_DNB ? 3u : 1u)) == 0u)
        ev(E_SMP, L_HAT, 0, (s16 & 3u) == 2u ? 0.42f : 0.26f, S_RIDE, 0, 0, 6);
    if (ax_g.world == W_DUB && s16 == 14 && ((a >> L_SNARE) & 1u) && (ar() & 7u) == 0u) ev(E_SMP, L_SNARE, 0, .7f, S_RIM, 0, 0, 7);   /* a rim thrown */
    /* the bass */
    if (live_until[L_BASS] <= stepn && ((a >> L_BASS) & 1u)) {
        const mlane_t *m = ax_g.sung && (par[P_BSND] ? par[P_BSND] : ax_g.bsnd) >= 9 ? wob_lane() : ax_g.altn[0] && (sec_bar & 7u) >= 6u ? &ax_g.alt[0] : &ax_g.m[0];
        const int k = (int)(at % m->len), h = (int)dens_hash(L_BASS, k);
        int on = (m->on >> k) & 1u, deg = m->deg[k];
        if (on && k && h < (50 - par[P_BBUSY]) * 2) on = 0;
        if (!on && par[P_BBUSY] > 50 && h < par[P_BBUSY] - 50 && !(ax_g.world == W_PSY && (k & 3) == 0)) { on = 1; deg = 0; }
        if (on && (m->nx >> k & 1u)) {           /* the pickup: one step short of where the next chord's root is */
            const int hb2 = (par[P_CBARS] ? par[P_CBARS] : ax_g.cbars), per = hb2 == 2 ? 1 : hb2 == 3 ? 2 : hb2 == 4 ? 4 : hb2 == 5 ? 8 : 1;
            int c = cur_deg > 4 ? cur_deg - 7 : cur_deg, nd = ax_prog[((sec_bar + 1u) / (uint32_t)per) % ax_g.nprog];
            if (per == 2 && (sec_bar & 7u) == 6u && ax_g.turn[form()->part & 1] >= 0) nd = ax_g.turn[form()->part & 1];
            if (nd > 4) nd -= 7;
            deg = nd == c ? -1 : (nd > c ? nd - 1 : nd + 1) - c;
            if (deg == 0) deg = nd - c;          /* a neighbour: it arrives early */
        }
        if (on) {
            int n = 1;
            const int nx = (int)((at + 1u) % m->len);
            const int sl = (m->sld >> nx) & 1u && (m->on >> nx) & 1u;
            if (ax_g.world == W_DNB || ax_g.world == W_DRIFT || (ax_g.world == W_DUB && m->gate > 80))
                while (n < 16 && !(((m->on | m->nx) >> ((k + n) % m->len)) & 1u)) n++;      /* (nx on a silent step: a rest) */
            ev(E_BASS, L_BASS, sw, ((m->acc >> k) & 1u) ? 1.0f : 0.84f, deg, sl ? hz_gate((float)n + 0.3f) : hz_gate(((float)n - 1.0f) + (float)m->gate * 0.0115f), 0, (int)((m->sld >> k) & 1u));
        }
    }
    /* the chords */
    if (live_until[L_CHORD] <= stepn && ((a >> L_CHORD) & 1u)) {
        const int sus = ch.cp.att > 0.03f, h = (int)dens_hash(L_CHORD, (int)s32), cb = par[P_CRHY];
        int on = (ax_g.con >> s32) & 1u;
        if (on && s16 && h < (50 - cb) * 2) on = 0;
        if (!on && cb > 55 && (stepn & 1u) == (ax_g.world == W_TECHNO) && h < cb - 50) on = 1;
        if (sec == SEC_BREAK && s16 == 0 && (sec_bar & 1u) == 0u && ax_g.world != W_DUB) on = 1;
        if (on) {
            int n = 1;
            while (n < 32 && !((ax_g.con >> ((s32 + (uint32_t)n) & 31u)) & 1u)) n++;
            ev(E_CHORD, L_CHORD, sw, 0.78f + 0.22f * human(5) + ((s16 & 7u) == 2u ? 0.1f : 0.0f), 0, sus ? hz_gate((float)n - 0.15f) : hz_gate(0.8f + (float)ax_g.g[G_CDEC] * 0.02f), 0, 0);
        }
    }
    if (live_until[L_LEAD] <= stepn && ((a >> L_LEAD) & 1u)) lead_step(at, sw);
    arp_step(at, sw, (int)(a >> L_ARP & 1u));
    /* critters, and the swarm's breath */
    if ((stepn & 1u) == 0u && ((a >> L_ATMOS) & 1u) && arf() < (float)par[P_CRIT] * 0.0010f * (sec == SEC_BREAK ? 2.5f : 1.0f))
        ev(E_CRIT, L_ATMOS, sw, 1, 0, 0, 0, 0);
    if ((stepn & 3u) == 0u) swarm_turn();
}
static int mo_b = -1, mo_l = -1, mo_c = -1, mo_a = -1;
static float kick_vel;
static void ev_fire(const ev_t *e)
{
    switch (e->type) {
    case E_KICK:
        /* a rumble fills the sixteenths between the kicks, so it goes where the bass leaves them: two in five of those tunes */
        rumbles = trial ? trial & 1u : ax_g.world == W_TECHNO && ax_hash(ax_g.raw * 211u) % 100u < 40u && bits(ax_g.m[0].on) <= (ax_g.m[0].len > 16 ? 16 : 8);
        kick_vel = e->vel; kick_fire(e->vel); midi(9, 36, 110); break;
    case E_SMP: {
        /* the sends by kind: 0 dry, 1 a crash, 2 a roll, 3 open hat, 4 a backbeat, 5 perc, 6 ride, 7 thrown */
        static const float SE[8] = {0, .05f, .08f, .12f, .10f, .38f, .02f, 1.6f}, SV[8] = {.03f, .55f, .20f, .10f, .30f, .32f, .10f, .5f};
        const int dub = ax_g.world == W_DUB || ax_g.world == W_DRIFT;
        const float pan = e->l == L_HAT ? (e->f == 3 ? .12f : e->f == 6 ? .30f : -.18f) : e->l == L_PERC ? human(9) * 1.1f : 0.0f;
        const float ddec = pf[P_DDEC], dec = e->f == 1 || e->f == 6 ? 0.0f : ddec < -0.02f ? 0.32f * fm_exp2f(ddec * 3.2f) : 0.0f;
        hit(e->deg, e->l, e->vel, pan, e->x + pf[P_DTUNE] * 5.0f, dec, SE[e->f] * (dub && e->f == 4 ? 3.2f : 1.0f) + (fxm & 1u ? 0.8f : 0.0f), SV[e->f]);
        if (e->l == L_SNARE && e->vel > 0.6f) duck_s = 1.0f;
        if (e->f != 1) { ax_glow[e->l] = e->vel; ax_hits[e->l]++; }
        midi(9, e->l == L_SNARE ? 38 : e->l == L_HAT ? (e->f == 3 ? 46 : 42) : e->l == L_PERC ? 63 : 49, (int)(CL(e->vel, .1f, 1.0f) * 120.0f));
    } break;
    case E_BASS: {
        const int m = note_bass(e->deg);
        const float gl = par[P_BGLD] > 50 ? pf[P_BGLD] * 0.12f : tb.p.wave == WV_SAW3 ? 0.02f : 0.0f;
        mono_on(&bass, &tb, note_hz((float)m + pf[P_TUNE]), e->vel, e->gate, e->f, gl);
        ax_note_now[0] = (uint8_t)m; ax_glow[L_BASS] = e->vel; ax_hits[L_BASS]++;
        if (mo_b >= 0) midi(1, mo_b, 0);
        midi(1, m, (int)(e->vel * 110.0f)); mo_b = m;
    } break;
    case E_LEAD: {
        static uint8_t alt;
        const int m = note_lead(e->deg), mono = tl.p.wave == WV_SAW || tl.p.wave == WV_SQ || tl.p.wave >= WV_HARD || tl.p.gl > 0.0f;
        if (!mono) alt ^= 1u;
        mono_on(&lead[mono ? 0 : alt], &tl, note_hz((float)m + pf[P_TUNE]), e->vel, e->gate, mono ? e->f : 0, tl.p.gl);
        ax_note_now[1] = (uint8_t)m; ax_glow[L_LEAD] = e->vel; ax_hits[L_LEAD]++;
        if (mo_l >= 0) midi(2, mo_l, 0);
        midi(2, m, (int)(CL(e->vel, .1f, 1.1f) * 110.0f)); mo_l = m;
    } break;
    case E_ARP:
        mono_on(&arpv, &ta, note_hz((float)e->deg + pf[P_TUNE]), e->vel, e->gate, e->f, 0.0f);
        ax_glow[L_ARP] = e->vel; ax_hits[L_ARP]++;
        if (mo_a >= 0) midi(4, mo_a, 0);
        midi(4, e->deg, (int)(CL(e->vel, .1f, 1.1f) * 110.0f)); mo_a = e->deg;
        break;
    case E_CHORD: {
        int k;
        chord_on(e->vel, e->gate);
        ax_glow[L_CHORD] = 1.0f; ax_hits[L_CHORD]++;
        if (par[P_MIDI]) {
            static uint8_t was[4];
            for (k = 0; k < 4; k++) { if (mo_c >= 0) midi(3, was[k], 0); was[k] = ax_chord[k]; midi(3, was[k], 88); }
            mo_c = 1;
        }
    } break;
    case E_CRIT: critter(ax_g.world); ax_glow[L_ATMOS] = 1.0f; ax_hits[L_ATMOS]++; break;
    default: break;
    }
}

/* ---- MIDI clock in: the tempo from the ticks, the phase pulled gently onto the grid */
int ax_get(int p) { return par[p]; }
COLD void ax_form_row(int i, int *sec, int *bars, int *e0, int *e1)
{
    const row_t *r = &fm[i];
    static const uint8_t MUL[3] = {1, 2, 4};
    *sec = r->sec; *bars = r->bars * MUL[par[P_FLEN]] / 2; *e0 = r->e0; *e1 = r->e1;
}
COLD static void do_play(int on);
static uint32_t ext_t, ext_n, ext_last, sclk;
static uint8_t ext_start;
void ax_clock(int msg)
{
    if (!par[P_SYNC]) return;
    if (msg == 1) { ext_start = 1; ext_n = 0; ext_t = sclk; do_play(1); }
    else if (msg == 2) do_play(0);
    else {
        ext_last = sclk;
        if (++ext_n >= 24u) {
            const float bpm = 60.0f * EN_SR / (float)(sclk - ext_t + 1u);
            ext_t = sclk; ext_n = 0;
            if (bpm > 40.0f && bpm < 240.0f) {
                const float ph = 1.0f - left_ / steplen, q = (float)(stepn & 3u) + ph;       /* our place in the beat, at its tick */
                const float err = q > 2.0f ? q - 4.0f : q;
                ax_bpm = (ext_on ? ax_bpm * 0.5f + bpm * 0.5f : bpm) * (1.0f - CL(err, -1.0f, 1.0f) * 0.03f);
                ext_on = 1;
            }
        }
    }
}
/* ---- the gate: where its windows are. Each opens where a sixteenth is played (the off ones as late as the world swings) and
   shuts halfway to the next; in slow music they are thirty-seconds. gt_at: samples since this step was played, at this block's start */
static struct { int at, odd, early; } gt;                                                /* early: something is struck here that does not swing: a kick, a roll */
static struct { int sw, step, open, half; } gw;
static void gate_run(int stepped)
{
    if (stepped) {
        int i;
        gt.at = 0; gt.odd = (int)(stepn - 1u) & 1; gt.early = 0;                          /* (stepn is the next one's by now) */
        for (i = 0; i < NEV; i++) if ((evq[i].type == E_KICK || evq[i].type == E_SMP) && evq[i].t < B) gt.early = 1;
    }
    else if (ax_playing) gt.at += B;
    else if (!((fxm >> FX_GATE) & 1u)) gt.at = gt.odd = 0;                                /* stopped: it starts when the key does */
    else if ((gt.at += B) >= (int)steplen) { gt.at -= (int)steplen; gt.odd ^= 1; gt.early = 0; }
    gw.sw = (int)swing_of(); gw.step = (int)steplen; gw.half = ax_bpm < 105.0f;
    gw.open = (int)((steplen - 0.5f * (float)gw.sw) * (gw.half ? 0.25f : 0.5f));
}
static inline int gate_open(int i)
{
    int p = gt.at + i, len = gw.step + gw.sw;                                             /* the even window's stretch, and the odd one's */
    if (gt.odd) { if (gt.early && p < gw.sw + gw.open) return 1; if (p >= gw.sw) { p -= gw.sw; len = gw.step - gw.sw; } else p += gw.step; }
    if (gw.half) { len >>= 1; if (p >= len) p -= len; }
    return p < gw.open || p >= len - 60;                                                  /* 60 samples: wide open when the hit comes */
}
static void clock_run(void)
{
    int stepped = 0;
    int i;
    const float da = CL((float)WD[ax_g.world].duck * 0.01f + pf[P_DUCK] * 0.5f, 0.0f, 0.98f) * (lay_g[L_KICK] > 0.01f ? 1.0f : 0.0f);
    static float tick_t;
    sclk += B;
    if (ext_on && sclk - ext_last > 40000u) ext_on = 0;
    if (ax_playing) {
        left_ -= (float)B;
        if (left_ <= 0.0f) {
            left_ += steplen;
            on_step();
            stepn++; stepped = 1;
            if ((stepn & 15u) == 0u) bar++;
        }
        tick_t -= (float)B;
        if (tick_t <= 0.0f) { tick_t += steplen * (1.0f / 6.0f); if (par[P_MIDI]) en_midi_out(0xF8, 0, 0); }
    }
    gate_run(stepped);
    for (i = 0; i < NEV; i++)
        if (evq[i].type) {
            if (evq[i].t < B) { const ev_t e = evq[i]; evq[i].type = E_NONE; ev_fire(&e); }
            else evq[i].t -= B;
        }
    /* the duck: down at once, up over an eighth or so */
    {
        const float r = fm_expf(-(float)B / (steplen * 1.15f)), a0 = duck;
        const float t = duck_h > 1.0f ? 1.0f : duck_h;
        duck_h *= r;
        duck += (t - duck) * (t > duck ? 0.45f : 0.6f);
        if (ax_g.world != W_DNB) { bass_x = 1.0f; for (i = 0; i < B; i++) duck_b[i] = da * (a0 + (duck - a0) * (float)i * (1.0f / (float)B)); }
        else {                                   /* chopped drums need more room: the snare ducks too, and the bass gives way further than the pads */
            static float sm, g0 = 1.0f;
            const float k = da * (1.0f / 0.46f), ks = CL(1.0f + pf[P_DUCK], 0.0f, 1.6f) * (lay_g[L_SNARE] > 0.01f ? 1.0f : 0.0f);
            float g1;
            duck_s *= fm_expf(-(float)B / (0.060f * EN_SR));
            sm += (duck_s - sm) * 0.6f;
            g1 = (1.0f - CL(da * duck, 0.0f, 0.95f)) * (1.0f - 0.20f * ks * sm);
            for (i = 0; i < B; i++) duck_b[i] = 1.0f - (g0 + (g1 - g0) * (float)i * (1.0f / (float)B));
            g0 = g1;
            bass_x = (1.0f - CL(0.64f * k * duck, 0.0f, 0.95f)) * (1.0f - 0.45f * ks * sm) / (g1 > 0.05f ? g1 : 0.05f);
        }
    }
}

/* ---- the pitched layers of a block */
static void line_run(mono_t *v0, mono_t *v1, tone_t *t, float lay, float echo, int w)      /* the lead's way out, and the arp's: in the middle, with a late side; its lows cut */
{
    static float ma[B], mb_[B], lo[2];
    const float g = lay * t->p.vol * 1.25f, wd = t->wide, se = CL(echo + (fxm & 1u ? 1.0f : 0.0f), 0.0f, 1.6f), v = t->p.air > 0.0f ? t->p.air : w == 2 ? 0.26f : 0.20f, hp = w == 2 ? 0.026f : 0.0f;
    const uint32_t off = (w == 2 ? 560u : 420u) + (t->p.air > 0.0f ? (uint32_t)(40.0f * (1.0f + sn(wph))) : (uint32_t)(160.0f * (1.0f + sn(t->lph))));      /* (a melody's stays in tune) */
    int i;
    wph += (uint32_t)(0.35f * PH) * B;
    mono_run(v0, t, ma);
    if (v1) { mono_run(v1, t, mb_); for (i = 0; i < B; i++) ma[i] += mb_[i]; }
    for (i = 0; i < B; i++) {
        float x = ma[i], s;
        lo[w - 1] += (x - lo[w - 1]) * hp; x -= lo[w - 1];
        wbuf[w][wpos + (uint32_t)i & (WL - 1u)] = (int16_t)(CL(x, -1.6f, 1.6f) * 20000.0f);
        s = (float)wbuf[w][(wpos + (uint32_t)i - off) & (WL - 1u)] * (1.0f / 20000.0f) * wd * g;
        bl[i] += x * g + s; br[i] += x * g - s;
        es[i] += x * g * se; vs[i] += x * g * v;
    }
    lo[w - 1] = fm_flush(lo[w - 1]);
}
static void voices_run(void)
{
    static float mbuf[B], shp[2];
    int i;
    const float thr = fxm & 1u ? 1.0f : 0.0f;
    /* the bass: mono in the middle, a delayed high side */
    if (lay_g[L_BASS] > 0.0005f) {
        const float g = lay_g[L_BASS] * tb.p.vol * 1.35f, wd = tb.wide, se = 0.015f + thr * 0.5f;
        const uint32_t off = 330u + (uint32_t)(130.0f * (1.0f + sn(tb.lph >> 2)));
        mono_run(&bass, &tb, mbuf);
        if (bass_x != 1.0f || bass_x0 != 1.0f) for (i = 0; i < B; i++) mbuf[i] *= bass_x0 + (bass_x - bass_x0) * (float)i * (1.0f / (float)B);
        bass_x0 = bass_x;
        for (i = 0; i < B; i++) {
            const float x = mbuf[i];
            float s;
            wbuf[0][wpos + (uint32_t)i & (WL - 1u)] = (int16_t)(CL(x, -1.6f, 1.6f) * 20000.0f);
            s = (float)wbuf[0][(wpos + (uint32_t)i - off) & (WL - 1u)] * (1.0f / 20000.0f);
            shp[0] += (s - shp[0]) * 0.045f;
            s = (s - shp[0]) * wd * g;
            bl[i] += x * g + s; br[i] += x * g - s;
            es[i] += (x - shp[0]) * g * se;
        }
    }
    if (lay_g[L_LEAD] > 0.0005f) line_run(&lead[0], &lead[1], &tl, lay_g[L_LEAD], 0.42f * (1.0f + pf[P_LECH]), 1);
    if (lay_g[L_ARP] > 0.0005f) line_run(&arpv, 0, &ta, lay_g[L_ARP] * (1.0f - 0.28f * CL(ax_glow[L_LEAD], 0.0f, 1.0f)), 0.55f * (1.0f + pf[P_AECH]), 2);      /* it leans back when the lead speaks */
    wpos += B;
    if (lay_g[L_CHORD] > 0.0005f) {
        const int dub = ax_g.world == W_DUB;
        const float g = lay_g[L_CHORD] * ch.cp.vol * 1.5f, se = (dub ? 0.62f : 0.22f) + thr, v = 0.34f;
        chord_run();
        if (dub && fxw > 0.01f) fx_phaser(chL, chR, 0.16f, fxw);
        for (i = 0; i < B; i++) {
            const float l = chL[i] * g, r = chR[i] * g;
            bl[i] += l; br[i] += r;
            es[i] += (l + r) * 0.5f * se; vs[i] += (l + r) * 0.5f * v;
        }
    }
}

/* ---- commands */
COLD static void do_play(int on)
{
    int i;
    if (on && !ax_playing) {
        stepn = 0; bar = 0; row = 0; left_ = 0.0f; start_req = 1; gap = 0; fill = 0;
        ax_playing = 1;
        for (i = 0; i < 4; i++) swarm_turn();
    } else if (!on && ax_playing) {
        ax_playing = 0;
        for (i = 0; i < NEV; i++) evq[i].type = E_NONE;
        bass.gate = lead[0].gate = lead[1].gate = arpv.gate = ch.gate = 0;
        if (mo_b >= 0) midi(1, mo_b, 0);
        if (mo_l >= 0) midi(2, mo_l, 0);
        if (mo_a >= 0) midi(4, mo_a, 0);
        mo_b = mo_l = mo_a = -1;
        if (par[P_MIDI]) { for (i = 1; i <= 4; i++) en_midi_out((uint32_t)(0xB0 | i), 123, 0); en_midi_out(0xFC, 0, 0); }
    }
}
const mlane_t *ax_phrase(int li, mlane_t *room)
{
    const genome_t *g = &ax_g;
    if (li && g->sung) {
        const int j = (int)(sec_bar / 2u & 3u), w = g->form >> (2 * j) & 3;
        int i;
        *room = w == 1 ? g->alt[1] : g->m[1];
        if (w == 2) room->on = 0;
        for (i = 0; i < 32; i++) room->deg[i] = g->mel[form()->part & 1][j][room->deg[i] & 7];
        return room;
    }
    return g->altn[li] && (li ? (sec_bar & 3u) >= 2u : (sec_bar & 7u) >= 6u) ? &g->alt[li] : &g->m[li];
}
COLD static void keep(int l) { song_home(&home, &ax_g, l); }     /* what a hand has made is the tune now: evolution returns to it */
COLD static void live(int l, int v)
{
    const int on = v & 1, deg = (int)(int8_t)(v >> 1);
    const int hold = hz_gate(64);
    uint32_t q = stepn ? stepn - 1u : 0u;        /* the sixteenth sounding; late in it, the next one */
    if (left_ < steplen * 0.4f) q++;
    if (l == L_ARP) {                            /* a chord for the arp to take apart; the band's own waits two bars */
        if (on) { chord_make(((deg % 7) + 7) % 7); live_until[l] = stepn + 32u; }
        return;
    }
    if (!on) {
        if (l == L_BASS) bass.gate = 0;
        else if (l == L_LEAD) { lead[0].gate = 0; lead[1].gate = 0; }
        else if (l == L_CHORD) ch.gate = 0;
        return;
    }
    if (live_until[l] <= stepn && ax_recording && l != L_CHORD) {     /* a take starts: a clean line */
        mlane_t *m = &ax_g.m[l == L_LEAD];
        remember();
        m->on = m->acc = m->sld = m->nx = 0; m->len = 32; ax_g.altn[l == L_LEAD] = 0; if (l == L_LEAD) ax_g.sung = 0;
        locks |= 1u << l;
    }
    live_until[l] = stepn + 32u;
    if (l == L_CHORD) {
        chord_make(deg % 7);
        ev(E_CHORD, l, 0, 0.95f, 0, hold, 0, 0);
        if (ax_recording) { ax_g.prog[(bar / 2u) % 4u] = (int8_t)(deg % 7); locks |= 1u << l; }
        return;
    }
    {
        const int d = deg - (l == L_BASS ? (cur_deg > 4 ? cur_deg - 7 : cur_deg) : lead_root());
        ev(l == L_BASS ? E_BASS : E_LEAD, l, 0, 1.0f, d, hold, 0, 0);
        if (ax_recording) {
            mlane_t *m = &ax_g.m[l == L_LEAD];
            m->on |= 1u << (q & 31u); m->acc |= 1u << (q & 31u); m->deg[q & 31u] = (int8_t)d;
            keep(l);
        }
    }
}
COLD static void command(uint32_t c)
{
    const int a = (int)(c >> 16 & 0xFFu), v = (int)(c & 0xFFFFu);
    switch (c >> 24) {
    case C_SET:
        if (a < NP) { par[a] = (uint8_t)CL(v, AX_P[a].lo, AX_P[a].hi); pf[a] = ((float)par[a] - 50.0f) * 0.02f; }
        break;
    case C_PLAY: do_play(a); break;
    case C_WORLD:
        pen++; pend_at = -1; grow(&nextg, a % NW, v);
        ax_world_next = (uint8_t)(a % NW);
        if (ax_playing) pend_world = 1;
        else { adopt(&nextg, 1); row = 0; }
        break;
    case C_REROLL:
        if (a < NL) {
            pen++; remember(); rseed(ax_g.world, v, a);
            if (a == L_ATMOS) grow_atmos(&ax_g);
            else if (a < 4) song_drums(&ax_g, a);
            else if (a == L_ARP) song_arp(&ax_g);
            else { if (a != L_CHORD) ax_g.altn[a == L_LEAD] = 1; song_part(&ax_g, a); }
            keep(a); mark(a, 4); ax_g.gen++;
        }
        break;
    case C_MUT:
        if (a) { if (hist_n) { ax_g = hist[--hist_n]; mark(-1, 5); } }
        else evolve(3);
        break;
    case C_FORCE: {
        const uint16_t b = (uint16_t)(1u << (a & 15));
        if ((fon | foff) & b) { fon &= (uint16_t)~b; foff &= (uint16_t)~b; }
        else if (ax_audible & b) foff |= b;
        else fon |= b;
    } break;
    case C_AUTO: fon = foff = 0; break;
    case C_LOCK: locks ^= 1u << (a & 15); break;
    case C_GOTO: pend_goto = (uint8_t)a; ax_sec_next = (uint8_t)a; break;
    case C_FX: {
        const uint32_t was = fxm;
        fxm = (uint32_t)v;
        if ((fxm & ~was) >> FX_CRASH & 1u) { hit(S_CRASH, L_ATMOS, .6f, 0, 0, 0, .1f, .6f); boom = .6f; boom_p = 60.0f; boom_ph = 0; }
        if ((fxm & ~was) >> FX_CRITTER & 1u) { critter(ax_g.world); ax_glow[L_ATMOS] = 1.0f; ax_hits[L_ATMOS]++; }
    } break;
    case C_NOTE: live(a, v); break;
    case C_REC: ax_recording = (uint8_t)a; break;
    case C_STEP:
        if (a < 4) {
            dlane_t *d = &ax_g.d[a];
            const uint32_t b = 1u << (v & 15), bb = b | b << 16;
            if (!(d->on & b)) { d->on |= bb; d->gho &= ~bb; d->acc |= bb; }
            else if (d->acc & b) { d->acc &= ~bb; }
            else d->on &= ~bb;
            locks |= 1u << a; keep(a);
        }
        break;
    case C_FILT: djf = v - 50; break;
    case C_VISIT: {
        const int to = past_at + (int8_t)a;
        if (to == past_at || to < 0 || to >= past_n) { if (pend_world && mixing) { mixing = 0; memcpy(ax_g.d, home.d, sizeof home.d); memcpy(ax_g.smp, home.smp, 4); } pend_world = 0; pend_at = -1; ax_world_next = ax_world_now; break; }
        nextg = past[to]; pend_at = (int8_t)to; ax_world_next = nextg.world;
        if (ax_playing) pend_world = 1;
        else { adopt(&nextg, 1); row = 0; }
    } break;
    case C_GENOME:
        pend_at = -1; nextg = g_in; ax_world_next = nextg.world;
        if (ax_playing) pend_world = 1;
        else { adopt(&nextg, 1); row = 0; }
        break;
    default: break;
    }
}
static void drain(void)
{
    int n = 24;
    while (cq_r != cq_w && n--) { command(cq[cq_r % QN]); BARRIER(); cq_r++; }
}
/* a MIDI message, in the render's context (the block about to be made): clock and transport, notes (channel 2 the
 * bass, 4 the chords, any other the lead: moved onto the tune's scale), CC 1 the DJ filter, CC 20.. the parameters */
COLD void ax_midi_in(uint32_t st, uint32_t d1, uint32_t d2)
{
    const uint32_t ty = st & 0xF0u, chn = st & 15u;
    if (st == 0xF8u) ax_clock(0);
    else if (st == 0xFAu || st == 0xFBu) ax_clock(1);
    else if (st == 0xFCu) ax_clock(2);
    else if (ty == 0x90u || ty == 0x80u) {
        const int l = chn == 1u ? L_BASS : chn == 3u ? L_CHORD : chn == 4u ? L_ARP : L_LEAD, on = ty == 0x90u && d2 > 0u;
        static const uint8_t BASE[3] = {36, 60, 60};
        const int rel = (int)d1 - (int)BASE[l == L_ARP ? 1 : l - L_BASS] - (cur_key() > 6 ? cur_key() - 12 : cur_key()), oct = (rel + 120) / 12 - 10, pcl = (rel + 120) % 12;
        int k, deg = 0;
        for (k = 0; k < 7; k++) if (ax_semi(cur_scale(), k) <= pcl) deg = k;
        command((uint32_t)C_NOTE << 24 | (uint32_t)l << 16 | ((uint32_t)(uint8_t)(int8_t)(deg + 7 * oct) << 1 | (uint32_t)on));
    } else if (ty == 0xB0u) {
        if (d1 == 1u) djf = (int)d2 * 100 / 127 - 50;
        else if (d1 >= 20u && d1 < 20u + NP) {
            const ax_param_t *p = &AX_P[d1 - 20u];
            command((uint32_t)C_SET << 24 | (d1 - 20u) << 16 | (uint32_t)(p->lo + (int)d2 * (p->hi - p->lo) / 127));
        }
    }
}
COLD void ax_old_tune(genome_t *g)
{
    const int was = g->luck & 255;               /* 2.1: the lead was the arpeggio (1), or half the time (2) */
    g->luck = 0;
    if (was == 1) { rseed(g->world, gid(g), 47); g->altn[1] = 1; song_part(g, L_LEAD); }
    grow_arp(g);
    if (was) g->arp.role = (uint8_t)(was == 1 ? 2 : 1);
}
COLD static void song_init(void)
{
    ax_sec_next = 0xFF; ax_mut_layer = -1;
    new_tune(W_DUB, 0);
    past_n = past_at = 0;                        /* (nobody hears this one) */
    ax_world_next = W_DUB;
}
