/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's song writer (part of axo.c, after compose.c): every world's tunes, written as a song and not as eight
 * separate parts. The order is the point: the harmony first, then a hook on one rhythmic idea, then a bass and stabs
 * that fit it. Each is written several times and a critic keeps the best. The rules, and where they come from:
 * GENRES.md. Integers only. */

/* ---- the words: rhythms. x a hit, X one that matters */
static const char *const T_RIFF[] = {            /* techno, a bar */
    "X..x..X...x..x..", "X..x..x.X..x..x.", "..x..X..x..X....", "X.x..x..X.x.....", "..X...x..X..x...", "X...x..X..x...x.",
    "X.....x...X..x..", "..xX..x...xX....", "X..x.xX..x......", "...X..x....X..x.", "X.xX..x.....x...", "..X..x....X..x..",
    "X..X......x..x..", "x..x..X..x..X...", "..X.x...x.X.....", "X......x..X..x.."};
static const int8_t T_SET[][3] = {               /* the pitches: home, the feature, the colour */
    {0, 7, 7}, {0, -1, -1}, {0, 2, 2}, {0, 4, 4}, {0, 2, -1}, {0, 7, 4}, {0, -1, 2}, {0, 1, -1}, {0, 2, 3}, {0, 1, 1}};
static const char *const T_BASSL[] = {
    "..0...0...0...0.", ".000.000.000.000", "..0..0....0..0..", "..00..00..00..00", ".0.0..0..0.0..0.", "..0...0..0..0...",
    "0..0..0...0..0..", "..0...00..0...0.", "...0..0....0..0.", "..0.0...0.0...0."};
static const char *const T_STAB[] = {            /* two bars */
    "......x.........................", "...x......x.....................", "......x..x............x.........", "..x.............................",
    "...x..x............x............", "......x...............x..x......", "..........x..x..................", "......x.........x.....x........."};
/* drum & bass: the melody's rhythm, two bars in eighths. The feet hear this music at half its tempo, so a tune is sung in
 * long notes: X the ones that matter, x on the way, - held, . a breath */
static const char *const D_SAY[] = {
    "X--x--X-----....", "X--x--x-X-----..", "X-x-x--X----....", "..x-x-X--x--....", "X-----x-x-X---..", "x-x-X--x--X---..", "X--X--X---x-x-..",
    "..X--x--X-----..", "X---x-x-X-----..", "x-X--x-X------..", "X--x--..X--x--..", "x-x-X---x-x-X-..", "..x-X---x-X---..", "X-----x-X-------",
    "X--X----..x-X---", "x-X---x-X---....", "X-------..x-X---", "..X-x-X-----x-..", "X--x-X---x-x-...", "X-x-X-----x-X-.."};
static const char *const D_THEN[] = {            /* and how the sentence ends */
    "X--x--X---------", "X-------........", "X-----x-X-------", "X---x---X-------", "X--X------......", "X-x-X-----------", "..x-X-----------", "X--x-X----......", "x-X-------......", "X---X---X-------"};
static const uint8_t D_FORM[] = {0x40, 0x40, 0x44, 0x44, 0x48, 0x40, 0x60};       /* the words of eight bars, two bits each from the first: aaab, abab, a-ab, aa-b */
static const int8_t D_SHAPE[][8] = {             /* contours, in steps of the scale from where the word starts */
    {0, 1, 2, 1, 0, -1, 0, 0}, {0, -1, -2, -1, 0, -1, -2, -2}, {0, 4, 3, 2, 1, 2, 1, 0}, {0, 0, 1, 0, -1, 0, -2, -1}, {0, 2, 1, 0, -1, 0, 1, 0},
    {0, 0, 0, -1, 1, 0, -1, 0}, {0, -1, 0, 2, 1, 0, 1, 0}, {0, 2, 4, 3, 2, 1, 2, 1}, {0, 1, 0, -2, -1, 0, -1, -2}, {0, -2, -1, 0, 1, 0, -1, 0},
    {0, 3, 2, 3, 1, 0, 1, 0}, {0, 0, 2, 1, 0, -1, 0, 0}, {0, -1, 1, 0, -1, -2, -1, 0}, {0, 2, 1, 2, 4, 3, 2, 1}};
static const int8_t D_LINE[][4] = {{0, 0, 1, -1}, {0, 1, 2, 0}, {0, -1, 0, -1}, {0, 0, 2, 1}, {0, -1, -2, -2}, {0, 1, 0, -1}, {0, 0, 0, 0}, {0, 2, 1, 0}};      /* and where each word starts */
static const char *const D_BASSL[] = {           /* two bars; N: the step that leads to the next chord */
    "0.........0....N0.........0....N", "0.....0...0.....0.....0...0....N", "0..0......0.....0..0......0....N", "0.........0..0..0.....0...0....N",
    "0..0..U...0.....0..0..U...0....N", "0.............0.0.........0....N", "0.....4...0.....0.....4...0....N", "0.......0.0.....0.......0.0..U.N"};
static const char *const D_WOB[] = {             /* for a wobble: a call, room for the drums (=: silence), an answer. Two bars */
    "0.......=.0.0.=.0.....=...0.4..N", "0.....=...0...=.0..0..=...U...0.", "0...0...=.0.....=.....0...0..0.N", "0..0..=...0.....0..0..=...4...2.",
    "0.........=.0.=.0.....0...=.0..N", "0.....0...=.....0.....0...U.4.0."};
static const char *const D_RUN[] = {             /* what the second bar becomes at the end of eight */
    "0..0..2...4..2.N", "0..0..0..0..4..N", "0.....0...2.4..N", "0.0...0.2...4..N"};
static const char *const D_CHD[] = {             /* the chords struck, two bars */
    "x...............x...............", "x...............x.........x.....", "x.....x.........x.....x.........", "x..x............x..x............", "x.........x.....x..............."};
/* the loops, and the B parts each may turn to: the same family, another way in */
static const int8_t D_PROG[][4] = {{0, 5, 2, 6}, {0, 6, 5, 6}, {0, 3, 5, 6}, {0, 5, 3, 6}, {0, 2, 5, 6}, {5, 6, 0, 0}, {0, 0, 5, 6}, {0, 3, 0, 4}, {3, 5, 0, 6}, {5, 3, 0, 6}, {5, 6, 0, 2}};
static const uint8_t D_B[][2] = {{8, 10}, {9, 0}, {10, 5}, {5, 10}, {8, 9}, {0, 4}, {8, 9}, {5, 10}, {0, 1}, {0, 4}, {3, 2}};
/* ---- the other four worlds' words. A sung line is two bars in eighths, as above; a riff is a bar of sixteenths */
static const char *const U_SAY[] = {             /* dub: a few notes, then the echo has the room */
    "..X-x-X-........", "x-X---..........", "..x-X-......x-X-", "X-..x-X-........", "....x-x-X---....", "..X-..X-x-......", "x-x-X-..........", "X---x-..X-......",
    "..x-x-X---......", "X-x---X-........"};
