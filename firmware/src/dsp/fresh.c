/* SPDX-License-Identifier: GPL-3.0-only */
/* Brand-new tunes, written while the band plays. The main loop calls ax_write() once a picture: it writes a tune (grow()) and
 * marks it, with the critic that chose the picked ones; the best of a few dozen waits here until it is asked for, or until the
 * tune now playing ends. A tune is its number and the power-on's luck, so all that waits is numbers.
 * The render interrupts this and may write music itself (an evolution, the next tune), with the same scratch: it counts `pen`,
 * and a tune written across that is thrown away and written again. */
#define NREADY 4
static uint8_t mode_ = AX_PICKED;
static volatile uint32_t pen;
static volatile uint16_t ready[NW][NREADY];      /* 0: none */
static uint16_t deal_at[NW];                     /* where each world's deck was left */
void ax_mode(int m) { mode_ = (uint8_t)m; }
typedef struct { uint16_t r, n, b; uint8_t world, kind, prog, ls, bs, cs; } look_t;      /* what the ear would call the same: rhythm, notes, bass line, chords, sounds */
static EN_POOL struct {
    genome_t g; look_t now, best, seen[24];
    uint32_t count; int value; uint16_t number, was; uint8_t world, kind, open, tries, total, at, was_w;
} wr;
COLD static uint32_t stir(uint32_t h, const void *p, int n) { const uint8_t *b = p; while (n--) h = ax_hash(h ^ *b++) + 0x9E3779B9u; return h; }
COLD static void look(look_t *k, const genome_t *g)
{
    const mlane_t *m = &g->m[1];
    k->world = g->world; k->kind = (uint8_t)(g->hook ? 2 : g->sung);
    k->r = (uint16_t)(g->hook ? ax_hash(g->con) : ax_hash(m->on + m->len));
    k->n = (uint16_t)(g->sung || g->world == W_DNB ? stir(1, g->mel[0], 24) : stir(m->on, m->deg, 32));
    k->b = (uint16_t)stir(g->m[0].on, g->m[0].deg, 32);
    k->prog = (uint8_t)stir(3, g->prog, 4); k->ls = g->lsnd; k->bs = g->bsnd; k->cs = g->csnd;
}
COLD static int alike(const look_t *a)           /* to the last few of its world, the latest most */
{
    int i, j = 0, c = 0;
    for (i = 0; i < 24 && j < 6; i++) {
        const look_t *o = &wr.seen[(wr.at + 23 - i) % 24];
        if (o->world != a->world || !o->r) continue;
        j++;
        c += ((o->r == a->r) * 100 + (o->n == a->n) * 200 + (o->b == a->b) * 130 + (o->prog == a->prog) * 40 + (o->ls == a->ls) * 40 + (o->bs == a->bs) * 30 + (o->cs == a->cs) * 30) / j;
    }
    return c / 10;
}
COLD static void seen_(const look_t *k) { wr.seen[wr.at] = *k; wr.at = (uint8_t)((wr.at + 1) % 24); }
COLD void ax_took(int w, int number)
{
    int i, k = 0;
    for (i = 0; i < NREADY; i++) if (ready[w][i] != number) ready[w][k++] = ready[w][i];
    while (k < NREADY) ready[w][k++] = 0;
    if (wr.open && wr.world == w && wr.number == number) { seen_(&wr.best); wr.open = 0; }
}
COLD static void begin(int w)                    /* the next one: a melody (or techno's stabs) as often as among the picked */
{
    static const uint8_t SHARE[NW] = {70, 20, 0, 0, 45, 60};
    wr.world = (uint8_t)w;
    wr.kind = (uint8_t)(ax_hash(++wr.count + luck * 3u) % 100u < SHARE[w] ? w == W_TECHNO ? 2 : 1 : 0);
    wr.open = 1; wr.tries = wr.total = 0; wr.value = -10000;
}
COLD static void write_one(void)
{
    static const uint16_t GOAL[NW][3] = {{300, 279, 0}, {299, 0, 259}, {294, 0, 0}, {93, 93, 0}, {329, 309, 0}, {300, 298, 0}};      /* the middle mark of the picked ones, by kind: a riff, a melody, the stabs */
    const int now = ax_world_now, most = wr.world == W_DNB ? 160 : 64;
    uint32_t p;
    int i, n, v;
    if (ax_seed_now != wr.was || now != wr.was_w) {      /* a tune has come on: the next ones should be unlike it */
        wr.was = ax_seed_now; wr.was_w = (uint8_t)now;
        for (i = 0; i < NREADY; i++) if (ready[now][i] == wr.was) break;
        if (i < NREADY) ax_took(now, wr.was); else { look(&wr.now, &ax_g); seen_(&wr.now); }
    }
    if (mode_ == AX_PICKED) return;
    if (!wr.open) {
        for (i = 0; i < 3 * NW; i++) {           /* two for this world; one more, and one for every other; and once more so */
            const int need = i % NW ? i / NW : i / NW + 2;
            if (need && !ready[(now + i) % NW][need - 1]) break;
        }
        if (i == 3 * NW) return;
        begin((now + i) % NW);
        return;
    }
    n = NBEST + (int)(ax_hash(++wr.count + ((uint32_t)luck << 16)) % (65536u - NBEST));
    p = pen;
    BARRIER();
    grow_only(&wr.g, wr.world, n, wr.world == W_DNB ? -1 : wr.kind);
    v = song_mark;
    BARRIER();
    if (p != pen) { wr.count--; return; }
    wr.total++;
    if (v > 0) {
        wr.tries++;
        look(&wr.now, &wr.g);
        v -= GOAL[wr.world][wr.kind] + alike(&wr.now);
        if (v > wr.value) { wr.value = v; wr.number = (uint16_t)n; wr.best = wr.now; }
    }
    if (wr.value < -2 && wr.tries < most && wr.total < 250) return;
    wr.open = 0;
    if (wr.value < -25) return;                  /* none was good enough: another go */
    seen_(&wr.best);
    for (i = 0; i < NREADY; i++) if (!ready[wr.world][i]) { ready[wr.world][i] = wr.number; break; }
}
COLD void ax_write(void)                         /* (a tune takes the FM-1 2 ms: three at a time while few wait) */
{
    int n = 3;
    do write_one(); while (--n && mode_ != AX_PICKED && !ready[ax_world_now][1]);
}
COLD int ax_new(int w, int k)
{
    int i, n;
    if (mode_ == AX_PICKED) return ax_deal(w, deal_at[w], k + 1);
    for (i = 0; i < NREADY && ready[w][i]; i++) if (i == k) return ready[w][i];
    if (k > i || !wr.open || wr.world != w || wr.tries < 8) {      /* asked for before one waits: here and now, from a smaller batch */
        begin(w);
        for (n = 0; n < 40 && wr.open; n++) write_one();
    }
    return wr.value > -25 ? wr.number : ax_deal(w, deal_at[w], k - i + 1);
}
