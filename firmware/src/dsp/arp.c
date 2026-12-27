/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's arpeggiator (part of axo.c, before song.c): the ninth player. It is handed the chord as it is voiced and plays
 * it a note at a time. What makes it more than up and down: which note, which octave, how loud and how long are four
 * lanes, each with a length of its own, so three against four against five keeps turning up something new and still comes
 * home when it starts again. Here it is written and varied; play.c's arp_step plays it. The rules: GENRES.md */
enum { AS_ROLL, AS_WAVE, AS_FALL, AS_BROKEN, AS_PEDAL, AS_CROSS, AS_TUNE, NAS };
/* sel's numbers count up the chord from its lowest note: 4 is the lowest again, an octave up */
static const char *const ARPS[NAS][4] = {
    {"0123", "01234", "012345", "012"}, {"01234321", "0123454321", "012321", "024542"}, {"43210", "3210", "543210", "7543"}, {"0213", "02143", "03142536", "031425"},
    {"01020304", "0304", "010203", "04030201"}, {"024", "0142", "03254", "0241352"}, {"0023043504230120", "0412034205320412", "4430221044302150", "0425042504230421"}};
static const char *const ARPR16[] = {"xxxxxxxxxxxxxxxx", "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx", "xx.xxx.xxx.xxx.x", ".xxx.xxx.xxx.xxx", "x.xx.xx.x.xx.xx.", "xxx.xx.xxx.xx.x.", "x.xxx.x.x.xxx.x.", "xx.xx.xx.xx.xx.x"};
static const char *const ARPR5[] = {"xxx.x", "xx.xx.x", "xxxx.", "x.xxxx.", "xxxxxx.", "xx.xxxxx.xxx"};      /* rests with a length of their own */
/* what a world likes. of a hundred arps: sixteenths, sixteenth triplets, eighths; the rest are eighth triplets */
static const uint8_t ARP_RATE[NW][3] = {{30, 0, 58}, {76, 3, 16}, {82, 8, 10}, {62, 0, 34}, {80, 0, 20}, {32, 0, 52}};
static const uint8_t ARP_SND[NW][6] = {{10, 3, 17, 12, 3, 10}, {3, 17, 15, 3, 6, 18}, {17, 2, 18, 3, 15, 7}, {3, 17, 10, 3, 17, 7}, {15, 3, 17, 6, 18, 3}, {10, 12, 17, 3, 10, 12}};
static const uint8_t ARP_HAS[NW][2] = {{14, 14}, {34, 30}, {42, 40}, {34, 8}, {34, 20}, {28, 18}};      /* of a hundred tunes: it backs the lead, it drives and the lead visits */