static const char *const U_THEN[] = {"..X-x-X-----....", "X-------........", "..x-x-x-X---....", "x-X-x---X-------", "X---x-X-----...."};
static const uint8_t U_FORM[] = {0x88, 0x48, 0x68, 0x98, 0x48};                   /* a-a-, a-ab, a--b, a-b- */
static const char *const E_SAY[] = {             /* electro: a machine speaks, a syllable at a time */
    "X-x-X-x-X---....", "x-x-X---x-x-X---", "X-X-x-X-..x-X-..", "X---X---x-x-X---", "..x-x-X-x-X-....", "X-x-..X-x-..X---", "x-x-x-X-....X---", "X-..X-..x-x-X---",
    "x-X-x-X-X-------", "X---x-x-X---...."};
static const char *const E_THEN[] = {"X-x-X-------....", "X---X---X-------", "x-x-X---........", "X-x-x-x-X-------"};
static const uint8_t E_FORM[] = {0x40, 0x44, 0x48, 0x60, 0x40};
static const char *const R_SAY[] = {             /* drift: long ones, far apart */
    "X-------x---X---", "....X---x-X-----", "X---x-X---------", "..X-----x---X---", "X-----x-X-------", "........X---x-X-", "x---X-----------", "X---X---x-------",
    "X-----x---X-----", "....x---X-------"};
static const char *const R_THEN[] = {"X---------------", "X-------X-------", "x-X-------------", "X-----x-X-------", "x---X-----------"};
static const uint8_t R_FORM[] = {0x88, 0x48, 0x98, 0x68, 0x44, 0x48};
static const char *const P_RIFF[] = {            /* psy: between the kicks */
    "..x.X.x...x.X.x.", "..xx..x...xx..x.", "x.x..x.xx.x..x..", "..x..x..x..x..x.", "..X.xx....X.xx..", "x..x..x.x..x..x.", "..xxX...x.xxX...", "..x...x.X.x...x.",
    "x.xx..x.x.xx....", "..X..X..X.x.X...", "..x.xx.x..x.x...", "x.x.X..x..x.X.x."};
static const int8_t P_SET[][4] = {               /* home and three others, in the order they turn up */
    {0, 1, -1, 7}, {0, 4, 6, 7}, {0, 1, 2, 1}, {0, 2, 1, 4}, {0, 7, 6, 4}, {0, -1, 1, 7}, {0, 4, 5, 4}, {0, 1, 4, 1}, {0, 7, 1, 8}};
static const char *const E_RIFF[] = {
    "X..x..X...x.x...", "x.x.X..x..x.X...", "X.xx..x.X..x....", "..X..X..x.X.x...", "X...x.x...X.x.x.", "x..X..x..X..x.x.", "X.x...X.x.x.....", "X..x..X..x..X.x.",
    "x.xx..X...x.X...", "X.x..xX...x....."};
static const int8_t E_SET[][3] = {{0, 2, -1}, {0, -1, 2}, {0, 3, 2}, {0, 4, 2}, {0, 7, -1}, {0, 2, 4}, {0, 7, 2}, {0, 4, -1}};
/* bass: L the fifth below, b the seventh below, = silence */
static const char *const U_BASSL[] = {           /* dub: a tune of its own, and it knows when to stop */
    "0.....0...2...=.0.....L...b...=.", "0..0..2...0...=.0..0..L...=.....", "..0...0.4...=.2.0.....=.........", "0.......2.0...=.b.......L...b.=.",
    "0...0...2...4...2...0...=.......", "0.....2.0...=.L.0.....=.....b...", "0..0..=...0..2..4..2..0...=.....", "......0.0...=...2.....0.b...=...",
    "0...=.0.....L...0...=.0...2.b...", "0.........=.0.2.0...=.......L.b."};
static const char *const U_RUN[] = {"0.....2...4...=.", "L...b...0...=...", "0..0..2..4..2.=.", "4.....2...0.=..."};
static const char *const E_BASSL[] = {           /* electro: with the kick, three to five pitches */
    "0.....0...0.....0.....0...2.b...", "0..0..0...b.0...", "0.0...0...0.2...", "0.....0.U.0...b.", "0..0....0.0..0.b", "0.....0...0..0..0.....2...3...2.",
    "0..U..0...0.b...", "0.0...0..b0.....0.0...0..2..3...", "0.....U...0.0...", "0..0..2...0...b."};
static const char *const P_BASSL[] = {".000.000.000.000", ".000.000.000.000", ".000.000.000.00.", ".000.000.000.00U", "..00..00..00..00", ".000.00U.000.000"};
static const char *const R_BASSL[] = {
    "0...............................", "0...............0.........4.....", "0.............0.0.........b.....", "0.......4.......0...............", "0.........0.....0..............."};
/* the chords struck, two bars */
static const char *const U_STAB[] = {
    "..x..x..................x.......", "...x..x............x............", "....x.......x.......x.......x...", "..x...x...x...x...x...x...x...x.", "......x..x............x.........",
    "...x......x........x............", "..x.....x.........x.....x..x....", "...x..x............x..x....x...."};
static const char *const E_STAB[] = {
    "x...............x...............", "..x..x....x.......x..x..........", "x..x............x..x..x.........", "......x...x...........x...x.....", "x.......x..x....x..............."};
static const char *const P_STAB[] = {
    "x...............x...............", "x...............................", "..x...x...x...x...x...x...x...x.", "x..x..x.x..x..x.x..x..x.x..x..x.", "x.......x.......x.......x..x...."};
static const char *const R_CHD[] = {
    "x...............................", "x...............x...............", "x.....................x.........", "x.........x.....x...............", "x..............................."};
/* the harmony. {A's four, B's four}. Drift's are by mode: a mode is its chords */
static const int8_t U_PROG[][2][4] = {
    {{0, 0, 0, 0}, {3, 3, 0, 0}}, {{0, 0, 0, 0}, {6, 6, 0, 0}}, {{0, 0, 3, 3}, {6, 6, 3, 3}}, {{0, 3, 0, 3}, {3, 3, 4, 4}}, {{0, 0, 6, 3}, {3, 3, 0, 0}},
    {{0, 0, 3, 4}, {3, 3, 6, 6}}, {{0, 6, 5, 4}, {3, 3, 0, 0}}, {{0, 0, 5, 4}, {3, 3, 0, 4}}};       /* the last two in the minor only: in the dorian the sixth is diminished */
static const int8_t P_PROG[][2][4] = {
    {{0, 0, 0, 0}, {6, 6, 0, 0}}, {{0, 0, 0, 0}, {1, 1, 0, 0}}, {{0, 0, 0, 1}, {3, 3, 0, 0}}, {{0, 0, 0, 0}, {3, 3, 1, 1}}, {{0, 0, 0, 6}, {1, 1, 6, 6}}, {{0, 0, 1, 0}, {6, 6, 1, 1}}};
static const int8_t E_PROG[][2][4] = {           /* sung */
    {{0, 0, 5, 6}, {3, 3, 5, 5}}, {{0, 5, 6, 4}, {3, 5, 0, 0}}, {{0, 6, 5, 4}, {3, 3, 6, 6}}, {{0, 0, 3, 4}, {5, 6, 0, 0}}, {{0, 5, 3, 4}, {5, 5, 6, 6}}, {{0, 2, 5, 4}, {3, 3, 0, 0}}};
