/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1: the instrument. A band of nine layers playing a tune that is grown from a seed and then keeps
 * evolving, arranged like a dance record. en_render() runs in the audio interrupt; everything else posts
 * commands (ax_*), drained at the start of a block. State marked volatile is written by the render and
 * only read elsewhere. Float only, no libm (fastmath.h). */
#pragma once
#include <stdint.h>

#define EN_SR 44100.0f
enum { W_DUB, W_TECHNO, W_PSY, W_DNB, W_ELECTRO, W_DRIFT, NW };
enum { L_KICK, L_SNARE, L_HAT, L_PERC, L_BASS, L_CHORD, L_LEAD, L_ATMOS, L_ARP, NL };
enum { SEC_INTRO, SEC_GROOVE, SEC_BUILD, SEC_DROP, SEC_PEAK, SEC_BREAK, NSEC };
enum {
    P_ENERGY, P_EVOLVE, P_SPACE, P_COLOUR,          /* HOME */
    P_KIT, P_DBUSY, P_SWING, P_PUNCH,               /* DRUMS */
    P_DTUNE, P_DDEC, P_HATS, P_DUCK,
    P_BSND, P_BCUT, P_BMOT, P_BDRV,                 /* BASS */
    P_BBUSY, P_BOCT, P_BLEN, P_BGLD,
    P_CSND, P_CCUT, P_CLEN, P_CMOT,                 /* CHORDS */
    P_CRHY, P_CCOL, P_CWID, P_CBARS,
    P_LSND, P_LCUT, P_LRES, P_LDEC,                 /* LEAD */
    P_LBUSY, P_LRNG, P_LHUM, P_LECH,
    P_ECHO, P_ETIME, P_EFB, P_VERB,                 /* SPACE */
    P_VSIZE, P_DIRT, P_AIR, P_CRIT,
    P_FLEN, P_JOUR, P_TENS, P_HOLD,                 /* FORM */
    P_VOL0, P_VOL1, P_VOL2, P_VOL3, P_VOL4, P_VOL5, P_VOL6, P_VOL7,   /* MIX */
    P_TEMPO, P_KEY, P_SCALE, P_TUNE,                /* SETUP */
    P_GLUE, P_MIDI, P_LIGHTS, P_SYNC,
    P_APAT, P_ARATE, P_AOCT, P_AGATE,               /* ARP */
    P_ASND, P_ACUT, P_AMOT, P_AMRP,
    P_ARES, P_ADEC, P_AECH, P_VOL8,
    P_LMOT, P_LMRP, P_LSPD, P_LSHP,                 /* LEAD: how it moves */
    NP
};
typedef struct { const char *name; uint8_t lo, hi, def; const char *const *txt; } ax_param_t;
extern const ax_param_t AX_P[NP];
/* performance effects, held (a mask) */
enum { FX_THROW, FX_FREEZE, FX_STUTTER, FX_TAPE, FX_GATE, FX_NOKICK, FX_ROLL, FX_RISER, FX_CRASH, FX_SIREN, FX_CRITTER, NFX };

typedef struct { uint32_t on, acc, gho, rat; } dlane_t;      /* 32 steps: hit, accent, ghost, ratchet */
typedef struct { uint32_t on, acc, sld, nx; int8_t deg[32]; uint8_t len, gate, pad[2]; } mlane_t;      /* nx: a note that leads to the next chord (a sung lead: a step still held) */
typedef struct {                                 /* the arpeggiator's pattern: four lanes, each with a length of its own (arp.c) */
    uint8_t role, rate, run, snd;                /* 0 not in the band, 1 behind the lead, 2 in front; notes a bar; bars until it starts again */
    uint8_t nsel, noct, nvel, ngate, non, half;  /* the lanes' lengths; half: half as fast in a break */
    uint8_t cut, res, dec, pad;
    uint8_t sel[16];                             /* which of the chord's notes, from the lowest */
    int8_t oct[8]; uint8_t vel[8], gate[8];
    uint16_t on, tie, rat;                       /* plays, slides from the one before, stutters */
} arp_t;
typedef struct {                                 /* a tune's genes: everything that evolves */
    uint8_t world, key, scale, bpm;
    uint16_t seed, gen;
    dlane_t d[4];
    mlane_t m[2];                                /* 0 bass, 1 lead */
    uint32_t con; int8_t prog[4]; uint8_t nprog, cbars, cext, par;
    uint8_t kit, bsnd, csnd, lsnd;
    uint8_t smp[4];                              /* snare, hat, open hat, perc */
    uint8_t g[12];                               /* timbre genes, 0..100 (G_*) */
    /* a written song (song.c): */
    mlane_t alt[2];                              /* how the phrase ends: the bass's bars 7-8, the lead's 3-4 */
    int8_t progb[4];                             /* the B part's chords */
    uint8_t song, hook, altn[2];                 /* written so; 0 the lead has the hook, 1 the stabs; the endings are in use */
    uint16_t raw;                                /* the seed it grew from (seed is the tune's number) */
    uint8_t sung, form;                          /* the lead is a melody over the chords; which word each two bars take: 0 m, 1 alt, 2 a rest */
    int8_t turn[2];                              /* the loop's very last bar moves on to this chord, on its way back (-1: it stays) */
    uint16_t luck;                               /* a brand-new tune: the luck of the power-on it was written in (0: one of the picked) */
    int8_t mel[2][4][8];                         /* its notes: A part or B, two bars of eight, the word's notes in order (the lanes' deg says which) */
    arp_t arp;
    uint8_t mot[2][6];                           /* how the lead's sound moves, and the arp's (arp.c grow_motion) */
} genome_t;