COLD static void arp_sel(arp_t *a, const char *s) { for (a->nsel = 0; s[a->nsel]; a->nsel++) a->sel[a->nsel] = (uint8_t)(s[a->nsel] - '0'); }
COLD static void arp_oct(arp_t *a)
{
    static const int8_t O[][5] = {{0, 0, 0, 1}, {0, 1, 0}, {0, 0, 1, 0, 1}, {0, 0, 1, 1}, {0}, {0, 0, -1, 0}, {0, 1}, {0, 0, 0, 0, 1}};
    static const uint8_t N[] = {4, 3, 5, 4, 1, 4, 2, 5};
    const int k = ri(8);
    int i;
    a->noct = N[k];
    for (i = 0; i < N[k]; i++) a->oct[i] = O[k][i];
}
COLD static void arp_vel(arp_t *a)
{
    static const uint8_t V[][7] = {{100, 76, 92, 84}, {110, 74, 74}, {100, 78, 104, 78, 84}, {112, 80, 88, 80, 100, 80, 88}, {104, 74, 82, 108, 74, 82}};
    static const uint8_t N[] = {4, 3, 5, 7, 6};
    const int k = ri(5);
    a->nvel = N[k]; memcpy(a->vel, V[k], N[k]);
}
COLD static void arp_gate(arp_t *a, int lo, int hi)
{
    int i;
    a->ngate = (uint8_t)(pc(35) ? 1 : 3 + ri(5));
    for (i = 0; i < a->ngate; i++) a->gate[i] = (uint8_t)rr(lo, hi);
    if (a->ngate > 1) a->gate[ri(a->ngate)] = (uint8_t)CLI(hi + 34, 0, 98);      /* and one long one, which wanders */
}
COLD static void arp_rests(arp_t *a, const char *s) { int i; a->on = 0; for (i = 0; s[i]; i++) if (s[i] != '.') a->on |= (uint16_t)(1u << i); a->non = (uint8_t)i; }
COLD static void arp_write(genome_t *g, int rate, int s)      /* its speed and its shape are drawn before, so that no judge has a favourite */
{
    static const uint8_t RUN[4] = {1, 2, 4, 8};
    arp_t *a = &g->arp;
    const int w = g->world, slow = w == W_DUB || w == W_DRIFT, role = a->role;
    memset(a, 0, sizeof *a);
    a->role = (uint8_t)role;
    a->rate = (uint8_t)rate;
    arp_sel(a, ARPS[s][ri(4)]);
    arp_oct(a);
    if (a->nsel > 9) { a->noct = 1; a->oct[0] = 0; }      /* (a melody has its octaves in it) */
    arp_vel(a);
    arp_gate(a, slow ? 60 : 38, slow ? 88 : 62);
    arp_rests(a, a->rate <= 12 ? "xxxxxxxx" : pc(38) ? ARPR5[ri(NOF(ARPR5))] : ARPR16[ri(NOF(ARPR16))]);
    a->run = RUN[a->nsel % 4 == 0 && a->non % 8 == 0 ? ri(3) : 1 + ri(3)];
    if (pc(w == W_PSY ? 45 : 22) && a->rate >= 16) a->rat = (uint16_t)(1u << rr(9, 15));      /* a stutter, near the end of a bar */
    a->snd = ARP_SND[w][ri(6)];
    if (a->snd == g->lsnd) a->snd = ARP_SND[w][ri(6)];      /* somebody else, if possible */
    if (a->snd == 2 || a->snd == 15 || a->snd >= 17) a->tie = (uint16_t)(1u << rr(3, 7) | (pc(50) ? 1u << rr(9, 15) : 0u));
    a->half = (uint8_t)(a->rate >= 16 && pc(30));
    a->cut = (uint8_t)rr(38, 60); a->res = (uint8_t)rr(35, 68); a->dec = (uint8_t)rr(30, 62);
}
/* is it one? Played for four bars on a plain chord: it should range, but not over the whole keyboard, land low where the bar
 * begins, repeat no note three times running, and not come round in under half a bar */
COLD static int arp_judge(const genome_t *g)
{
    const arp_t *a = &g->arp;
    int i, n = 0, lo = 99, hi = -99, was = -99, was2 = -99, score = 0, up = 0;
    uint32_t seen = 0;
    for (i = 0; i < a->rate * 4; i++) {
        const int t = i % (a->rate * a->run), v = a->sel[t % a->nsel] + 4 * a->oct[t % a->noct];
        if (!(a->on >> (t % a->non) & 1u)) continue;
        n++; if (v < lo) lo = v;
        if (v > hi) hi = v;
        seen |= 1u << (v + 4);
        if (v == was && v == was2) score -= 6;
        if (n > 1 && (v - was > 7 || was - v > 7)) score -= 2;
        if (v > was) up++;
        if (i % a->rate == 0) score += v <= 1 ? 8 : v <= 4 ? 3 : -2;
        was2 = was; was = v;
    }
    score += hi - lo < 3 ? -20 : hi - lo > 10 ? -15 : 8;
    score += bits(seen) < 4 ? -8 : bits(seen) > 8 ? -4 : 6;
    if (n * 100 < a->rate * 4 * 58) score -= 10;
    if (up * 4 < n || up * 4 > n * 3 + n / 2) score -= 4;
    if (a->nsel * a->noct < a->rate / 2 && a->noct < 2) score -= 5;
    return score;
}
/* how the lead's sound and the arp's move by themselves (play.c motion()): the filter's path and how many bars it takes, a
 * quicker pulse in it, how far, and how many bars the sound takes to turn into something else and back */