static const int8_t R_PROG[4][5][4] = {
    {{0, 5, 2, 3}, {0, 3, 5, 4}, {0, 0, 5, 3}, {0, 2, 5, 3}, {5, 2, 0, 0}}, {{0, 3, 0, 3}, {0, 0, 3, 3}, {0, 6, 3, 0}, {0, 2, 3, 3}, {3, 3, 0, 0}},
    {{0, 1, 0, 1}, {0, 1, 5, 4}, {0, 0, 1, 1}, {5, 4, 0, 1}, {0, 2, 1, 1}}, {{0, 2, 3, 3}, {0, 2, 5, 3}, {3, 3, 0, 0}, {0, 0, 3, 3}, {5, 2, 3, 0}}};

/* what a world's melody is made of, and what its critic wants: notes in eight bars, how many of them lean off the beat (%), pitches */
typedef struct { const char *const *say, *const *then; const uint8_t *form; uint8_t nsay, nthen, nform, n0, n1, lean0, lean1, p0, p1; } sung_t;
static const sung_t SU[NW] = {
    [W_DUB] = {U_SAY, U_THEN, U_FORM, NOF(U_SAY), NOF(U_THEN), NOF(U_FORM), 5, 10, 20, 70, 3, 5},
    [W_DNB] = {D_SAY, D_THEN, D_FORM, NOF(D_SAY), NOF(D_THEN), NOF(D_FORM), 11, 19, 15, 42, 4, 6},
    [W_ELECTRO] = {E_SAY, E_THEN, E_FORM, NOF(E_SAY), NOF(E_THEN), NOF(E_FORM), 13, 21, 20, 60, 3, 6},
    [W_DRIFT] = {R_SAY, R_THEN, R_FORM, NOF(R_SAY), NOF(R_THEN), NOF(R_FORM), 4, 10, 0, 45, 3, 5}};

/* a melody lane's silent steps take the pitch before them: Busy can wake one and it will belong */
COLD static void lane_fill(mlane_t *m)
{
    int i, k, d = 0;
    for (k = 0; k < 2; k++)
        for (i = 0; i < 32; i++) { if (m->on >> i & 1u) d = m->deg[i]; else m->deg[i] = (int8_t)d; }
}

/* ---- the hook */
COLD static void techno_hook(genome_t *g)
{
    mlane_t *m = &g->m[1], *a = &g->alt[1];
    const int el = g->world == W_ELECTRO;
    const char *f = el ? E_RIFF[ri(NOF(E_RIFF))] : T_RIFF[ri(NOF(T_RIFF))];
    const int8_t *set = el ? E_SET[ri(NOF(E_SET))] : T_SET[ri(NOF(T_SET))];
    int i, n = 0, at[16], f1, f2, tail;
    memset(m, 0, sizeof *m);
    f2 = pc(45) ? ri(16) : 99;                   /* one light note of the word may be left unsaid */
    for (i = 0; i < 16; i++) if (f[i] != '.' && !(i == f2 && f[i] == 'x')) at[n++] = i;
    f1 = n / 2 + ri(n - n / 2);                  /* the feature falls in the bar's second half: the riff goes somewhere */
    f2 = pc(55) ? rr(1, n - 1) : -1;
    if (f2 == f1) f2 = -1;
    for (i = 0; i < n; i++) {
        const int s = at[i], d = i == f1 ? set[1] : i == f2 ? set[2] : set[0];
        const uint32_t b = 1u << s | 1u << (s + 16);
        m->on |= b; m->deg[s] = m->deg[s + 16] = (int8_t)d;
        if (f[s] == 'X' || i == f1) m->acc |= b;
        if (g->lsnd <= 2 && i && at[i - 1] == s - 1) m->sld |= b;
    }
    if (pc(40)) {                                /* the second bar leaves the feature out, or turns it */
        if (pc(50)) m->on &= ~(1u << (at[f1] + 16)); else m->deg[at[f1] + 16] = set[2] == set[1] ? set[0] : set[2];
    }
    m->len = 32;
    lane_fill(m);
    *a = *m;                                     /* three times the same, and the fourth ends another way */
    tail = 24 + ri(3) * 2;
    switch (ri(4)) {
    case 0: a->on &= (1u << tail) - 1u; break;                                            /* it stops short */
    case 1: for (i = tail; i < 32; i++) if (a->on >> i & 1u) a->deg[i] = set[1]; break;    /* it stays up there */
    case 2: a->on |= 1u << 30; a->deg[30] = set[1]; a->acc |= 1u << 30; break;             /* a pickup home */
    default: a->on |= 1u << 28 | 1u << 30; a->deg[28] = set[2]; a->deg[30] = set[0]; break;
    }
    a->on |= m->on & 0x00FFFFFFu;
    lane_fill(a);
    m->gate = a->gate = (uint8_t)(g->lsnd == 7 ? 70 : rr(38, 62));
}
/* how a held degree sits on a chord of the key: 0 its colour, 1 and 2 at home, 3 bearable, 7 and up it rubs */
static int fits(int scale, int root, int deg)
{
    static const uint8_t MIN[12] = {2, 9, 1, 0, 9, 3, 8, 1, 9, 4, 1, 9}, MAJ[12] = {2, 9, 1, 9, 0, 9, 5, 1, 9, 2, 2, 2};
    static const uint8_t SUS[12] = {2, 9, 1, 9, 7, 0, 9, 1, 9, 2, 1, 9};      /* the seventh degree is played with its fourth, never its third */
    const int r = ax_semi(scale, root), third = ax_semi(scale, root + 2) - r, iv = ((ax_semi(scale, deg) - r) % 12 + 12) % 12;
    return root % 7 == 6 ? SUS[iv] : third == 3 ? MIN[iv] : MAJ[iv];
}
static int chord_of(const genome_t *g, int part, int slot, int step)
{
    const int b = slot * 2 + (step >> 4);
    if (b == 7 && g->turn[part] >= 0) return g->turn[part];
    return (part ? g->progb : g->prog)[(g->cbars == 2 ? b : b / 2) & 3];
}
static int held(const mlane_t *m, int k) { int n = 1; while (k + n < 32 && (m->nx >> (k + n) & 1u)) n++; return n; }
static int sits(const genome_t *g, int part, int slot, int k, int n, int deg)                /* over all the chords it is held through */
{
    const int a = fits(g->scale, chord_of(g, part, slot, k), deg), b = fits(g->scale, chord_of(g, part, slot, k + n - 1), deg);
    return a > b ? a : b;
}
COLD static int word(mlane_t *m, const char *s)
{
    int i, n = 0;
    memset(m, 0, sizeof *m);
    for (i = 0; i < 16; i++) {
        const uint32_t b = 1u << (2 * i);
        if (s[i] == '.') continue;
        if (s[i] == '-') { m->nx |= 3u * b; continue; }
        m->on |= b; m->nx |= 2u * b; m->deg[2 * i] = (int8_t)n++;
        if (s[i] == 'X') m->acc |= b;
    }
    m->len = 32; m->gate = 95;
    lane_fill(m);
    return n;
}
/* the melody: one word said over each chord, fitted to it, and an ending. The B part says the same words higher */
COLD static void sung_hook(genome_t *g)
{
    const sung_t *u = &SU[g->world];
    const int8_t *sh[2], *line = D_LINE[ri(NOF(D_LINE))];
    const int start = ri(5), lift = rr(1, 2), then = ri(u->nthen);
    int p, j, k, prev = 0;
    word(&g->m[1], u->say[ri(u->nsay)]);
    word(&g->alt[1], u->then[then]);
    sh[0] = D_SHAPE[ri(NOF(D_SHAPE))]; sh[1] = D_SHAPE[ri(NOF(D_SHAPE))];
    g->form = u->form[ri(u->nform)];
    g->sung = 1; g->altn[1] = 1;
    memset(g->mel, 0, sizeof g->mel);
    for (p = 0; p < 2; p++) for (j = 0; j < 4; j++) {
        const int w = g->form >> (2 * j) & 3;
        const mlane_t *m = w == 1 ? &g->alt[1] : &g->m[1];
        int first = !(p || j);
        for (k = 0; k < 32; k++) if (m->on >> k & 1u) {
            const int i = m->deg[k], n = held(m, k), want = start + line[j] + p * lift + sh[w == 1][i];
            int d, best = want, low = 999;
            for (d = want - 2; d <= want + 2; d++) {
                const int jump = ax_semi(g->scale, d) - ax_semi(g->scale, prev), far = d > want ? d - want : want - d;
                int c = far * 3 + (n >= 4 || (m->acc >> k & 1u) ? sits(g, p, j, k, n, d) * 2 : sits(g, p, j, k, n, d) / 3);
                if (!first && (jump > 7 || jump < -7)) c += 6;
                if (d < -3 || d > 7) c += 12;
                if (c < low) { low = c; best = d; }
            }
            g->mel[p][j][i] = (int8_t)best;
            if (w != 2) { prev = best; first = 0; }
        }
    }
}
/* psy: a cell between the kicks, home most of the time and three other pitches in turn, said twice; then its answer, higher,
 * or the same with another end. An acid line slides a quarter to a third of its notes */
