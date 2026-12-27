/* SPDX-License-Identifier: GPL-3.0-only */
/* The engine alone, for tools/listen.mjs: render, set, measure. */
#include "../firmware/src/dsp/axo.c"
void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }
void *memset(void *d, int c, unsigned n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, unsigned n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
#define X __attribute__((visibility("default"), used))
static int32_t obuf[512];
X int32_t *h_buf(void) { return obuf; }
X void h_render(void) { en_render(obuf, 256, 4096); }
X void h_load(int v) { en_load = (uint8_t)v; }
X void h_init(void) { en_init(); }
X void h_set(int p, int v) { ax_set(p, v); }
X void h_play(int v) { ax_play(v); }
X void h_world(int w, int s) { ax_world(w, s); }
X void h_goto(int s) { ax_goto(s); }
X void h_force(int l) { ax_force(l); }
X void h_fx(uint32_t m) { ax_fx(m); }
X void h_note(int l, int d, int on) { ax_note(l, d, on); }
X void h_filter(int v) { ax_filter(v); }
X void h_mut(int b) { ax_mutate(b); }
X void h_solo(int l) { fon = 0; foff = (uint16_t)~(1u << l); if (l < 0) foff = 0; }
X void h_raw(int v) { raw_ = v; }
X void h_only(int l) { fon = (uint16_t)(1u << l); foff = (uint16_t)~(1u << l); }
X int h_peek(int i)
{
    switch (i) { case 0: return ax_sec; case 1: return (int)ax_bar; case 2: return ax_audible; case 3: return (int)ax_mut_n; case 4: return ax_g.bpm;
    case 5: return ax_world_now; case 6: return ax_g.lsnd; case 7: return ax_g.bsnd; case 8: return ax_g.csnd; case 9: return (int)ax_sec_bar; case 10: return (int)ax_stepn; case 11: return ax_mut_layer; case 12: return ax_mut_kind;
    case 13: return ax_seed_now; case 14: return (int)(ms.g * 1000); case 15: return ax_chord[0] | ax_chord[1] << 8 | ax_chord[2] << 16 | ax_chord[3] << 24; case 16: return ax_note_now[0]; case 17: return ax_note_now[1]; case 18: return ax_g.key; case 19: return ax_g.scale; case 20: return ax_chord_root; default: return 0; }
}
/* what the engine was asked to play, step by step, logged inside it (tests/song.mjs, tools/pick.mjs) */
X const genome_t *h_tune(int w, int seed) { static genome_t t; grow(&t, w, seed); return &t; }
X void h_dice(uint32_t r) { ax_dice(r); }
X void h_mode(int m) { ax_mode(m); }
X void h_write(void) { ax_write(); }
X void h_took(int w, int n) { ax_took(w, n); }
X int h_deal(int w, int t, int d) { return ax_deal(w, t, d); }
X int h_swing(void) { return (int)swing_of(); }
X int h_ready(int w, int k) { return ready[w][k]; }
X int h_wr(int i) { return i == 0 ? wr.open : i == 1 ? wr.world : i == 2 ? wr.value : i == 3 ? wr.tries : i == 4 ? wr.kind : (int)wr.total; }
X int h_form(int i, int k) { const row_t *r = &fm[i]; return k == 0 ? r->sec : k == 1 ? r->bars : k == 2 ? r->m0 : k == 3 ? r->m1 : k == 4 ? r->part : k == 5 ? r->e0 : k == 6 ? r->e1 : ax_rows; }
X void h_turn(int w, uint32_t t) { make_form(w, t); }
X int h_mark(void) { return song_mark; }
/* a drum & bass tune's band as listed (fit < 0) or tried another way, with the melody of a seed */
X const genome_t *h_sing(int number, int fit, int sing) { static genome_t t; grow(&t, W_DNB, number); song_band(&t, fit < 0 ? FIT[number % NBEST] : fit, sing); song_mark = judge_sung(&t); return &t; }
X const genome_t *h_now(void) { return &ax_g; }
X int h_size(void) { return (int)sizeof(genome_t); }
X float h_move(int k, int j) { return ax_move[k][j]; }
X float h_cut(int k) { return k ? ta.cut : tl.cut; }
X int h_at(int i) { return i == 0 ? cur_deg : i == 1 ? form()->part : i == 2 ? ax_chord_at : (int)row; }
#ifdef AX_LOG
X int32_t *h_log(void) { return ax_log; }
X int h_logn(void) { return ax_logn; }
#endif
/* one sound by itself, for tests/tone.mjs: a chord held (notes packed), or a lead's note; half a second in, 32768 samples a side */
static float tw[2][32768];
X int h_nsnd(void) { return NOF(CP); }
X float *h_tw(int k) { return tw[k]; }
X void h_chtone(int snd, uint32_t n)
{
    int i, k;
    ch.cp = CP[snd]; ch.cut = ch.cp.cut + 0.3f; ch.k = 2.0f - 1.86f * ch.cp.res; ch.lfo_d = ch.cp.lfo; ch.wide = 0.87f; ch.lph = 0;
    for (k = 0; k < 4; k++) ax_chord[k] = (uint8_t)(n >> (8 * k));
    ax_chord_n = 4; ax_g.g[G_CDEC] = 50; chord_on(1.0f, 1 << 30);
    for (i = 0; i < 690 + 32768 / B; i++) { chord_run(); if (i >= 690) for (k = 0; k < B; k++) { tw[0][(i - 690) * B + k] = chL[k]; tw[1][(i - 690) * B + k] = chR[k]; } }
}
X void h_trial(int m) { trial = (uint8_t)m; }
X int h_p(int k) { return k == 0 ? P_BSND : k == 1 ? P_LSND : k == 2 ? P_CSND : 0; }