COLD static void grow_motion(genome_t *g)
{
    static const uint8_t SHAPE[NW][4] = {{1, 3, 1, 0}, {0, 1, 0, 3}, {0, 2, 1, 0}, {1, 0, 3, 1}, {2, 0, 1, 2}, {1, 3, 1, 3}}, WOB[NW] = {25, 45, 85, 20, 55, 15};
    int k;
    for (k = 0; k < 2; k++) {
        uint8_t *m = g->mot[k];
        m[0] = SHAPE[g->world][ri(4)];
        m[1] = (uint8_t)(m[0] == 0 ? 3 + ri(3) : 1 + ri(4));      /* a sweep takes 8, 16 or 32 bars; a wave 2 to 8 */
        m[2] = (uint8_t)ri(6);
        m[3] = (uint8_t)(pc(WOB[g->world]) ? rr(30, 90) : 0);
        m[4] = (uint8_t)rr(35, 95);
        m[5] = (uint8_t)ri(5);
    }
}
COLD static void song_arp(genome_t *g)           /* the best of several */
{
    const int w = g->world, slow = w == W_DUB || w == W_DRIFT, h = ri(100), k = ri(100), r0 = ARP_RATE[w][0], r1 = r0 + ARP_RATE[w][1], r2 = r1 + ARP_RATE[w][2], rate = h < r0 ? 16 : h < r1 ? 24 : h < r2 ? 8 : 12;
    arp_t keep_;
    int i, top = -1000, shape;
    /* the shape: psy likes a pedal and a cross-rhythm, techno a broken one, drift a wave */
    shape = slow ? (k < 35 ? AS_WAVE : k < 60 ? AS_ROLL : k < 80 ? AS_BROKEN : k < 90 ? AS_CROSS : AS_FALL)
        : w == W_PSY ? (k < 22 ? AS_PEDAL : k < 44 ? AS_CROSS : k < 62 ? AS_ROLL : k < 78 ? AS_TUNE : k < 90 ? AS_WAVE : AS_FALL)
        : (k < 24 ? AS_BROKEN : k < 44 ? AS_ROLL : k < 60 ? AS_TUNE : k < 74 ? AS_CROSS : k < 86 ? AS_WAVE : k < 95 ? AS_PEDAL : AS_FALL);
    for (i = 0; i < 6; i++) { int s; arp_write(g, rate, shape); s = arp_judge(g) + ri(8); if (s > top) { top = s; keep_ = g->arp; } }
    g->arp = keep_;
}
COLD static void grow_arp(genome_t *g)           /* every tune has one; whether the band uses it is the role: 0 no (a key brings it in) */
{
    const int h = (int)(ax_hash(g->raw * 271u + 9u + g->world) % 100u);
    rseed(g->world, gid(g), 45);
    g->arp.role = (uint8_t)(h < ARP_HAS[g->world][0] ? 1 : h < ARP_HAS[g->world][0] + ARP_HAS[g->world][1] ? 2 : 0);
    song_arp(g); grow_motion(g);
}
COLD static int arp_vary(genome_t *g, const genome_t *h)      /* one lane is turned for another; the notes stay the tune's */
{
    arp_t *a = &g->arp;
    const int role = a->role;
    *a = h->arp; a->role = (uint8_t)role;
    switch (ri(7)) {
    case 0: arp_oct(a); return 2;
    case 1: arp_vel(a); return 1;
    case 2: arp_gate(a, 34, 80); return 3;
    case 3: if (a->rate >= 16) arp_rests(a, ARPR16[ri(NOF(ARPR16))]); return 1;
    case 4: { int i; for (i = 0; i < a->nsel / 2; i++) { const uint8_t t = a->sel[i]; a->sel[i] = a->sel[a->nsel - 1 - i]; a->sel[a->nsel - 1 - i] = t; } return 2; }      /* backwards */
    case 5: if (a->rate >= 16) a->rat ^= (uint16_t)(1u << rr(8, 15)); return 1;
    default: return 5;                           /* as written */
    }
}