COLD static void psy_hook(genome_t *g)
{
    mlane_t *m = &g->m[1], *a = &g->alt[1];
    const char *f = P_RIFF[ri(NOF(P_RIFF))], *f2 = pc(45) ? P_RIFF[ri(NOF(P_RIFF))] : f;
    const int8_t *set = P_SET[ri(NOF(P_SET))];
    const int away_ = rr(30, 50), up = pc(35) ? 7 : 0;
    int i, bar_, t = 0;
    memset(m, 0, sizeof *m);
    for (i = 0; i < 16; i++) if (f[i] != '.') {
        const int d = i > 1 && pc(away_) ? set[1 + t++ % 3] : 0;
        const uint32_t b = 1u << i | 1u << (i + 16);
        m->on |= b; m->deg[i] = m->deg[i + 16] = (int8_t)d;
        if (f[i] == 'X' || (d && pc(50))) m->acc |= b;
        if (g->lsnd <= 2 && i && pc(28)) m->sld |= b;
    }
    for (i = 29 + ri(3); i > 24; i--) if (m->on >> i & 1u) { m->deg[i] = (int8_t)(m->deg[i] ? 0 : set[1]); break; }      /* one note of it changes */
    m->len = 32; lane_fill(m);
    *a = *m;
    if (f2 != f) {                               /* another voice answers */
        a->on = a->acc = a->sld = 0; t = 1;
        for (bar_ = 0; bar_ < 32; bar_ += 16) for (i = 0; i < 16; i++) if (f2[i] != '.') {
            const uint32_t b = 1u << (i + bar_);
            a->on |= b; a->deg[i + bar_] = bar_ ? a->deg[i] : (int8_t)(pc(away_) ? set[1 + t++ % 3] : up);
            if (f2[i] == 'X') a->acc |= b;
        }
    } else for (i = 16; i < 32; i++) if (a->on >> i & 1u) a->deg[i] = (int8_t)(i < 24 ? a->deg[i] + (up ? 7 : 0) : set[1 + (i & 1)]);
    for (i = 0; i < 32; i++) if (a->deg[i] > 9) a->deg[i] -= 7;
    lane_fill(a);
    m->gate = a->gate = (uint8_t)(g->lsnd == 7 ? 62 : rr(38, 58));
}
/* dub and drift, when nobody sings: a few notes on a loop whose length is not the bar's, so it never falls the same way
 * twice on the chords. The player bends a note that would rub (fits) */
COLD static void loop_hook(genome_t *g)
{
    static const int8_t PE[2][8] = {{-3, -1, 0, 2, 3, 4, 6, 7}, {-3, -2, 0, 1, 2, 4, 5, 7}};      /* the pentatonics */
    static const uint8_t LEN[4] = {20, 22, 26, 28};
    const int8_t *p = PE[ax_semi(g->scale, 2) == 4];
    mlane_t *m = &g->m[1];
    int i, at, k = rr(2, 5), n = g->world == W_DUB ? rr(3, 5) : rr(3, 4);
    memset(m, 0, sizeof *m);
    m->len = LEN[ri(4)]; m->gate = 95;
    for (i = 0, at = 2 * ri(2); i < n && at < m->len - 2; i++) {
        m->on |= 1u << at; m->deg[at] = p[k];
        if (!i) m->acc |= 1u << at;
        k += pc(50) ? 1 : -1; if (pc(30)) k += pc(50) ? 1 : -1;
        if (k < 0) k = 1; if (k > 7) k = 6;
        at += 2 * (g->world == W_DUB ? rr(1, 3) : rr(2, 3));
    }
    lane_fill(m);
    g->alt[1] = *m; g->altn[1] = 0; g->sung = 0;
}
/* the stabs' riff as a hook: the lead only answers, once in two bars */
COLD static void techno_ping(genome_t *g)
{
    mlane_t *m = &g->m[1];
    const int s = 16 + rr(3, 6) * 2 - pc(50), d = pc(50) ? 7 : 4;
    memset(m, 0, sizeof *m);
    m->on = m->acc = 1u << s; m->deg[s] = (int8_t)d;
    if (pc(50)) { m->on |= 1u << (s + 3); m->deg[s + 3] = (int8_t)(pc(50) ? d : 0); }
    m->len = 32; m->gate = 45;
    lane_fill(m);
    g->alt[1] = *m;
}

