/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's composer (part of axo.c): the worlds, how a tune is grown from its seed, how it mutates, and
 * the forms it is arranged into. Integer work, done on a bar's edge: it stays in flash (COLD). */
const char *const AX_WORLD[NW] = {"DUB", "TECHNO", "PSY", "D&B", "ELECTRO", "DRIFT"};
const char *const AX_SECN[NSEC] = {"INTRO", "GROOVE", "BUILD", "DROP", "PEAK", "BREAK"};
const char *const AX_LAYER[NL] = {"KICK", "SNARE", "HATS", "PERC", "BASS", "CHORDS", "LEAD", "ATMOS", "ARP"};
const char *const AX_NOTE[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char *const AX_FXN[NFX] = {"ECHO THROW", "FREEZE", "STUTTER", "SPINBACK", "GATE", "KICK OUT", "SNARE ROLL", "RISER",
                                 "CRASH", "SIREN", "CRITTER"};
#define NSCALE 9
static const uint8_t SCALE[NSCALE][7] = {
    {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 1, 4, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 11},
    {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 1, 4, 5, 7, 8, 11}};
static const char *const T_SCALE[] = {"AUTO", "MINOR", "DORIAN", "PHRYGIAN", "SPANISH", "HARMONIC", "LYDIAN", "MIXO", "MAJOR", "ARABIC"};
static const char *const T_KEY[] = {"AUTO", "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
static const char *const T_KIT[] = {"AUTO", "WARM", "909", "TIGHT", "JUNGLE", "808", "DUST"};
static const char *const T_BASS[] = {"AUTO", "SUB", "ROUND", "ROLLER", "ACID", "REESE", "NEURO", "RUBBER", "808", "WUB", "GROWL"};
static const char *const T_CHORD[] = {"AUTO", "DUB STAB", "ORGAN", "E.PIANO", "PAD", "STRINGS", "RAVE", "GLASS", "VELVET"};
static const char *const T_LEAD[] = {"AUTO", "ACID", "SQUELCH", "PLUCK", "BELL", "PING", "ROBOT", "SUPERSAW", "MELODICA", "VELVET", "RHODES", "REED", "SILK", "SNARL", "RAZOR", "SYNC", "MOUTH", "MORPH", "PRISM"};
static const char *const T_APAT[] = {"AUTO", "UP", "DOWN", "UP+DOWN", "PEDAL", "LEAPS", "DICE"};
static const char *const T_ARATE[] = {"AUTO", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const char *const T_AOCT[] = {"AUTO", "1", "2", "3"};
static const char *const T_SPD[] = {"AUTO", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS", "32 BARS"};
static const char *const T_SHP[] = {"AUTO", "SWEEP", "WAVE", "STEPS", "TIDE"};
static const char *const T_ETIME[] = {"AUTO", "1/16", "1/8", "3/16", "1/4", "5/16", "3/8", "1/2"};
static const char *const T_CBARS[] = {"AUTO", "1/2", "1", "2", "4", "8"};
static const char *const T_CCOL[] = {"AUTO", "TRIAD", "7TH", "9TH", "SUS"};
static const char *const T_FLEN[] = {"SHORT", "NORMAL", "LONG"};
static const char *const T_JOUR[] = {"STAY", "TUNES", "WORLDS", "WILD"};
static const char *const T_OFFON[] = {"OFF", "ON"};
static const char *const T_LIGHTS[] = {"DARK", "GLOW"};
static const char *const T_OCT[] = {"-1", "0", "+1"};
#define K50 0, 100, 50, 0
const ax_param_t AX_P[NP] = {
    {"ENERGY", 0, 100, 60, 0}, {"EVOLVE", 0, 100, 45, 0}, {"SPACE", K50}, {"COLOUR", K50},
    {"KIT", 0, 6, 0, T_KIT}, {"BUSY", K50}, {"SWING", K50}, {"PUNCH", K50}, {"TUNE", K50}, {"DECAY", K50}, {"HATS", K50}, {"DUCK", K50},
    {"SOUND", 0, 10, 0, T_BASS}, {"CUTOFF", K50}, {"MOTION", K50}, {"DRIVE", K50}, {"BUSY", K50}, {"OCTAVE", 0, 2, 1, T_OCT}, {"LENGTH", K50}, {"GLIDE", K50},
    {"SOUND", 0, 8, 0, T_CHORD}, {"CUTOFF", K50}, {"LENGTH", K50}, {"MOTION", K50}, {"BUSY", K50}, {"FLAVOUR", 0, 4, 0, T_CCOL}, {"WIDTH", 0, 100, 70, 0}, {"CHANGE", 0, 5, 0, T_CBARS},
    {"SOUND", 0, 18, 0, T_LEAD}, {"CUTOFF", K50}, {"RESO", K50}, {"DECAY", K50}, {"BUSY", K50}, {"OCTAVE", 0, 2, 1, T_OCT}, {"HUMAN", 0, 100, 30, 0}, {"ECHO", K50},
    {"ECHO", K50}, {"TIME", 0, 7, 0, T_ETIME}, {"REPEATS", K50}, {"REVERB", K50}, {"SIZE", K50}, {"DIRT", 0, 100, 25, 0}, {"AIR", K50}, {"CRITTERS", 0, 100, 40, 0},
    {"LENGTH", 0, 2, 1, T_FLEN}, {"JOURNEY", 0, 3, 1, T_JOUR}, {"TENSION", 0, 100, 60, 0}, {"HOLD", 0, 1, 0, T_OFFON},
    {"KICK", 0, 100, 70, 0}, {"SNARE", 0, 100, 70, 0}, {"HATS", 0, 100, 70, 0}, {"PERC", 0, 100, 70, 0}, {"BASS", 0, 100, 70, 0}, {"CHORDS", 0, 100, 70, 0}, {"LEAD", 0, 100, 70, 0}, {"ATMOS", 0, 100, 70, 0},
    {"TEMPO", 0, 200, 0, 0}, {"KEY", 0, 12, 0, T_KEY}, {"SCALE", 0, 9, 0, T_SCALE}, {"TUNING", K50},
    {"GLUE", 0, 100, 50, 0}, {"MIDI OUT", 0, 1, 0, T_OFFON}, {"LIGHTS", 0, 1, 1, T_LIGHTS}, {"CLOCK IN", 0, 1, 1, T_OFFON},
    {"PATTERN", 0, 6, 0, T_APAT}, {"SPEED", 0, 5, 0, T_ARATE}, {"OCTAVES", 0, 3, 0, T_AOCT}, {"GATE", K50}, {"SOUND", 0, 18, 0, T_LEAD}, {"CUTOFF", K50}, {"MOTION", K50}, {"MORPH", K50},
    {"RESO", K50}, {"DECAY", K50}, {"ECHO", K50}, {"ARP", 0, 100, 70, 0},
    {"MOTION", K50}, {"MORPH", K50}, {"SPEED", 0, 6, 0, T_SPD}, {"SHAPE", 0, 4, 0, T_SHP},
};

/* ---- random numbers: a tune is a pure function of (world, seed) */
static uint32_t rg;                              /* the grower's stream */
COLD uint32_t ax_hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
#ifndef AX_INTERRUPT
#define AX_INTERRUPT
#endif                                           /* (tests/nest.c: the render, let in anywhere) */
static uint32_t rnd(void) { AX_INTERRUPT; rg ^= rg << 13; rg ^= rg >> 17; rg ^= rg << 5; return rg; }
static int ri(int n) { return (int)((rnd() >> 8) % (uint32_t)n); }
static int rr(int a, int b) { return a + ri(b - a + 1); }
static int pc(int percent) { return ri(100) < percent; }
static int gid(const genome_t *g) { return (int)((uint32_t)g->raw | (uint32_t)g->luck << 16); }
static void rseed(int w, int seed, int salt) { rg = ax_hash((uint32_t)w * 7919u + (uint32_t)seed * 65537u + (uint32_t)salt * 104729u + 17u); if (!rg) rg = 1; }

int ax_semi(int sc, int deg)
{
    int o = 0;
    while (deg < 0) { deg += 7; o--; }
    while (deg > 6) { deg -= 7; o++; }
    return SCALE[sc % NSCALE][deg] + 12 * o;
}

/* ---- the worlds */
typedef struct {
    uint8_t bpm0, bpm1, swing, duck, etime, efb, verb, vsize, echo, air, kit, crackle;
    uint8_t scales[4], keys[4], bass[4], chord[4], lead[4];
    uint8_t mix[NL];                             /* the band's balance, 100 = x1 */
} world_t;
static const world_t WD[NW] = {
    /*          bpm       sw dk  et efb ver siz ech air kit crk   scales        keys          bass          chord         lead */
    [W_DUB]     = {118, 124, 12, 55, 3, 66, 46, 60, 74, 55, 1, 60, {0, 1, 0, 1}, {5, 7, 9, 2}, {1, 2, 1, 2}, {1, 1, 2, 3}, {8, 10, 8, 11}, {104, 64, 78, 92, 72, 134, 104, 78, 54}},
    [W_TECHNO]  = {130, 136, 4, 70, 3, 50, 36, 45, 48, 40, 2, 0, {0, 2, 0, 2}, {5, 6, 7, 9}, {3, 4, 7, 1}, {1, 6, 1, 7}, {1, 3, 6, 17}, {98, 104, 82, 100, 80, 112, 100, 92, 78}},
    [W_PSY]     = {140, 146, 0, 62, 3, 44, 32, 50, 44, 45, 3, 0, {2, 3, 2, 8}, {5, 6, 7, 4}, {3, 3, 3, 3}, {4, 5, 6, 7}, {2, 1, 15, 7}, {102, 94, 84, 88, 92, 104, 108, 84, 100}},
    [W_DNB]     = {172, 176, 6, 46, 2, 38, 40, 55, 40, 45, 4, 12, {0, 1, 0, 0}, {5, 7, 4, 6}, {5, 6, 5, 1}, {4, 3, 5, 8}, {9, 10, 11, 12}, {102, 98, 92, 92, 84, 118, 100, 92, 78}},
    [W_ELECTRO] = {126, 134, 8, 45, 3, 44, 30, 40, 44, 35, 5, 0, {0, 2, 0, 1}, {0, 5, 7, 9}, {7, 4, 8, 7}, {6, 7, 1, 5}, {16, 16, 9, 16}, {92, 98, 94, 80, 80, 108, 98, 92, 78}},
    [W_DRIFT]   = {82, 96, 10, 34, 6, 70, 84, 90, 74, 90, 6, 70, {5, 0, 1, 7}, {2, 5, 7, 9}, {1, 2, 1, 1}, {4, 7, 3, 5}, {10, 12, 9, 8}, {52, 60, 84, 78, 42, 74, 74, 36, 44}},
};
/* G_*: what each timbre gene moves */
enum { G_BCUT, G_BRES, G_BDEC, G_CCUT, G_CDEC, G_CRES, G_LCUT, G_LRES, G_LDEC, G_LFO, G_AIR, G_PERC, NG };

/* ---- forms: section, bars, layers in its first half, in its second, energy from and to */
#define K_ 1
#define S_ 2
#define H_ 4
#define P_ 8
#define B_ 16
#define C_ 32
#define LD 64
#define A_ 128
#define ALL_ 255
static int bits_(uint32_t x) { int n = 0; while (x) { x &= x - 1u; n++; } return n; }
extern volatile uint8_t ax_rows;
typedef struct { uint8_t sec, bars, m0, m1, e0, e1, part; } row_t;      /* part: 1 the B chords. Then where the arp plays (1 the first
 * half, 2 the second): two bits for behind the lead, where it fills what the lead leaves and joins it for the breaks and the peaks,
 * and two for in front, where it runs nearly all through, and the lead sits the grooves and builds out */
#define AT(b, behind, front) (uint8_t)((b) | (behind) << 2 | (front) << 4)
/* A tune's arrangement is put together when it starts: the intro, then a way to the first drop, a way through the middle and a
 * way to the end, each one of three (FN: how many rows each takes), so that it comes round told another way. The first of each
 * three make the world's own form. What holds for all of them (GENRES.md): the first way starts in the world's own section and
 * ends on a drop, a middle never ends in a break, the last way starts with one, a build ends in a drop, and a break is never
 * followed by a break */
static const row_t R_DUB[] = {                   /* long blocks, and a break that is the drums and the bass alone */
    {SEC_INTRO, 8, K_|H_|C_|A_, K_|H_|C_|A_|P_, 45, 55, AT(0, 0, 2)},
    {SEC_GROOVE, 16, K_|H_|C_|A_|B_|P_, K_|S_|H_|C_|A_|B_|P_, 55, 64, AT(0, 0, 2)}, {SEC_DROP, 32, ALL_, ALL_, 72, 80, AT(0, 2, 3)},
    {SEC_GROOVE, 16, K_|H_|C_|A_|B_|P_, K_|S_|H_|C_|A_|B_|P_, 55, 64, AT(0, 2, 2)}, {SEC_BREAK, 8, C_|A_|B_, C_|A_|B_|S_|P_, 40, 50, AT(0, 0, 3)}, {SEC_DROP, 32, ALL_&~LD, ALL_, 72, 80, AT(0, 1, 3)},
    {SEC_GROOVE, 16, K_|B_|P_|A_, K_|H_|B_|P_|C_|A_, 50, 60, AT(0, 0, 2)}, {SEC_GROOVE, 16, K_|S_|H_|C_|A_|B_, K_|S_|H_|C_|A_|B_|P_|LD, 60, 68, AT(1, 2, 3)}, {SEC_DROP, 32, ALL_, ALL_, 72, 80, AT(0, 2, 3)},
    {SEC_GROOVE, 16, ALL_&~LD, ALL_, 66, 68, AT(1, 0, 0)}, {SEC_BREAK, 8, K_|S_|B_|A_, B_|S_|P_|A_, 40, 50, AT(0, 2, 0)}, {SEC_GROOVE, 16, K_|H_|B_|P_|A_|LD, ALL_, 60, 70, AT(0, 0, 2)},
    {SEC_BREAK, 8, K_|S_|B_|A_, K_|S_|B_|P_|A_, 42, 52, AT(0, 2, 2)}, {SEC_DROP, 32, K_|S_|H_|B_|P_|C_|A_, ALL_, 70, 78, AT(1, 1, 3)},
    {SEC_GROOVE, 16, ALL_&~LD, ALL_, 66, 68, AT(1, 0, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|A_|LD, ALL_, 62, 70, AT(0, 2, 2)},
    {SEC_BREAK, 8, C_|A_|LD, C_|A_|LD|H_, 25, 45, AT(0, 3, 3)}, {SEC_BUILD, 8, K_|H_|C_|A_|LD, S_|H_|C_|A_|LD|P_, 55, 80, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 85, 90, AT(0, 2, 3)},
    {SEC_BREAK, 16, C_|A_|LD, C_|A_|LD|H_|B_, 25, 52, AT(1, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 84, 90, AT(0, 2, 3)},
    {SEC_BREAK, 8, C_|A_, C_|A_|LD|H_, 25, 45, AT(0, 3, 3)}, {SEC_BUILD, 8, K_|H_|C_|A_|LD, S_|H_|C_|A_|LD|P_, 55, 80, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 85, 90, AT(0, 2, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|P_|C_|A_, K_|H_|B_|P_|A_, 66, 56, AT(0, 2, 2)}};
static const row_t R_TECHNO[] = {                /* something comes or goes each 16 bars, and nothing hurries */
    {SEC_INTRO, 8, K_|H_|A_, K_|H_|A_|P_|LD, 50, 58, AT(0, 0, 2)},
    {SEC_GROOVE, 32, K_|H_|B_|P_|LD|A_, K_|S_|H_|B_|P_|LD|A_, 62, 70, AT(0, 2, 3)}, {SEC_BUILD, 8, K_|S_|H_|LD|C_|A_, S_|H_|LD|C_|A_|P_, 60, 85, AT(0, 3, 3)}, {SEC_DROP, 32, ALL_&~C_, ALL_, 82, 88, AT(0, 0, 2)},
    {SEC_GROOVE, 16, K_|H_|B_|A_, K_|H_|B_|P_|A_|LD, 60, 66, AT(0, 2, 2)}, {SEC_GROOVE, 16, K_|S_|H_|B_|P_|LD|A_, K_|S_|H_|B_|P_|C_|LD|A_, 66, 72, AT(0, 0, 3)}, {SEC_BUILD, 8, K_|S_|H_|LD|C_|A_, S_|H_|LD|C_|A_|P_, 60, 85, AT(0, 3, 3)}, {SEC_DROP, 32, ALL_&~C_, ALL_, 82, 88, AT(0, 0, 2)},
    {SEC_GROOVE, 32, K_|H_|B_|P_|LD|A_, K_|S_|H_|B_|P_|LD|A_, 62, 70, AT(0, 2, 3)}, {SEC_BREAK, 8, C_|A_|H_, C_|A_|LD|H_|P_, 34, 50, AT(0, 3, 3)}, {SEC_BUILD, 8, H_|P_|LD|C_|A_, S_|H_|LD|C_|A_|P_, 56, 86, AT(0, 3, 3)}, {SEC_DROP, 32, ALL_, ALL_, 82, 88, AT(0, 0, 2)},
    {SEC_GROOVE, 16, K_|S_|H_|B_|P_|C_|A_, K_|H_|B_|P_|C_|A_, 70, 72, AT(0, 3, 3)},
    {SEC_GROOVE, 16, K_|H_|B_|P_|A_, K_|H_|B_|P_|C_|A_, 68, 70, AT(0, 1, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|C_|A_|LD, K_|S_|H_|B_|P_|C_|A_|LD, 72, 76, AT(0, 2, 3)},
    {SEC_BREAK, 8, B_|H_|P_|A_, B_|H_|P_|C_|A_, 44, 54, AT(0, 2, 3)}, {SEC_DROP, 16, K_|S_|H_|B_|P_|C_|A_, ALL_, 78, 82, AT(0, 1, 3)},
    {SEC_BREAK, 16, C_|A_|LD, C_|A_|LD|H_, 30, 48, AT(0, 3, 3)}, {SEC_BUILD, 8, H_|C_|A_|LD|P_, S_|H_|C_|A_|LD|P_, 50, 90, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 90, 97, AT(0, 2, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|P_|A_|LD, K_|H_|B_|P_|A_, 74, 64, AT(0, 0, 2)},
    {SEC_BREAK, 16, C_|A_, C_|A_|LD|H_, 28, 50, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_&~C_, ALL_, 88, 97, AT(0, 2, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|P_|C_|A_, K_|H_|B_|A_, 72, 62, AT(0, 2, 2)},
    {SEC_BREAK, 8, C_|A_|LD, C_|A_|LD|H_, 34, 48, AT(0, 3, 3)}, {SEC_BUILD, 8, H_|C_|A_|LD|P_, S_|H_|C_|A_|LD|P_, 50, 90, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 90, 97, AT(0, 2, 3)}};
static const row_t R_PSY[] = {                   /* the hook is told in the break, the drop has it, and something changes each 8 */
    {SEC_INTRO, 8, K_|A_|H_, K_|B_|H_|A_, 50, 60, AT(0, 0, 0)},
    {SEC_GROOVE, 32, K_|B_|H_|P_|A_, K_|B_|H_|P_|S_|LD|A_, 62, 74, AT(0, 0, 2)}, {SEC_BREAK, 16, C_|A_|LD, C_|A_|LD|P_, 30, 50, AT(0, 3, 3)}, {SEC_BUILD, 8, C_|A_|LD|H_|P_, S_|H_|LD|A_|C_|P_, 50, 92, AT(0, 3, 3)}, {SEC_DROP, 32, ALL_&~C_, ALL_, 84, 90, AT(0, 2, 3)},
    {SEC_GROOVE, 16, K_|B_|H_|A_, K_|B_|H_|P_|A_, 60, 66, AT(0, 2, 2)}, {SEC_GROOVE, 16, K_|B_|H_|P_|S_|LD|A_, K_|B_|H_|P_|S_|LD|C_|A_, 68, 76, AT(0, 0, 3)}, {SEC_BREAK, 8, C_|A_|LD, C_|A_|LD|P_, 32, 50, AT(0, 3, 3)}, {SEC_BUILD, 8, C_|A_|LD|H_|P_, S_|H_|LD|A_|C_|P_, 50, 92, AT(0, 3, 3)}, {SEC_DROP, 32, ALL_, ALL_, 84, 90, AT(0, 2, 3)},
    {SEC_GROOVE, 32, K_|B_|H_|P_|A_, K_|B_|H_|P_|S_|LD|A_, 62, 74, AT(0, 0, 2)}, {SEC_BUILD, 8, K_|C_|A_|LD|H_|P_, S_|H_|LD|A_|C_|P_, 58, 92, AT(0, 3, 3)}, {SEC_DROP, 32, ALL_&~C_, ALL_, 84, 90, AT(0, 2, 3)},
    {SEC_GROOVE, 16, K_|B_|H_|P_|S_|A_, K_|B_|H_|P_|S_|C_|A_, 70, 74, AT(1, 3, 3)},
    {SEC_GROOVE, 16, K_|B_|H_|P_|A_, K_|B_|H_|P_|S_|A_|C_, 68, 74, AT(1, 3, 3)}, {SEC_GROOVE, 16, K_|B_|H_|S_|A_|LD, K_|B_|H_|P_|S_|C_|A_|LD, 74, 78, AT(0, 0, 3)},
    {SEC_BREAK, 8, C_|A_|P_, C_|A_|LD|P_, 34, 50, AT(1, 2, 3)}, {SEC_BUILD, 8, C_|A_|LD|H_|P_, S_|H_|LD|A_|C_|P_, 52, 90, AT(1, 3, 3)}, {SEC_DROP, 16, ALL_, ALL_, 84, 88, AT(0, 2, 3)},
    {SEC_BREAK, 16, C_|A_, C_|A_|LD|P_, 28, 50, AT(1, 2, 3)}, {SEC_BUILD, 8, C_|A_|LD|H_|P_, S_|H_|LD|A_|C_|P_, 50, 94, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 94, 100, AT(0, 2, 3)},
    {SEC_BREAK, 16, C_|A_, C_|A_|LD|P_, 28, 50, AT(1, 2, 3)}, {SEC_BUILD, 8, C_|A_|LD|H_|P_, S_|H_|LD|A_|C_|P_, 50, 94, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 94, 100, AT(0, 2, 3)}, {SEC_GROOVE, 16, K_|B_|H_|P_|S_|LD|A_, K_|B_|H_|P_|A_, 76, 66, AT(0, 0, 2)},
    {SEC_BREAK, 8, C_|A_|LD, C_|A_|LD|P_, 30, 50, AT(1, 3, 3)}, {SEC_BUILD, 8, C_|A_|LD|H_|P_, S_|H_|LD|A_|C_|P_, 50, 94, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 94, 100, AT(0, 2, 3)}};
/* drum & bass: 32 bars on the A chords, 32 on the B, and home again for the big one. The melody is told before the drop, and
 * comes back halfway through it */
static const row_t R_DNB[] = {
    {SEC_INTRO, 8, H_|C_|A_, H_|C_|A_|P_, 38, 50, AT(0, 2, 3)},
    {SEC_BUILD, 8, C_|LD|H_|A_|P_, S_|H_|C_|LD|A_|P_, 50, 88, AT(0, 2, 3)}, {SEC_DROP, 32, ALL_&~LD, ALL_, 80, 84, AT(0, 1, 3)},
    {SEC_BUILD, 8, C_|LD|H_|A_|P_, S_|H_|C_|LD|A_|P_, 50, 88, AT(0, 2, 3)}, {SEC_DROP, 16, ALL_&~LD, ALL_&~LD, 80, 82, AT(0, 1, 3)}, {SEC_DROP, 16, ALL_, ALL_, 84, 86, AT(0, 2, 3)},
    {SEC_BUILD, 8, C_|H_|A_|P_, S_|H_|C_|A_|P_, 50, 88, AT(0, 3, 3)}, {SEC_DROP, 32, ALL_, ALL_&~LD, 82, 82, AT(0, 2, 3)},
    {SEC_GROOVE, 32, K_|S_|H_|B_|C_|P_|A_, K_|S_|H_|B_|C_|P_|LD|A_, 72, 78, AT(1, 1, 1)},
    {SEC_BREAK, 8, C_|A_|H_, S_|H_|C_|A_|LD|P_, 40, 66, AT(1, 3, 3)}, {SEC_DROP, 32, ALL_&~LD, ALL_, 80, 84, AT(1, 1, 3)},
    {SEC_GROOVE, 16, K_|S_|H_|B_|C_|A_, K_|S_|H_|B_|C_|P_|A_, 72, 74, AT(1, 3, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|C_|P_|LD|A_, K_|S_|H_|B_|C_|P_|LD|A_, 76, 78, AT(1, 2, 1)},
    {SEC_BREAK, 16, C_|A_|LD, C_|A_|LD|H_, 28, 46, AT(0, 2, 3)}, {SEC_BUILD, 8, C_|LD|H_|A_|P_, S_|H_|C_|LD|A_|P_, 50, 92, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 90, 97, AT(0, 1, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|C_|A_, K_|S_|H_|B_|C_|P_|A_, 76, 74, AT(1, 1, 1)}, {SEC_GROOVE, 16, K_|S_|H_|B_|P_|A_|C_, K_|S_|H_|P_|A_, 72, 60, AT(0, 0, 0)},
    {SEC_BREAK, 8, C_|A_, C_|A_|LD|H_, 30, 46, AT(0, 3, 3)}, {SEC_BUILD, 8, C_|LD|H_|A_|P_, S_|H_|C_|LD|A_|P_, 50, 92, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 90, 97, AT(0, 1, 3)}, {SEC_GROOVE, 32, K_|S_|H_|B_|C_|P_|LD|A_, K_|S_|H_|B_|P_|A_, 78, 62, AT(1, 2, 1)},
    {SEC_BREAK, 16, C_|A_, C_|A_|LD, 26, 44, AT(1, 2, 3)}, {SEC_BUILD, 8, C_|LD|H_|A_|P_, S_|H_|C_|LD|A_|P_, 50, 92, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 90, 97, AT(0, 1, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|P_|A_|C_, K_|S_|H_|P_|A_, 74, 60, AT(0, 1, 1)}};
static const row_t R_ELECTRO[] = {
    {SEC_INTRO, 8, K_|S_|A_, K_|S_|H_|B_|A_, 50, 60, AT(0, 0, 2)},
    {SEC_GROOVE, 16, K_|S_|H_|B_|P_|A_, K_|S_|H_|B_|P_|LD|A_, 62, 70, AT(0, 1, 3)}, {SEC_DROP, 32, ALL_&~C_, ALL_, 78, 86, AT(0, 2, 3)},
    {SEC_GROOVE, 16, K_|S_|H_|B_|A_, K_|S_|H_|B_|P_|C_|A_, 60, 68, AT(0, 2, 2)}, {SEC_BUILD, 8, H_|C_|LD|P_|A_, S_|H_|C_|LD|P_|A_, 55, 86, AT(0, 3, 3)}, {SEC_DROP, 32, ALL_, ALL_, 80, 86, AT(0, 2, 3)},
    {SEC_GROOVE, 16, K_|S_|B_|P_|A_, K_|S_|H_|B_|P_|LD|A_, 60, 70, AT(0, 1, 3)}, {SEC_BREAK, 8, B_|H_|P_|A_, C_|A_|LD|H_, 40, 52, AT(0, 2, 3)}, {SEC_DROP, 32, ALL_&~C_, ALL_, 78, 86, AT(0, 2, 3)},
    {SEC_GROOVE, 16, K_|S_|B_|P_|C_|A_, K_|S_|H_|B_|P_|C_|A_|LD, 66, 72, AT(1, 1, 3)},
    {SEC_BREAK, 8, C_|A_, C_|A_|LD|H_, 34, 50, AT(1, 3, 3)}, {SEC_DROP, 16, ALL_&~LD, ALL_, 78, 82, AT(1, 1, 3)},
    {SEC_GROOVE, 16, K_|S_|H_|B_|C_|A_, K_|S_|H_|B_|P_|C_|A_, 64, 70, AT(1, 3, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|P_|LD|A_, K_|S_|H_|B_|P_|C_|LD|A_, 70, 76, AT(0, 0, 3)},
    {SEC_BREAK, 8, C_|A_|LD, C_|A_|LD|H_, 32, 48, AT(0, 2, 0)}, {SEC_BUILD, 8, H_|C_|LD|P_, S_|H_|C_|LD|P_, 55, 88, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 90, 96, AT(0, 2, 3)}, {SEC_BREAK, 8, C_|A_|B_, C_|A_|LD|P_, 30, 48, AT(1, 1, 3)}, {SEC_DROP, 16, ALL_, ALL_, 84, 80, AT(0, 2, 3)},
    {SEC_BREAK, 16, C_|A_|LD, C_|A_|LD|H_, 28, 50, AT(1, 3, 3)}, {SEC_BUILD, 8, H_|C_|LD|P_, S_|H_|C_|LD|P_, 55, 88, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 90, 96, AT(0, 2, 3)},
    {SEC_BREAK, 8, B_|A_|C_, C_|A_|LD|H_, 34, 48, AT(0, 3, 3)}, {SEC_BUILD, 8, H_|C_|LD|P_, S_|H_|C_|LD|P_, 55, 88, AT(0, 3, 3)}, {SEC_PEAK, 32, ALL_, ALL_, 90, 96, AT(0, 2, 3)}, {SEC_GROOVE, 16, K_|S_|H_|B_|P_|LD|A_, K_|S_|H_|B_|A_, 74, 62, AT(1, 2, 3)}};
static const row_t R_DRIFT[] = {
    {SEC_INTRO, 8, C_|A_, C_|A_|LD, 25, 32, AT(0, 0, 3)},
    {SEC_GROOVE, 16, C_|A_|B_|LD, C_|A_|B_|LD|P_, 34, 45, AT(0, 2, 2)}, {SEC_GROOVE, 16, C_|A_|B_|P_|H_, K_|C_|A_|B_|LD|P_|H_, 45, 58, AT(1, 0, 3)},
    {SEC_GROOVE, 16, C_|A_|B_|LD, C_|A_|B_|LD|P_, 34, 45, AT(0, 2, 2)}, {SEC_BREAK, 8, C_|A_, C_|A_|LD|P_, 28, 38, AT(1, 3, 3)}, {SEC_GROOVE, 16, C_|A_|B_|LD|P_|H_, K_|C_|A_|B_|LD|P_|H_, 46, 58, AT(1, 0, 3)},
    {SEC_GROOVE, 16, C_|A_|B_, C_|A_|B_|H_|LD, 32, 42, AT(0, 3, 3)}, {SEC_GROOVE, 16, K_|C_|A_|B_|H_, K_|C_|A_|B_|LD|P_|H_, 44, 56, AT(0, 0, 3)},
    {SEC_BREAK, 8, C_|A_, C_|A_|LD, 25, 35, AT(0, 3, 2)}, {SEC_BUILD, 8, C_|A_|LD|P_, C_|A_|LD|P_|H_|B_, 40, 62, AT(0, 3, 3)}, {SEC_PEAK, 16, ALL_&~S_, ALL_, 64, 70, AT(0, 2, 3)},
    {SEC_BREAK, 8, A_|LD, C_|A_|LD|P_, 25, 40, AT(1, 3, 2)}, {SEC_PEAK, 32, ALL_&~S_, ALL_, 60, 70, AT(0, 2, 3)},
    {SEC_BUILD, 8, C_|A_|LD|P_|B_, C_|A_|LD|P_|H_|B_, 44, 62, AT(0, 3, 3)}, {SEC_PEAK, 16, ALL_&~S_, ALL_, 64, 70, AT(0, 2, 3)},
    {SEC_GROOVE, 16, C_|A_|B_|LD|K_, C_|A_|LD|P_|B_, 50, 42, AT(1, 0, 2)}, {SEC_BREAK, 8, A_|LD, C_|A_|LD, 22, 30, AT(0, 1, 3)}, {SEC_GROOVE, 16, C_|A_|B_|LD|H_|P_|K_, C_|A_|B_|LD|H_|P_, 52, 40, AT(0, 2, 3)},
    {SEC_BREAK, 8, C_|A_, C_|A_|LD, 24, 32, AT(1, 3, 3)}, {SEC_GROOVE, 16, C_|A_|B_|LD|H_|P_, C_|A_|B_|LD|H_|P_|K_, 48, 52, AT(1, 0, 2)}, {SEC_GROOVE, 16, C_|A_|B_|LD|H_|P_|K_, C_|A_|B_|LD|H_, 50, 38, AT(0, 2, 3)},
    {SEC_GROOVE, 16, C_|A_|B_|LD|K_, C_|A_|LD|P_|B_, 50, 42, AT(1, 0, 2)}, {SEC_GROOVE, 16, C_|A_|B_|H_|P_, C_|A_|B_|LD, 44, 34, AT(0, 3, 3)}};
static const row_t *const FR[NW] = {R_DUB, R_TECHNO, R_PSY, R_DNB, R_ELECTRO, R_DRIFT};
static const uint8_t FN[NW][9] = {{2, 3, 3, 3, 2, 2, 3, 2, 4}, {3, 4, 4, 1, 2, 2, 4, 3, 3}, {4, 5, 3, 1, 2, 3, 3, 4, 3}, {2, 3, 2, 1, 2, 2, 5, 4, 4}, {2, 3, 3, 1, 2, 2, 5, 3, 4}, {2, 3, 2, 3, 2, 2, 3, 3, 2}};
static row_t fm[14];                             /* the arrangement now */
/* turn 0: the world's own form, as it stands. Any other: one of each three, some sections half as long or twice, and here and
 * there a player who comes in halfway */
COLD static void make_form(int w, uint32_t turn)
{
    static uint8_t was;                          /* never the same three twice running */
    const row_t *r = FR[w];
    int a, i, k, n = 0, pick;
    for (;;) {
        for (pick = 0, a = 0; turn && a < 3; a++) pick |= (int)(ax_hash(turn + (uint32_t)a) % 3u) << (2 * a);
        if (!turn || (pick | 64) != was) break;
        turn = ax_hash(turn + 9u) | 1u;
    }
    was = (uint8_t)(pick | 64);
    fm[n++] = *r++;
    for (i = 0; i < 9; i++) for (k = 0; k < FN[w][i]; k++, r++) if ((pick >> (i / 3 * 2) & 3) == i % 3) fm[n++] = *r;
    for (i = 1; turn && i < n; i++) {
        row_t *q = &fm[i];
        const uint32_t h = ax_hash(turn * 31u + (uint32_t)i), out = 1u << (h >> 16 & 7u);
        if (q->sec == SEC_GROOVE && h % 100u < 34u) q->bars = q->bars == 32 ? 16 : i < n - 1 && h % 100u < 17u ? 32 : q->bars;
        if (q->sec == SEC_DROP && q->bars == 32 && h % 100u < 22u) q->bars = 16;
        if (w != W_DRIFT && (q->sec == SEC_GROOVE || q->sec == SEC_DROP) && (out & (H_|P_|C_|LD)) && (q->m1 & out) && bits_(q->m0) > 5) q->m0 &= (uint8_t)~out;
    }
    ax_rows = (uint8_t)n;
}

/* ---- drum figures: X accent, x hit, o ghost, 2 a ratchet; 16 steps, or 32 */
static const char *const KICKS[NW][4] = {
    {"X...x...X...x...", "X...x...X...x...", "X...x...X...x.o.", "X.....x...X....."},
    {"X...X...X...X...", "X...X...X...X...", "X...X...X...X..o", "X...X...X...X.o."},
    {"X...X...X...X...", "X...X...X...X...", "X...X...X...X...", "X...X...X...X.o."},
    {"X.........x.....", "X.........x.....X..x......x.....", "X.x.......x.....", "X.........x..o..X.o.......x....."},
    {"X.....x...x.....", "X..x..x...x.....", "X.....x...x..x..", "X..x......x.o..."},
    {"X...............", "X.........o.....", "X.......x.......", "X.....o........."}};
static const char *const SNARES[NW][4] = {
    {"....x.......x...", "............x...", "....x.......x..o", "....x.........o."},
    {"....X.......X...", "....X.......X...", "............X...", "....X.......X..o"},
    {"....X.......X...", "....X.......X...", "............X...", "....X.......X.o."},
    {"....X.......X...", "....X..o.o..X...", "....X..o.o..X..o....X..o.o.oX...", "....X..o....X.o....oX..o.o..X..o"},
    {"....X.......X...", "....X.......X..o", "....X..o....X...", "....X.......X.x."},
    {"............o...", "........x.......", "............x...", "............o.o."}};
static const char *const HATS[NW][4] = {             /* a capital: the open one */
    {"o.Xoo.Xoo.Xoo.Xo", "..X...X...X...X.", "o.Xo..X.o.Xo..Xo", "x.X.x.X.x.X.x.Xo"},
    {"ooXoooXoooXoooXo", "..X...X...X...X.", "x.Xxx.Xxx.Xxx.Xx", "ooXoxoXooxXoooXx"},
    {"o.Xoo.Xoo.Xoo.Xo", "..Xo..Xo..Xo..Xo", "x.Xxx.Xxx.Xxx.X2", "oxXooxXooxXooxXo"},
    {"x.x.x.x.x.x.x.x.", "x.xox.x.x.xox.xo", "xox.xoXox.x.xoXo", "x.X.x.x.x.X.x.xo"},
    {"xoxoxoxoxoxoxoxo", "x.x2x.x.x.x2x.X.", "x.xxx.X.x.xxx.X2", "xxoxxxoxxxoxxxX."},
    {"..x...x...x...x.", "o...o...o...o...", "..o..o..o..o..o.", "......x.......x."}};
static const char *const PERCS[NW][4] = {
    {"...x..x....x..x.", ".......x......x.", "...x......x.....", "..x..x..x..x..x."},
    {"..x..x..x..x..x.", "...x...x...x..x.", "x..x..x...x..x..", ".x..x..x..x..x.."},
    {"..x.o.x...x.o.xo", "...x..x..x..x..x", "x.oxo.x.x.oxo.xo", "..xx..x...xx..xo"},
    {"..o...x...o..x..", "...x..x....x....", "......x...o...x.", ".o.x..o..x..o.x."},
    {"..x..x....x..x..", "...x.....x....x.", ".......x...x..x.", "x..x..x..x..x..."},
    {"......x.........", "...x.........x..", "..........x.....", ".....x.....x...."}};
COLD static void fig_drum(dlane_t *d, const char *s)
{
    int i, n = 0;
    while (s[n])
        n++;
    d->on = d->acc = d->gho = d->rat = 0;
    for (i = 0; i < 32; i++) {
        const char c = s[i % n];
        const uint32_t b = 1u << i;
        if (c == '.')
            continue;
        d->on |= b;
        if (c == 'X') d->acc |= b;
        if (c == 'o') d->gho |= b;
        if (c == '2') d->rat |= b;
    }
}
/* the second bar answers the first: one small change, as a drummer would */
COLD static void drum_answer(dlane_t *d, int l)
{
    const uint32_t b = 1u << (l == L_KICK ? 16 + (pc(50) ? 14 : 10) : 16 + rr(8, 15));
    if (l == L_KICK) { d->on |= b; d->gho |= b; return; }
    if (d->on & b & ~d->acc) d->on &= ~b;
    else { d->on |= b; if (pc(60)) d->gho |= b; if (l == L_HAT && pc(35)) d->rat |= b; }
}
COLD static void grow_drums(genome_t *g, int l)
{
    static const uint8_t SN[7][2] = {{0, 0}, {S_CLAP2, S_RIM}, {S_CLAP, S_SNARE}, {S_CLAP, S_SNELE}, {S_SNDNB, S_SNDNB}, {S_SNELE, S_CLAP}, {S_RIM, S_GHOST}};
    static const uint8_t HC[7][2] = {{0, 0}, {S_SHAKE, S_CH2}, {S_CH, S_CH}, {S_CH, S_CH2}, {S_CH, S_SHAKE}, {S_CH2, S_CH2}, {S_SHAKE, S_SHAKE}};
    static const uint8_t PE[NW][4] = {{S_RIM, S_CONGAL, S_BLOCK, S_CONGA}, {S_TOM, S_METAL, S_RIM, S_CONGAL}, {S_TABLA, S_CONGA, S_METAL, S_TABLA},
                                      {S_CONGA, S_BLOCK, S_RIDE, S_METAL}, {S_COWB, S_ZAP, S_BLOCK, S_TOM}, {S_BLOCK, S_TABLA, S_METAL, S_CONGA}};
    const char *const *F = l == L_KICK ? KICKS[g->world] : l == L_SNARE ? SNARES[g->world] : l == L_HAT ? HATS[g->world] : PERCS[g->world];
    fig_drum(&g->d[l], F[ri(4)]);
    if (pc(l == L_KICK ? 25 : 55))
        drum_answer(&g->d[l], l);
    if (l == L_SNARE) g->smp[0] = SN[g->kit][ri(2)];
    if (l == L_HAT) { g->smp[1] = HC[g->kit][ri(2)]; g->smp[2] = (g->kit == 5 || g->kit == 1) ? S_OH2 : S_OH; }
    if (l == L_PERC) g->smp[3] = PE[g->world][ri(4)];
}
COLD static void grow_atmos(genome_t *g) { g->g[G_AIR] = (uint8_t)rr(10, 90); g->g[G_LFO] = (uint8_t)rr(10, 90); g->g[G_PERC] = (uint8_t)rr(20, 80); }
#define CLI(x, a, b) ((x) < (a) ? (a) : (x) > (b) ? (b) : (x))
#define NOF(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define bits bits_
#include "best.h"
#include "arp.c"
#include "song.c"
#ifdef AX_PICKING                                /* tools/pick.mjs looks for the best: a techno tune's number is its seed */
#define PICKED (w == W_DNB)
#define NEWS 0
int ax_tunes(int w) { (void)w; return 65536; }
#else
int ax_tunes(int w) { (void)w; return NBEST; }
#define PICKED 1
#define NEWS 1
#endif
/* The order the tunes come in: a deck for each world, shuffled at power-on and dealt through before any comes twice, backwards
 * too. Nothing is stored: place <-> tune is a small cipher (six Feistel rounds on 4 + 4 bits, walked until it lands on a tune) */
static uint32_t deck;
COLD static int card(int w, int x, int back)
{
    int i;
    do {
        int l = x >> 4, r = x & 15, t;
        for (i = 0; i < 6; i++) {
            const uint32_t k = deck + (uint32_t)(w * 6 + (back ? 5 - i : i)) * 0x9E3779B1u;
            if (back) { t = r ^ (int)(ax_hash(k ^ (uint32_t)l * 0x01000193u) >> 11 & 15u); r = l; l = t; }
            else { t = l ^ (int)(ax_hash(k ^ (uint32_t)r * 0x01000193u) >> 11 & 15u); l = r; r = t; }
        }
        x = l << 4 | r;
    } while (x >= NBEST);
    return x;
}
COLD int ax_deal(int w, int t, int d)
{
    const int n = ax_tunes(w), k = deck && n == NBEST;
    t = ((t % n) + n) % n;
    t = (((k ? card(w, t, 1) : t) + d) % n + n) % n;
    return k ? card(w, t, 0) : t;
}
static uint16_t luck;
COLD static void grow_only(genome_t *g, int w, int number, int kind)      /* a number from NBEST on is its own seed, with this power-on's luck */
{
    int seed = number;
    memset(g, 0, sizeof *g);
    if (PICKED && number < NBEST) seed = BEST[w][number];
    else if (NEWS) g->luck = luck;
    g->world = (uint8_t)w;
    g->seed = (uint16_t)number; g->raw = (uint16_t)seed;
    rseed(w, gid(g), 99);
    g->key = WD[w].keys[ri(4)];
    g->scale = WD[w].scales[ri(4)];
    g->bpm = (uint8_t)rr(WD[w].bpm0, WD[w].bpm1);
    g->kit = WD[w].kit;
    song_grow(g, kind);
}
COLD static void grow(genome_t *g, int w, int number) { grow_only(g, w, number, -1); }