void en_init(void);
void en_render(int32_t *out_lr, uint32_t n, uint32_t gain_q12);
void ax_set(int p, int v);
void ax_play(int on);
void ax_world(int w, int seed);                  /* seed < 0: keep the number */
void ax_reroll(int layer, int seed);             /* one layer grown again from another seed */
void ax_mutate(int back);                        /* 0: a mutation now; 1: undo the last */
void ax_force(int layer);                        /* the mute key: auto -> forced the other way -> auto */
void ax_auto(void);                              /* every layer back to the arranger */
void ax_lock(int layer);                         /* toggles: evolution leaves it alone */
void ax_goto(int sec);                           /* jump to a section on the next bar */
void ax_fx(uint32_t mask);
void ax_note(int layer, int deg, int on);        /* live: a scale degree on bass, chord or lead */
void ax_rec(int on);
void ax_step(int lane, int step);                /* a drum step toggled */
void ax_filter(int v);                           /* DJ filter -50..50 */
void ax_genome(const genome_t *g);               /* load a whole tune */
void ax_clock(int msg);                          /* MIDI clock in: 0 tick, 1 start, 2 stop */
void ax_midi_in(uint32_t st, uint32_t d1, uint32_t d2);   /* a MIDI message: only from the render's context, before a block */
int ax_get(int p);                               /* a parameter as the engine has it */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2);
extern volatile uint8_t en_load;                 /* last block's share of its time, % (the engine sheds over ~82) */

extern volatile uint8_t ax_playing, ax_world_now, ax_world_next, ax_sec, ax_sec_next, ax_recording, ax_chord_n, ax_beat, ax_chord_root, ax_filling;
extern volatile uint16_t ax_seed_now, ax_locks, ax_forced_on, ax_forced_off, ax_audible;      /* (masks of layers) */
extern volatile uint16_t ax_arp_at;             /* the arp's place in its run, */
extern volatile uint8_t ax_arp_rate;            /* and its notes a bar as it is played */
extern volatile float ax_move[2][2];            /* the lead's and the arp's movement: the filter -1..1, the sound 0..1 */
int ax_arp_look(int n, int *vel, int *gate);      /* the arp's bar, for the picture */
void ax_old_tune(genome_t *g);                  /* a tune saved before 2.2: its arp and its movement */
extern volatile uint32_t ax_stepn, ax_bar, ax_sec_bar, ax_sec_bars, ax_mut_n, ax_hits[NL];
extern volatile int8_t ax_mut_layer;
extern volatile uint8_t ax_mut_kind, ax_chord[4], ax_note_now[2];
extern volatile float ax_glow[NL], ax_bpm, ax_duck, ax_rise, ax_energy, ax_level;
extern genome_t ax_g;                            /* the tune now (the screen reads it) */
extern float ax_scope[256];                      /* the mix, for the screen */
extern volatile uint32_t ax_scope_w;
/* the arrangement, for the screen: row i's section, bars and energy (0..100 at its start and end); the row now */
void ax_form_row(int i, int *sec, int *bars, int *e0, int *e1);
extern volatile uint8_t ax_rows;                /* how many rows this arrangement has */
extern volatile uint8_t ax_row;
extern volatile uint8_t ax_chord_at;            /* which of the loop's four chords, */
extern volatile int8_t ax_prog[4];              /* and the loop now (A or B) */
const mlane_t *ax_phrase(int li, mlane_t *room);  /* the bass's (0) or the lead's (1) two bars as they stand, for the screen */
void ax_dice(uint32_t r);                       /* before it plays: this power-on's luck; 0 (or never called) the same every time */
int ax_deal(int w, int t, int d);               /* the tune d places on from tune t, in this power-on's shuffled order of world w */
int ax_tunes(int w);                            /* how many picked tunes a world has; a number from there on is a brand-new one */
/* brand-new tunes (fresh.c) */
enum { AX_MIX, AX_PICKED, AX_FRESH };
void ax_mode(int m);                            /* what the band goes on to by itself: brand-new tunes, or (AX_PICKED) the picked */
void ax_write(void);                            /* now and then, from the main loop: one more try at the next brand-new tune */
int ax_new(int w, int k);                       /* the number of the k-th brand-new tune waiting in world w (there is none: one written now; main loop only) */
void ax_took(int w, int number);                /* it is asked for: it waits no more */
int ax_past(int d, int *w, int *number);        /* the tune d places back (d < 0) or on again in what was heard; 0 if there is none */
void ax_visit(int d);                           /* go there on the next bar; 0: stay with this one after all */
extern const char *const AX_WORLD[NW], *const AX_SECN[NSEC], *const AX_LAYER[NL], *const AX_NOTE[12], *const AX_FXN[NFX];
int ax_semi(int scale, int deg);
uint32_t ax_hash(uint32_t x);