/* ---- the critic. Each score starts from 100; what listeners forgive least costs most */
static int away(int x, int lo, int hi) { return x < lo ? lo - x : x > hi ? x - hi : 0; }
/* a melody: could you sing it back? */
COLD static int judge_sung(const genome_t *g)
{
    const sung_t *u = &SU[g->world];
    const int maj = ax_semi(g->scale, 2) == 4;
    int p, j, k, s = 100;
    for (p = 0; p < 2; p++) {
        int n = 0, moves = 0, steps = 0, lo = 99, hi = -99, tops = 0, topat = 0, prev = 99, was = 0, penta = 0, longs = 0, roots = 0, sum = 0, lean = 0, last = 0, first = 99, turn = 0;
        uint32_t seen = 0;
        int8_t dir[8] = {0};
        for (j = 0; j < 4; j++) {
            const int w = g->form >> (2 * j) & 3;
            const mlane_t *m = w == 1 ? &g->alt[1] : &g->m[1];
            int in = 99;
            if (w == 2) continue;
            for (k = 0; k < 32; k++) if (m->on >> k & 1u) {
                const int i = m->deg[k], d = g->mel[p][j][i], st = ax_semi(g->scale, d), len = held(m, k), c = sits(g, p, j, k, len, d), t = ((d % 7) + 7) % 7;
                if (k & 3) lean++;
                n++; sum += st; seen |= 1u << (d + 8);
                if (first == 99) first = st;
                if (maj ? t != 3 && t != 6 : t != 1 && t != 5) penta++;
                if (len >= 4) {
                    longs++;
                    if (c >= 7) s -= 22; else if (c >= 3) s -= 4;
                    if (t == ((chord_of(g, p, j, k) % 7) + 7) % 7) roots++;
                } else if (c >= 8) s -= 2;
                if (st > hi) { hi = st; tops = 0; topat = j; }
                if (st == hi) tops++;
                if (st < lo) lo = st;
                if (prev != 99) {
                    const int v = st - prev, a = v < 0 ? -v : v;
                    moves++;
                    if (a <= 2) steps++;
                    if (a > 9) s -= 9; else if (a > 7) s -= 4;
                    if (a == 6) s -= 8;
                    if ((was > 4 && v > 2) || (was < -4 && v < -2)) s -= 5;                     /* a leap is answered by a step back */
                    was = v;
                }
                if (in != 99 && w == 0 && i < 8) {                                             /* the word keeps its shape */
                    const int8_t e = (int8_t)(st > in ? 1 : st < in ? -1 : 0);
                    if (j == 0) dir[i] = e; else if (e != dir[i]) turn++;
                }
                in = prev = st; last = c;
            }
        }
        if (!n) return 0;
        s -= turn * 3;
        s -= away(steps * 100 / (moves + 1), 45, 75) / 2;
        s -= away(hi - lo, 7, 12) * 3;
        s -= away(tops, 1, 3) * 3;
        s -= topat == 0 && !p ? 4 : 0;                                                          /* it climbs to something */
        s -= away(bits(seen), u->p0, u->p1) * 5;
        s -= away(n, u->n0, u->n1) * 3;
        s -= away(penta * 100 / n, 72, 100) / 2;
        s -= away(roots * 100 / (longs + 1), 0, 34) / 2;
        s -= away(lean * 100 / n, u->lean0, u->lean1) / 2;                                                  /* some of it leans over the beat, most does not */
        s -= last >= 3 ? 10 : last * 2;                                                         /* it lands */
        s -= away(sum / n, 2, 7) * 4;
        s -= away(first - prev, -7, 7) * 2;                                                     /* and leads round again */
    }
    return s;
}
COLD static int judge_loop(const genome_t *g)    /* only: is it a shape, and is there room */
{
    const mlane_t *m = &g->m[1];
    int i, lo = 99, hi = -99, prev = 99, same = 0, n = 0;
    for (i = 0; i < m->len; i++) if (m->on >> i & 1u) { const int st = ax_semi(g->scale, m->deg[i]); if (st < lo) lo = st; if (st > hi) hi = st; if (st == prev) same++; prev = st; n++; }
    return 100 - away(hi - lo, 4, 12) * 4 - same * 12 - away(n, 3, 5) * 10;
}
COLD static int judge_hook(const genome_t *g)
{
    static const uint8_t WANT[3][10] = {         /* notes in four bars, leaning %, at home %, pitches, the longest gap */
        {18, 22, 65, 85, 58, 74, 2, 3, 4, 8}, {26, 42, 25, 80, 45, 68, 3, 4, 2, 5}, {18, 28, 40, 80, 42, 66, 3, 4, 3, 8}};
    const uint8_t *q_ = WANT[g->world == W_PSY ? 1 : g->world == W_ELECTRO ? 2 : 0];
    int i, s = 100, n = 0, home = 0, sync = 0, leaps = 0, prev = 99, gap = 0, best = 0, lo = 99, hi = -99, half0, half1;
    uint32_t seen = 0;
    for (i = 0; i < 64; i++) {
        const mlane_t *m = i < 32 ? &g->m[1] : &g->alt[1];
        const int k = i & 31;
        if (!(m->on >> k & 1u)) { if (++gap > best) best = gap; continue; }
        gap = 0; n++;
        {
            const int d = m->deg[k], q = k & 3, st = ax_semi(g->scale, d);
            if (d == 0 || d == 7) home++;
            seen |= 1u << (d + 3);
            if (q && !(m->on >> ((k + 4 - q) & 31) & 1u)) sync += q == 2 ? 1 : 2;           /* it leans over an empty beat */
            if (prev != 99 && (st - prev > 7 || prev - st > 7) && !(st - prev == 12 || prev - st == 12)) leaps++;
            prev = st;
            if (st < lo) lo = st;
            if (st > hi) hi = st;
        }
    }
    s -= away(n, q_[0], q_[1]) * 3;
    s -= away(sync * 100 / (n + 1), q_[2], q_[3]) / 3;                      /* the inverted U */
    s -= away(home * 100 / (n + 1), q_[4], q_[5]) / 2;
    s -= away(bits(seen), q_[6], q_[7]) * 8;
    s -= leaps * 5;
    s -= away(hi - lo, 0, 12) * 4;
    s -= away(best, q_[8], q_[9]) * 4;                                        /* room to breathe, but not a hole */
    half0 = bits(g->m[1].on & 0xFFFFu); half1 = bits(g->m[1].on >> 16);
    if (half1 > half0 + 1) s -= 10;                                   /* the first bar states it */
    {   /* a word inside the word: the same small gap heard twice running is what the foot learns */
        int last = -1, was = 0, same = 0;
        for (i = 0; i < 16; i++) if (g->m[1].on >> i & 1u) { if (last >= 0) { if (i - last == was) same++; was = i - last; } last = i; }
        if (!same) s -= 8;
        if (same > 4) s -= 6;
    }
    if (g->world == W_TECHNO) for (i = 0; i < 16; i++) if ((g->m[1].on >> i & 1u) && g->m[1].deg[i] && !(i & 3)) { s -= 6; break; }      /* the note that differs is heard best where the beat is not */
    return s;
}
COLD static int judge_bass(const genome_t *g)
{
    const uint32_t b = g->m[0].on, h = g->hook ? g->con : g->m[1].on, kick = g->d[L_KICK].on;
    const int nb = bits(b), nh = bits(h), both = bits(b & h);
    int s = 100;
    if (g->world == W_DNB) return s - away(both * 100 / (nh + 1), 12, 32) - away(bits(b | h), 12, 18) * 2;
    if (g->world == W_ELECTRO) return s + bits(b & kick) * 4 - away(both * 100 / (nh + 1), 15, 55) - away(bits(b | h), 12, 24) * 2;      /* the bass is the kick's shadow */
    if (g->world == W_DUB) return s - away(both * 100 / (nh + 1), 0, 40) - away(nb, 5, 11) * 4;
    if (g->world != W_TECHNO) return s;
    s -= away(both * 100 / (nh + 1), 25, 45);                         /* some together, some between */
    s -= bits(b & kick) * 5;                                          /* the kick has the beat to itself */
    s -= away(bits(b | h), 14, 26) * 4;
    if (nh > 11 && nb > 14) s -= 25;                                  /* one of them talks, not both */
    return s;
}
COLD static int judge_stab(const genome_t *g)
{
    const uint32_t h = g->m[1].on | (g->alt[1].on & g->m[1].on);
    return 100 - bits(g->con & h) * 18 - bits(g->con & g->d[L_KICK].on) * (g->world == W_TECHNO ? 10 : 0);
}

/* ---- the bass, and the chords */
COLD static void lane_words(mlane_t *m, const char *s, int at)
{
    int i;
    for (i = at; i < 32; i++) {
        const char c = s[(i - at) % (s[16] ? 32 : 16)];
        const uint32_t b = 1u << i;
        m->on &= ~b; m->acc &= ~b; m->nx &= ~b; m->deg[i] = 0;
        if (c == '.') continue;
        if (c == '=') { m->nx |= b; continue; }
        m->on |= b;
        if (c == 'N') { m->nx |= b; m->deg[i] = -1; }
        else m->deg[i] = (int8_t)(c == 'U' ? 7 : c == 'L' ? -3 : c == 'b' ? -1 : c - '0');
        if ((i & 15) == 0 || c == 'U') m->acc |= b;
    }
}
COLD static void song_bass(genome_t *g)
{
    mlane_t *m = &g->m[0], *a = &g->alt[0];
    int i;
    memset(m, 0, sizeof *m);
    m->len = 32;
    if (g->world == W_DNB) {
        lane_words(m, D_BASSL[ri(NOF(D_BASSL))], 0);
        *a = *m;
        lane_words(a, D_RUN[ri(NOF(D_RUN))], 16);
        m->gate = a->gate = 96;
        return;
    }
    if (g->world == W_DUB || g->world == W_DRIFT) {
        lane_words(m, g->world == W_DUB ? U_BASSL[ri(NOF(U_BASSL))] : R_BASSL[ri(NOF(R_BASSL))], 0);
        *a = *m;
        if (g->world == W_DUB) lane_words(a, U_RUN[ri(NOF(U_RUN))], 16);
        m->gate = a->gate = (uint8_t)(g->world == W_DUB ? rr(84, 96) : 100);
        return;
    }
    if (g->world == W_ELECTRO) {
        lane_words(m, E_BASSL[ri(NOF(E_BASSL))], 0);
        for (i = 2; i < 32; i++) if ((m->on >> i & 1u) && pc(g->bsnd == 4 ? 35 : 22)) m->sld |= 1u << i;
        *a = *m;
        for (i = 26; i < 32; i++) { a->deg[i] = (int8_t)(i & 1 ? 7 : pc(50) ? 2 : -1); if (!(i & 1)) a->on |= 1u << i; }       /* the eighth bar runs home */
        m->gate = a->gate = (uint8_t)rr(48, 78);
        return;
    }
    if (g->world == W_PSY) {                     /* one note, and everything is in how it is kept up */
        static const int8_t END[4] = {1, -1, 7, 2};
        const int d = END[ri(4)];
        lane_words(m, P_BASSL[ri(NOF(P_BASSL))], 0);
        *a = *m;
        for (i = pc(50) ? 24 : 28; i < 32; i++) a->deg[i] = (int8_t)(d == 2 && ax_semi(g->scale, 2) == 4 ? 1 : d);
        m->gate = a->gate = (uint8_t)rr(48, 60);
        return;
    }
    lane_words(m, T_BASSL[ri(NOF(T_BASSL))], 0);
    if (pc(35)) {                                /* one note of the bar has its own pitch, always the same one */
        int k = rr(5, 14);
        const int d = pc(60) ? -1 : 2;
        while (k < 16 && !(m->on >> k & 1u)) k++;
        if (k < 16) { m->deg[k] = m->deg[k + 16] = (int8_t)d; }
    }
    for (i = 0; i < 32; i++) if ((i & 3) == 2) m->acc |= m->on & 1u << i;
    *a = *m;
    if (pc(50)) for (i = 28; i < 32; i++) a->deg[i] = 7; else a->on &= 0x0FFFFFFFu;        /* the eighth bar turns round, or leaves a hole */
    m->gate = a->gate = (uint8_t)(bits(m->on) > 18 ? rr(42, 55) : rr(50, 78));
}
COLD static void song_stab(genome_t *g)
{
    dlane_t t;
    if (g->world == W_DNB) fig_drum(&t, D_CHD[ri(NOF(D_CHD))]);
    else if (g->world == W_DUB) fig_drum(&t, U_STAB[ri(NOF(U_STAB))]);
    else if (g->world == W_DRIFT) fig_drum(&t, R_CHD[ri(NOF(R_CHD))]);
    else if (g->world == W_PSY) fig_drum(&t, P_STAB[g->csnd >= 4 && g->csnd != 6 ? ri(2) : 2 + ri(3)]);
    else if (g->world == W_ELECTRO) fig_drum(&t, E_STAB[g->csnd >= 4 && g->csnd != 6 ? 0 : ri(NOF(E_STAB))]);
    else if (g->hook) { fig_drum(&t, T_RIFF[ri(NOF(T_RIFF))]); if (pc(50)) t.on &= ~(1u << (16 + 2 * rr(4, 7))); }
    else fig_drum(&t, T_STAB[ri(NOF(T_STAB))]);
    g->con = t.on;
}
/* how a loop ends: the last chord is what is heard again each time round, so it is a dark one that wants the first chord
 * back. Never the bright seventh degree, whose pull home is pop's. Some move on in the very last bar */
COLD static void loop_end(genome_t *g, int part)
{
    static const int8_t E[3][5][2] = {           /* before i, before VI, before iv: the last chord, and the last bar's */
        {{4, -1}, {3, 4}, {3, -1}, {5, 4}, {3, 4}}, {{4, -1}, {3, 4}, {0, 4}, {3, -1}, {3, 4}}, {{4, 0}, {0, -1}, {4, -1}, {5, 0}, {5, 4}}};
    int8_t *p = part ? g->progb : g->prog;
    const int f = p[0] == 0 ? 0 : p[0] == 5 ? 1 : 2, k = ri(5);
    int i;
    for (i = 0; i < 5; i++) {
        const int8_t *e = E[f][(k + i) % 5];
        if (e[0] == p[2]) continue;              /* a new chord, not the last one again */
        p[3] = e[0]; g->turn[part] = (int8_t)(g->cbars == 3 ? e[1] : -1);
        return;
    }
}
COLD static void song_harmony(genome_t *g)
{
    int i, k;
    memset(g->prog, 0, 4); memset(g->progb, 0, 4);
    g->turn[0] = g->turn[1] = -1;
    g->nprog = 4; g->cbars = 3; g->par = 0;
    if (g->world == W_DNB) {
        k = ri(8);                               /* the A parts start at home, or reach it */
        for (i = 0; i < 4; i++) g->prog[i] = D_PROG[k][i];
        k = D_B[k][ri(2)];
        for (i = 0; i < 4; i++) g->progb[i] = D_PROG[k][i];
        g->cbars = (uint8_t)(pc(85) ? 3 : 2);
        g->cext = (uint8_t)rr(2, 3);
        loop_end(g, 0); loop_end(g, 1);
    } else if (g->world == W_TECHNO) g->cext = (uint8_t)rr(1, 3);
    else {
        const int8_t (*p)[4] = 0;
        g->cext = (uint8_t)rr(2, 3);
        if (g->world == W_DUB) { g->sung = (uint8_t)pc(70); p = U_PROG[ri(g->scale == 0 ? 8 : 6)]; }
        else if (g->world == W_PSY) { p = P_PROG[g->scale == 8 ? 1 + ri(3) : ri(NOF(P_PROG))]; g->cbars = 4; g->cext = 1; }
        else if (g->world == W_ELECTRO) {
            g->sung = (uint8_t)pc(45);
            if (g->sung) { g->scale = 0; p = E_PROG[ri(NOF(E_PROG))]; }
            else { p = P_PROG[ri(NOF(P_PROG))]; g->cext = (uint8_t)rr(1, 2); if (g->scale != 2) { memcpy(g->progb, U_PROG[ri(6)][1], 4); return; } }
        } else {
            const int8_t (*q)[4] = R_PROG[g->scale == 0 ? 0 : g->scale == 1 ? 1 : g->scale == 5 ? 2 : 3];
            g->sung = (uint8_t)pc(60); g->cext = (uint8_t)(pc(25) ? 4 : rr(2, 3));
            k = ri(5); i = (k + 1 + ri(4)) % 5;
            memcpy(g->prog, q[k], 4); memcpy(g->progb, q[i], 4);
            return;
        }
        memcpy(g->prog, p[0], 4); memcpy(g->progb, p[1], 4);
    }
}

/* ---- best of several. The tune's stream (rg) runs on, so a tune is still a pure function of its number */
COLD static int best_of(genome_t *g, int n, void (*write)(genome_t *), int (*judge)(const genome_t *))
{
    static genome_t keep;
    int s, top = -10000;
    while (n--) {
        write(g);
        s = judge(g);
        if (s > top) { top = s; keep = *g; }
    }
    *g = keep;
    return top;
}
COLD static void song_tone(genome_t *g, int l)   /* one player's sound */
{
    if (l == L_CHORD) {
        g->csnd = WD[g->world].chord[ri(4)];
        g->g[G_CCUT] = (uint8_t)rr(40, 60); g->g[G_CDEC] = (uint8_t)rr(g->world == W_TECHNO || g->world == W_PSY || g->world == W_ELECTRO ? 20 : 45, 65); g->g[G_CRES] = (uint8_t)rr(20, 60);
    } else if (l == L_LEAD) {
        static const uint8_t RIFF[NW][4] = {[W_DUB] = {5, 3, 10, 5}, [W_ELECTRO] = {15, 3, 1, 2}, [W_DRIFT] = {10, 3, 10, 12}};      /* who plays when nobody sings */
        g->lsnd = !g->sung && RIFF[g->world][0] ? RIFF[g->world][ri(4)] : WD[g->world].lead[ri(4)];
        g->g[G_LCUT] = (uint8_t)rr(40, 60); g->g[G_LRES] = (uint8_t)rr(35, 70); g->g[G_LDEC] = (uint8_t)rr(30, 60);
    } else {
    g->bsnd = WD[g->world].bass[ri(4)];
    g->g[G_BCUT] = (uint8_t)rr(40, 60); g->g[G_BRES] = (uint8_t)rr(25, 60); g->g[G_BDEC] = (uint8_t)rr(35, 60);
    }
}
COLD static int song_part(genome_t *g, int l)    /* and the part, written to fit the others. The critic's mark */
{
    song_tone(g, l);
    if (l == L_CHORD) return best_of(g, 5, song_stab, g->hook ? judge_bass : judge_stab);
    if (l == L_BASS) return best_of(g, 6, song_bass, judge_bass);
    if (g->hook) { techno_ping(g); return 100; }
    if (g->world == W_DNB || g->sung) return best_of(g, 12, sung_hook, judge_sung);
    if (g->world == W_DUB || g->world == W_DRIFT) return best_of(g, 6, loop_hook, judge_loop);
    return best_of(g, 12, g->world == W_PSY ? psy_hook : techno_hook, judge_hook);
}
/* drum & bass's own list says who is in the band: the chords' rhythm and the bass line (FIT), and the seed of its melody (SING) */
COLD static void song_band(genome_t *g, int fit, int sing)
{
    dlane_t t;
    mlane_t *m = &g->m[0], *a = &g->alt[0];
    rseed(g->world, gid(g), L_CHORD); song_tone(g, L_CHORD);
    fig_drum(&t, D_CHD[fit / 32 % NOF(D_CHD)]); g->con = t.on;
    rseed(g->world, gid(g), L_BASS); song_tone(g, L_BASS);
    memset(m, 0, sizeof *m);
    m->len = 32; m->gate = 96;
    lane_words(m, D_BASSL[fit / 4 % 8], 0);
    *a = *m;
    lane_words(a, D_RUN[fit % 4], 16);
    rseed(g->world, sing, L_LEAD); song_tone(g, L_LEAD); sung_hook(g);
    if ((g->bsnd == 5 || g->bsnd == 6) && ax_hash(g->raw * 77u) % 100u < 38u) {      /* a growling band can have a lead with teeth */
        const uint32_t h = ax_hash(g->raw * 173u) % 100u;
        g->lsnd = (uint8_t)(13u + (ax_hash(g->raw * 131u) & 1u));
        if (h < 60u) g->bsnd = (uint8_t)(h < 32u ? 9 : 10);      /* and those are the dark ones: three in five wub or growl */
    }
}
COLD static void song_drums(genome_t *g, int l)
{
    if (l == L_KICK) { fig_drum(&g->d[l], KICKS[g->world][ri(4)]); g->d[l].on &= ~g->d[l].gho; g->d[l].gho = 0; return; }      /* the plain kick: its extras are fills */
    grow_drums(g, l);
    if (l == L_PERC && (g->smp[3] == S_METAL || g->smp[3] == S_COWB)) {      /* a struck bell is a spice: one tune in seventeen, a cowbell one in ten */
        static const uint8_t ELSE[NW] = {S_RIM, S_SHAKE, S_SHAKE, S_RIM, S_RIM, S_CLICK};
        if (ax_hash(g->raw * 97u + 5u) % 100u >= (g->smp[3] == S_METAL ? 25u : 45u)) g->smp[3] = ELSE[g->world];
    }
}
/* settled once the tune is written: its arpeggio, and not too many bells */
COLD static void song_settle(genome_t *g)
{
    const int w = g->world;
    const uint32_t b = ax_hash(g->raw * 139u + 3u) % 100u;
    if (w == W_TECHNO && g->csnd == 7 && b >= 30u) g->csnd = 1;      /* glass is for pads */
    if (w == W_DUB && g->lsnd == 5 && b >= 40u) g->lsnd = 3;
    if (w == W_DRIFT && !g->sung && g->lsnd >= 9 && b < 40u) g->lsnd = 17;
    if (w == W_PSY && g->lsnd == 7 && b < 45u) g->lsnd = 18;
    if (w == W_ELECTRO && g->lsnd == 3 && b < 50u) g->lsnd = 17;
    if (g->smp[3] == S_METAL && (g->lsnd == 5 || (w == W_TECHNO && g->csnd == 7))) g->smp[3] = S_RIM;      /* never two at once */
    grow_arp(g);
}
static int song_mark;                            /* the last tune's mark, for tools/pick.mjs */
/* kind: only a tune of this kind is wanted (0 a riff, 1 a melody, 2 the stabs have it), any other is left unfinished; -1 any */
COLD static void song_grow(genome_t *g, int kind)
{
    const int w = g->world;
    int l;
    g->song = 1; g->altn[0] = g->altn[1] = 1;
    if (w == W_DNB) g->scale = 0;                /* the loops are natural minor's */
    for (l = 0; l < 4; l++) { rseed(w, gid(g), l); song_drums(g, l); }
    rseed(w, gid(g), 40); song_harmony(g);
    if (w == W_DNB) {
        if (g->luck) {                           /* a brand-new one: a band of the list's, and a melody nobody has heard */
            const uint32_t h = ax_hash((uint32_t)gid(g) + 11u);
            song_band(g, FIT[(h >> 16) % NBEST], (int)(h & 0xFFFFu));
            song_mark = judge_sung(g);
        } else song_band(g, FIT[g->seed % NBEST], SING[g->seed % NBEST]);
        rseed(w, gid(g), L_ATMOS); grow_atmos(g); song_settle(g);
        return;
    }
    g->hook = (uint8_t)(w == W_TECHNO && pc(30));
    if (kind >= 0 && kind != (g->hook ? 2 : g->sung)) { song_mark = -9999; return; }
    rseed(w, gid(g), L_LEAD); song_mark = song_part(g, L_LEAD);
    rseed(w, gid(g), L_CHORD); song_mark += song_part(g, L_CHORD);
    rseed(w, gid(g), L_BASS); song_mark += song_part(g, L_BASS);
    rseed(w, gid(g), L_ATMOS); grow_atmos(g); song_settle(g);
}

/* ---- evolution. A variation is always one step from the tune as written, never a step from the last variation: it
 * can go on all night and not lose its way. Returns what kind, as mutate() */
COLD static void song_home(genome_t *g, const genome_t *h, int l)
{
    if (l < 4) g->d[l] = h->d[l];
    else if (l == L_BASS || l == L_LEAD) { g->m[l == L_LEAD] = h->m[l == L_LEAD]; g->alt[l == L_LEAD] = h->alt[l == L_LEAD]; g->altn[l == L_LEAD] = h->altn[l == L_LEAD];
        if (l == L_LEAD) { g->sung = h->sung; g->form = h->form; memcpy(g->mel, h->mel, sizeof g->mel); } }
    else if (l == L_CHORD) { g->con = h->con; g->cext = h->cext; }
    else if (l == L_ARP) { const uint8_t role = g->arp.role; g->arp = h->arp; g->arp.role = role; }
    if (l == L_PERC) g->smp[3] = h->smp[3];
}
COLD static int song_vary(genome_t *g, const genome_t *h, int l)
{
    int i, k;
    song_home(g, h, l);
    if (l == L_ARP) return arp_vary(g, h);
    if (l == L_LEAD && pc(25)) { const uint8_t dep = g->mot[0][4]; grow_motion(g); memcpy(g->mot[1], h->mot[1], 6); g->mot[0][4] = dep; return 3; }      /* it moves another way */
    if (l >= L_BASS && pc(l == L_LEAD ? 60 : 50)) {                   /* the sound, mostly: the notes are the tune */
        k = l == L_BASS ? G_BCUT : l == L_CHORD ? G_CCUT : l == L_LEAD ? G_LCUT : G_AIR;
        k += ri(3);
        if (l == L_ATMOS) { g->g[G_AIR] = (uint8_t)rr(10, 90); g->g[G_LFO] = (uint8_t)rr(10, 90); return 3; }
        g->g[k] = (uint8_t)CLI(h->g[k] + rr(-26, 26), 18, 86);
        return 3;
    }
    if (pc(30)) return 5;                        /* as written */
    if (l == L_HAT) {
        dlane_t *d = &g->d[l];
        if (pc(50)) { d->on &= ~d->gho; d->rat = 0; } else for (i = 14; i < 32; i += 16) { d->on |= 1u << i; d->acc |= 1u << i; }
        return 1;
    }
    if (l == L_PERC) { song_drums(g, l); return 1; }
    if (l == L_SNARE) { drum_answer(&g->d[l], l); g->d[l].on |= h->d[l].acc; return 1; }
    if (l == L_KICK) return 5;
    if (l == L_CHORD) {
        if (g->world == W_DNB || g->world == W_DRIFT || (g->sung && pc(50))) { g->cext = (uint8_t)(h->cext == 2 ? 3 : 2); return 2; }
        for (k = 0, i = ri(32); k < 32 && bits(g->con) > 1; k++) if (g->con >> ((i + k) & 31) & 1u) { g->con &= ~(1u << ((i + k) & 31)); break; }
        return 1;
    }
    if (l == L_LEAD) {
        mlane_t *a = &g->alt[1];
        if (g->sung) {
            k = ri(3);
            if (k == 0) { g->form = (uint8_t)((g->form & ~0x0Cu) | 0x08u); return 1; }         /* the second word is left out: a breath */
            if (k == 1) { mlane_t *m = &g->m[1]; for (k = 0, i = ri(32); k < 32; k++) if (((m->on & ~m->acc) >> ((i + k) & 31)) & 1u) { m->on &= ~(1u << ((i + k) & 31)); break; } return 1; }
            for (i = 31; i > 0; i--) if (a->on >> i & 1u) {                                   /* it lands on another note of the chord */
                int p;
                for (p = 0; p < 2; p++) { int8_t *d = &g->mel[p][3][a->deg[i]]; const int to = *d + (*d > 2 ? -2 : 2); if (sits(g, p, 3, i, held(a, i), to) < 3) *d = (int8_t)to; }
                break;
            }
            return 2;
        }
        if (!g->altn[1]) {                       /* a loop: one of its notes rests */
            mlane_t *m = &g->m[1];
            for (k = 0, i = ri(m->len); k < m->len; k++) if (((m->on & ~m->acc) >> ((i + k) % m->len)) & 1u) { m->on &= ~(1u << ((i + k) % m->len)); break; }
            return 1;
        }
        if (pc(50)) {                            /* a small note rests */
            for (k = 0, i = ri(32); k < 32; k++) if (((a->on & ~a->acc) >> ((i + k) & 31)) & 1u) { a->on &= ~(1u << ((i + k) & 31)); break; }
            return 1;
        }
        for (i = 31; i > 20; i--) if (a->on >> i & 1u) { a->deg[i] = (int8_t)(a->deg[i] >= 4 ? a->deg[i] - 7 : a->deg[i] + 7); break; }      /* the last word, an octave away */
        return 2;
    }
    if (l == L_BASS) {
        mlane_t *a = &g->alt[0];
        if (g->world == W_DNB) lane_words(a, D_RUN[ri(NOF(D_RUN))], 16);
        else if (g->world == W_DUB) lane_words(a, U_RUN[ri(NOF(U_RUN))], 16);
        else if (g->world == W_DRIFT) return 5;
        else for (i = 24; i < 32; i++) if ((a->on >> i & 1u) && (i & 1)) a->deg[i] = 7;
        return 2;
    }
    return 3;
}
/* a wobble says its own kind of line, whatever the band's is */
static const mlane_t *wob_lane(void)
{
    static mlane_t w;
    static int was = -1;
    if (was != ax_g.raw) { was = ax_g.raw; memset(&w, 0, sizeof w); w.len = 32; w.gate = 96; lane_words(&w, D_WOB[ax_hash(ax_g.raw * 59u) % NOF(D_WOB)], 0); }
    return &w;
}
