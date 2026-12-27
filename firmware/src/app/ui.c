/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1's face: the pages, the knobs and keys, the saved tunes. The same file runs on the FM-1 and in the web
 * preview. The rules it keeps:
 *   PRESETS is the world, ALGORITHM the tune (on a layer's page: that layer), SELECT the DJ filter, everywhere;
 *   KNOB 1-4 are what the bottom of the screen says; a knob in the middle leaves the tune as it was grown;
 *   the black keys are effects while held, everywhere; HOME always goes home, held it explains the page. */
#include "../dsp/fastmath.h"
#include "draw.c"
#include "scene.c"
#include "mascot.c"

enum { PG_HOME, PG_DRUMS, PG_BASS, PG_CHORDS, PG_LEAD, PG_ARP, PG_SPACE, PG_MIX, PG_SETUP, PG_FORM, PG_SAVE, NPG };
typedef struct { const char *name; int8_t btn, n; uint8_t p[3]; int8_t layer; } page_t;      /* its button, how many fours, where each begins, its layer */
static const page_t PG[NPG] = {
    {"HOME", B_HOME, 1, {P_ENERGY}, -1}, {"DRUMS", B_SEQ, 2, {P_KIT, P_KIT + 4}, L_KICK}, {"BASS", B_LFO, 2, {P_BSND, P_BSND + 4}, L_BASS}, {"CHORDS", B_ENV, 2, {P_CSND, P_CSND + 4}, L_CHORD},
    {"LEAD", B_EDIT, 3, {P_LSND, P_LSND + 4, P_LMOT}, L_LEAD}, {"ARP", B_ARP, 3, {P_APAT, P_ASND, P_ARES}, L_ARP}, {"SPACE", B_FX, 2, {P_ECHO, P_ECHO + 4}, -1},
    {"MIX", B_SEL, 3, {P_VOL0, P_VOL0 + 4, P_VOL8}, -1}, {"SETUP", B_GLO, 2, {P_TEMPO, P_TEMPO + 4}, -1}, {"FORM", B_GLO, 1, {P_FLEN}, -1}, {"TUNES", B_SAVE, 0, {0}, -1}};      /* (FORM: GLO's third) */
static const uint8_t WHITE[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, BLACK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
static const uint8_t SEC_HUE[NSEC] = {H_LAY + 7, H_LAY + 3, H_LAY + 1, H_LAY + 0, H_LAY + 5, H_LAY + 2};
static const uint8_t WORLD_HUE[NW] = {H_LAY + 2, H_LAY + 0, H_LAY + 5, H_LAY + 1, H_LAY + 4, H_LAY + 7};
static const char *const WORLD_LONG[NW] = {"DUB", "TECHNO", "PSY-TRANCE", "DRUM & BASS", "ELECTRO", "DRIFT"};
static const uint16_t HERO[NW] = {2, 2, 7, 3, 3, 3};      /* the tune each world opens with where there are no dice (the tests, the pictures) */

/* ---- what is kept */
#define SET_MAGIC 0x41583153u                    /* "AX1S" */
#define TUNE_MAGIC 0x41583554u                   /* "AX5T": 2.2 (a tune holds its arp too) */
#define TUNE_OLD 0x41583454u                     /* "AX4T": 1.3 to 2.1: magic, 392 bytes of genome, 64 knobs, the filter */
typedef struct { uint32_t magic; uint8_t wake, lights, midi, sync, last, learned; uint16_t starts; } settings_t;   /* starts: how often it was switched on << 3 | the world it began in */
typedef struct { uint32_t magic; genome_t g; uint8_t par[NP]; int8_t filt; } tune_t;
static settings_t cfg = {SET_MAGIC, 0, 1, 0, 1, 0, 0, 0}, cfg_was;
static struct { uint8_t has, world; uint16_t seed; } slot[16];
static tune_t tbuf;
static const char *const WAKE[2] = {"ANY TUNE", "LAST SAVED"}, *const PLAYS[3] = {"MIX", "PICKED", "FRESH"}, *const PLAYS2[3] = {"PICKED, THEN NEW", "THE PICKED 200", "ALL BRAND NEW"};      /* (cfg.wake: the first | the second << 1) */

static struct {
    uint8_t page, two, lane, rec, help, w_want, w_wait, been, was_w;
    uint16_t seed_want, seed_w[NW], lseed[NL], was_seed, seed_ask;      /* seed_w: each world's last picked tune; been: the worlds heard */
    int8_t filt, go, back;                       /* go: how far ALGORITHM is turned; back: what is wanted is a tune already heard */
    uint32_t btn, keys, fx, now, t_btn[NB], t_key[NKEYS], used_btn, t_home, t_want, t_knob, t_filt, t_say, t_touch, t_tip, t_frame, t_world, t_card, mut_n, t_mut, t_beat, dice;
    uint8_t knob, say_len, mut_l, mut_k, key_done[NKEYS], was_sec, cur_slot;
    char say1[24], say2[36];
    uint8_t pv[NP];
    uint32_t t_pv[NP];
} ui;

/* ---- words */
static const char *const ADJ[32] = {"SOGGY", "FERAL", "COSMIC", "WONKY", "VELVET", "ELECTRIC", "TURBO", "SLEEPY", "NEON", "GRUMPY", "MELTED", "SECRET", "WOBBLY", "CRISPY", "ANCIENT", "GIDDY",
    "LUNAR", "SALTY", "FUZZY", "LIQUID", "HOLLOW", "SPICY", "GHOSTLY", "TINY", "RUBBER", "GOLDEN", "BROKEN", "HAUNTED", "FROZEN", "PICKLED", "ROGUE", "MIDNIGHT"};
static const char *const NOUN[32] = {"PICKLE", "WALRUS", "TROLLEY", "NOODLE", "SATELLITE", "BADGER", "TEAPOT", "LAGOON", "MUSHROOM", "ELEVATOR", "PIGEON", "CACTUS", "BASEMENT", "DOLPHIN", "BISCUIT", "ROBOT",
    "CATHEDRAL", "TROUSERS", "VOLCANO", "MOTH", "CARAVAN", "GIRAFFE", "SUBMARINE", "THUNDER", "CUSTARD", "PYRAMID", "GECKO", "ACCORDION", "NEBULA", "OTTER", "WARDROBE", "KEBAB"};
static char *cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; return d; }
static char *cati(char *d, int v) { char b[12]; fmt_int(b, v); return cat(d, b); }
static const char *noun(int w, int seed) { return NOUN[ax_hash((uint32_t)(w * 4099 + seed * 17 + 5)) >> 9 & 31u]; }
static void tune_name(char *d, int w, int seed)
{
    d[0] = 0;
    cat(d, ADJ[ax_hash((uint32_t)(w * 4099 + seed * 17 + 5)) & 31u]); cat(d, " "); cat(d, noun(w, seed));
}
static void ui_say(const char *a, const char *b) { str_cpy(ui.say1, a, sizeof ui.say1); str_cpy(ui.say2, b, sizeof ui.say2); ui.t_say = plat_ms(); ui.say_len = 1; }
static void saylong(const char *a, const char *b) { ui_say(a, b); ui.say_len = 2; }
static int bipolar(int p) { return AX_P[p].def == 50 && AX_P[p].hi == 100 && p != P_GLUE; }
static void val_str(char *d, int p, int v)
{
    d[0] = 0;
    if (AX_P[p].txt) cat(d, AX_P[p].txt[v]);
    else if (p == P_TEMPO) { if (v) cati(d, v); else cat(d, "AUTO"); }
    else if (bipolar(p)) { v = (v - 50) * 2; if (v > 0) cat(d, "+"); cati(d, v); }
    else cati(d, v);
}

/* ---- changing things */
static void setp(int p, int v)
{
    v = cl(v, AX_P[p].lo, AX_P[p].hi);
    if (v != ui.pv[p]) { ui.pv[p] = (uint8_t)v; ax_set(p, v); }
    ui.t_pv[p] = ui.now;
}
static void want_tune(int w, int seed)           /* the knobs only choose; it is asked for when they rest */
{
    ui.w_want = (uint8_t)w; ui.seed_want = (uint16_t)seed; ui.w_wait = 1; ui.back = 0; ui.t_want = ui.now; ui.t_card = ui.now;
}
static int next_in(int w, int k) { return cfg.wake >> 1 == AX_PICKED ? ax_deal(w, ui.seed_w[w], k + 1) : ax_new(w, k); }
static void want_world(int w)                    /* a world opens with one of its picked tunes; the one that plays stays as it is */
{
    ui.go = 0;
    if (w == ax_world_now) { want_tune(w, ax_seed_now); ui.back = 1; }
    else want_tune(w, cfg.wake >> 1 == AX_FRESH ? ax_new(w, 0) : ax_deal(w, ui.seed_w[w], ui.been >> w & 1));
}
static void want_step(int d)                     /* ALGORITHM: back through what was heard, and on: that again, then something new */
{
    const int go = ui.w_wait || ui.seed_ask != ax_seed_now || ax_world_next != ax_world_now ? ui.go : 0;      /* (asked for, and still to come: turned back, it need not) */
    int w = ui.w_wait ? ui.w_want : ax_world_next, n, k;
    if (ui.w_wait ? w != ax_world_now && !ui.back : w != ax_world_now) {      /* on the way to another world: another tune there */
        if (go + d < 0) want_world(ax_world_now); else { want_tune(w, next_in(w, cl(go + d - 1, 0, 9))); ui.go = (int8_t)cl(go + d, 0, 9); }
        return;
    }
    for (k = cl(go + d, -8, 9); k < 0 && !ax_past(k, &w, &n); k++) ;
    if (k == 0 && go + d < 0) saylong("THIS WAS THE FIRST", "TURN IT UP FOR A NEW TUNE");
    if (ax_past(k, &w, &n)) { want_tune(w, n); ui.back = 1; }
    else { int on = 0, a, b; while (ax_past(on + 1, &a, &b)) on++; w = ax_world_now; want_tune(w, next_in(w, k - on - 1)); }
    ui.go = (int8_t)k;
}
static void turn(int p, int d)
{
    int v = ui.pv[p];
    if (p == P_TEMPO) { v = v == 0 ? (int)(ax_bpm + 0.5f) + (d > 0 ? d - 1 : d + 1) : v + d; if (v < 60) v = 0; }
    else if (AX_P[p].hi <= 12) v += d > 0 ? 1 : -1;
    else v += d * (d > 2 || d < -2 ? 3 : 2);
    setp(p, v);
}
static int knob_par(int i)                       /* what knob i is, here; -1 nothing */
{
    static const uint8_t BUS[4] = {P_VOL8, P_ECHO, P_VERB, P_GLUE};
    const page_t *g = &PG[ui.page];
    return !g->n ? -1 : ui.page == PG_MIX && ui.two == 2 ? BUS[i] : g->p[ui.two] + i;
}
static void enc(void)
{
    int i, d;
    if ((d = plat_enc(EN_SELECT)) != 0) {
        ui.filt = (int8_t)cl(ui.filt + d * (d > 2 || d < -2 ? 4 : 2), -50, 50);
        ax_filter(ui.filt); ui.t_filt = ui.t_touch = ui.now; cfg.learned |= 16;
    }
    if ((d = plat_enc(EN_PRESET)) != 0) {
        const int w = ((ui.w_wait ? ui.w_want : ax_world_next) + (d > 0 ? 1 : NW - 1)) % NW;
        want_world(w); ui.t_touch = ui.now; cfg.learned |= 1;
    }
    if ((d = plat_enc(EN_ALGO)) != 0) {
        int l = PG[ui.page].layer;
        ui.t_touch = ui.now;
        if (l >= 0) {                            /* this layer, grown again; turned back, the one before */
            if (ui.page == PG_DRUMS) l = ui.lane;
            ui.lseed[l] = (uint16_t)((ui.lseed[l] + (d > 0 ? 1 : 999)) % 1000u);
            ax_reroll(l, ui.lseed[l]);
        } else { want_step(d); cfg.learned |= 2; }
    }
    for (i = 0; i < 4; i++)
        if ((d = plat_enc(EN_K1 + i)) != 0) {
            const int p = knob_par(i);
            ui.t_touch = ui.now;
            if (ui.page == PG_SAVE) { if (i == 0) cfg.wake = (uint8_t)((cfg.wake & 6) | (d > 0)); if (i == 1) { cfg.wake = (uint8_t)((cfg.wake & 1) | cl((cfg.wake >> 1) + (d > 0 ? 1 : -1), 0, 2) << 1); ax_mode(cfg.wake >> 1); } ui.knob = 0; ui.t_knob = ui.now; continue; }
            if (p >= 0) { turn(p, d); ui.knob = (uint8_t)i; ui.t_knob = ui.now; }
        }
    if (ui.w_wait && ui.now - ui.t_want > 160u) {
        ui.w_wait = 0;
        if (ui.back) ax_visit(ui.go); else { ax_took(ui.w_want, ui.seed_want); ax_world(ui.w_want, ui.seed_want); }
        ui.seed_ask = ui.back && !ui.go ? ax_seed_now : ui.seed_want;
        if (!ax_playing) ax_play(1);
    }
}
static void settings_keep(void)
{
    cfg.lights = ui.pv[P_LIGHTS]; cfg.midi = ui.pv[P_MIDI]; cfg.sync = ui.pv[P_SYNC];
    if (memcmp(&cfg, &cfg_was, sizeof cfg)) { cfg.magic = SET_MAGIC; if (plat_store_save(OBJ_PROJ, &cfg, sizeof cfg) == 0) cfg_was = cfg; }
}
static void go(int page)
{
    if ((ui.page == PG_SAVE || ui.page == PG_SETUP) && page != ui.page) settings_keep();
    if (page == ui.page && PG[page].n > 1) ui.two = (uint8_t)((ui.two + 1) % PG[page].n);
    else ui.two = 0;
    ui.page = (uint8_t)page;
    ui.t_knob = 0; ui.t_say = 0;
    if (page != PG_HOME) cfg.learned |= 64;
    if (ui.rec && !(page >= PG_BASS && page <= PG_LEAD)) { ui.rec = 0; ax_rec(0); }
}
static void tune_save(int i)
{
    int k, rc;
    memset(&tbuf, 0, sizeof tbuf);
    tbuf.magic = TUNE_MAGIC; tbuf.g = ax_g; tbuf.filt = ui.filt;
    for (k = 0; k < NP; k++) tbuf.par[k] = ui.pv[k];
    rc = plat_tune_save(i, &tbuf, sizeof tbuf);
    if (rc) { ui_say("NOT SAVED", "THE FLASH SAID NO"); return; }
    slot[i].has = 1; slot[i].world = tbuf.g.world; slot[i].seed = tbuf.g.seed; ui.cur_slot = (uint8_t)(i + 1);
    cfg.last = (uint8_t)(i + 1);
    settings_keep();
    { char n[32]; tune_name(n, tbuf.g.world, tbuf.g.seed); ui_say("SAVED", n); }
}
static int tune_read(int i)                      /* into tbuf; one from before the arp is given one */
{
    const int n = plat_tune_load(i, &tbuf, sizeof tbuf);
    int k;
    if (n == (int)sizeof tbuf && tbuf.magic == TUNE_MAGIC) return tbuf.g.world < NW;
    if (n != 464 || tbuf.magic != TUNE_OLD || tbuf.g.world >= NW) return 0;
    {
        uint8_t old[65];
        memcpy(old, (const uint8_t *)&tbuf + 396, sizeof old);
        for (k = 0; k < NP; k++) tbuf.par[k] = k < 64 ? old[k] : (uint8_t)AX_P[k].def;
        tbuf.filt = (int8_t)old[64];
    }
    ax_old_tune(&tbuf.g); tbuf.magic = TUNE_MAGIC;
    return 1;
}
static int tune_load(int i)
{
    int k;
    if (!tune_read(i)) return 0;
    for (k = 0; k < NP; k++) if (k != P_MIDI && k != P_LIGHTS && k != P_SYNC) setp(k, tbuf.par[k]);
    ui.filt = tbuf.filt; ax_filter(ui.filt);
    ax_genome(&tbuf.g);
    ui.seed_ask = tbuf.g.seed; ui.cur_slot = (uint8_t)(i + 1);
    return 1;
}
static void all_auto(void) { ax_auto(); ui.filt = 0; ax_filter(0); setp(P_HOLD, 0); ui_say("ALL AUTO", "THE BAND HAS IT AGAIN"); }
static void page_reset(int pg)
{
    int k;
    char b[24];
    for (k = 0; k < PG[pg].n * 4; k++) { const int p = pg == PG_MIX && k > 8 ? -1 : PG[pg].p[k / 4] + k % 4; if (p >= 0) setp(p, AX_P[p].def); }
    b[0] = 0; cat(b, PG[pg].name); cat(b, " RESET");
    ui_say(b, "EVERY KNOB BACK TO THE TUNE");
}

/* ---- buttons and keys */
static void on_btn(int b)
{
    int i;
    ui.t_btn[b] = ui.now; ui.used_btn &= ~(1u << b); ui.t_touch = ui.now;
    if (b == B_PLAY) { ax_play(!ax_playing); return; }
    if (b == B_REC) {
        if (ui.page < PG_BASS || ui.page > PG_LEAD) { saylong("TEACH ME A TUNE", "OPEN BASS, CHORDS OR LEAD, REC, PLAY"); return; }
        ui.rec ^= 1u; ax_rec(ui.rec);
        if (ui.rec) saylong("LISTENING", "PLAY THE WHITE KEYS"); else ui_say("LEARNT", "IT IS LOCKED IN");
        return;
    }
    if (b == B_HOME) {
        if (ui.now - ui.t_home < 380u) { all_auto(); ui.t_home = 0; } else ui.t_home = ui.now;
        go(PG_HOME);
        return;
    }
    if (b == B_GLO && ui.page == PG_SETUP && ui.two) { go(PG_FORM); return; }
    for (i = 1; i < NPG; i++) if (PG[i].btn == b) { go(i); return; }
}
static void on_btn_up(int b)
{
    if (ui.used_btn >> b & 1u) return;
    if (b == B_OCTUP) { ax_mutate(0); cfg.learned |= 32; }
    if (b == B_OCTDN) ax_mutate(1);
}
static void layer_key(int l)
{
    char s[24];
    const uint32_t b = 1u << l;
    ax_force(l);
    s[0] = 0; cat(s, AX_LAYER[l]);
    if ((ax_forced_on | ax_forced_off) & b) ui_say(s, "BACK TO THE BAND");
    else ui_say(s, ax_audible & b ? "HELD OUT" : "HELD IN");
}
static int white_of(int k) { int i; for (i = 0; i < 16; i++) if (WHITE[i] == k) return i; return -1; }
static int black_of(int k) { int i; for (i = 0; i < 11; i++) if (BLACK[i] == k) return i; return -1; }
static int note_layer(void) { return ui.page == PG_BASS ? L_BASS : ui.page == PG_CHORDS ? L_CHORD : ui.page == PG_LEAD ? L_LEAD : ui.page == PG_ARP ? L_ARP : -1; }
static void on_key(int k)
{
    const int w = white_of(k);
    ui.t_key[k] = ui.now; ui.key_done[k] = 0; ui.t_touch = ui.now;
    if (w < 0) { if (ui.page == PG_DRUMS && black_of(k) < 4) ui.lane = (uint8_t)black_of(k); else cfg.learned |= 4; return; }
    if (note_layer() >= 0) { ax_note(note_layer(), w, 1); return; }
    if (ui.page == PG_DRUMS) { ax_step(ui.lane, w + ((ui.two && 0) ? 16 : 0)); return; }
    if (ui.page == PG_SAVE) return;              /* on release, or held */
    if (ui.page == PG_MIX && w < NL) return;     /* on release, or held: a lock */
    if (w < NL) { layer_key(w); cfg.learned |= 8; }
    else if (w < 14) { ax_goto(w - 8); ui_say(AX_SECN[w - 8], "ON THE NEXT BAR"); cfg.learned |= 8; }
    else if (w == 14) { setp(P_HOLD, !ui.pv[P_HOLD]); ui_say(ui.pv[P_HOLD] ? "HOLDING" : "MOVING ON", ui.pv[P_HOLD] ? "STAYS IN THIS SECTION" : "THE FORM RUNS AGAIN"); }
    else {                                       /* another world, and a tune of it not heard yet */
        const int to = ((ui.w_wait ? ui.w_want : ax_world_next) + 1 + (int)(ax_hash(ui.now * 7u + ui.dice) % (NW - 1))) % NW;
        want_world(to);
    }
}
static void on_key_up(int k)
{
    const int w = white_of(k);
    if (w < 0) return;
    if (note_layer() >= 0) { ax_note(note_layer(), w, 0); return; }
    if (ui.page == PG_MIX && w < NL && !ui.key_done[k]) { layer_key(w); return; }
    if (ui.page == PG_SAVE && !ui.key_done[k] && ui.now - ui.t_key[k] < 700u) {
        if (!slot[w].has) saylong("EMPTY", "HOLD THE KEY TO SAVE THIS TUNE HERE");
        else if (tune_load(w)) { char n[32]; tune_name(n, tbuf.g.world, tbuf.g.seed); ui_say("LOADED", n); }
        else ui_say("COULD NOT READ IT", "");
    }
}
static void poll(void)
{
    uint32_t b = plat_buttons(), k = plat_keys(), e, fx = 0;
    int i;
    ui.now = plat_ms();
    e = b & ~ui.btn;
    for (i = 0; e; i++, e >>= 1) if (e & 1u) { ui.btn |= 1u << i; on_btn(i); }
    e = ui.btn & ~b;
    for (i = 0; e; i++, e >>= 1) if (e & 1u) { ui.btn &= ~(1u << i); on_btn_up(i); }
    if ((b >> B_OCTDN & 1u) && (b >> B_OCTUP & 1u)) ui.used_btn |= 1u << B_OCTDN | 1u << B_OCTUP;      /* both: update mode, not a mutation */
    e = k & ~ui.keys;
    for (i = 0; e; i++, e >>= 1) if (e & 1u) { ui.keys |= 1u << i; on_key(i); }
    e = ui.keys & ~k;
    for (i = 0; e; i++, e >>= 1) if (e & 1u) { ui.keys &= ~(1u << i); on_key_up(i); }
    for (i = ui.page == PG_DRUMS ? 4 : 0; i < NFX; i++) if (k >> BLACK[i] & 1u) fx |= 1u << i;
    if (fx != ui.fx) { ui.fx = fx; ax_fx(fx); }
    for (i = 1; i < NPG; i++)                    /* a page's button held: its knobs back to the tune */
        if (i == ui.page && PG[i].n && (b >> PG[i].btn & 1u) && !(ui.used_btn >> PG[i].btn & 1u) && ui.now - ui.t_btn[PG[i].btn] > 1100u) { ui.used_btn |= 1u << PG[i].btn; page_reset(i); }
    ui.help = (b >> B_HOME & 1u) && ui.now - ui.t_btn[B_HOME] > 550u;
    if (ui.help) cfg.learned |= 128;
    if (ui.page == PG_MIX)
        for (i = 0; i < NL; i++) if ((k >> WHITE[i] & 1u) && !ui.key_done[WHITE[i]] && ui.now - ui.t_key[WHITE[i]] > 600u) { ui.key_done[WHITE[i]] = 1; ui_say(AX_LAYER[i], ax_locks >> i & 1 ? "FREE TO EVOLVE" : "LOCKED AS IT IS"); ax_lock(i); }
    if (ui.page == PG_SAVE)
        for (i = 0; i < 16; i++) if ((k >> WHITE[i] & 1u) && !ui.key_done[WHITE[i]] && ui.now - ui.t_key[WHITE[i]] > 900u) { ui.key_done[WHITE[i]] = 1; tune_save(i); }
    enc();
}
static void ui_input_only(void) { poll(); }

/* ---- the lights */
static void lights(void)
{
    uint32_t b = 0, k = 0;
    const uint32_t cur = ax_stepn ? ax_stepn - 1u : 0u;
    const int blink = (ui.now >> 7 & 1u) != 0;
    int i;
    b |= 1u << PG[ui.page].btn;
    if (ui.two && blink) b &= ~(1u << PG[ui.page].btn);
    if (ax_playing && (cur & 3u) < 2u) b |= 1u << B_PLAY;
    if (ui.rec) b |= 1u << B_REC;
    if (ui.now - ui.t_mut < 300u) b |= 1u << (ui.mut_k == 5 ? B_OCTDN : B_OCTUP);
    for (i = 0; i < 11; i++) if (ui.keys >> BLACK[i] & 1u) k |= 1u << BLACK[i];
    if (note_layer() >= 0) {                     /* the chord's own notes glow */
        const int sc = ui.pv[P_SCALE] ? ui.pv[P_SCALE] - 1 : ax_g.scale, key = ui.pv[P_KEY] ? ui.pv[P_KEY] - 1 : ax_g.key;
        for (i = 0; i < 16; i++) { const int pc_ = (key + ax_semi(sc, i)) % 12; int j; for (j = 0; j < 4; j++) if (ax_chord[j] % 12 == pc_) k |= 1u << WHITE[i]; }
    } else if (ui.page == PG_DRUMS) {
        for (i = 0; i < 16; i++) if (((ax_g.d[ui.lane].on >> i & 1u) != 0) != (ax_playing && (int)(cur & 15u) == i)) k |= 1u << WHITE[i];
        k |= 1u << BLACK[ui.lane];
    } else if (ui.page == PG_SAVE) {
        for (i = 0; i < 16; i++) if (slot[i].has && !(ui.cur_slot == i + 1 && blink)) k |= 1u << WHITE[i];
    } else {
        for (i = 0; i < NL; i++)
            if ((ax_audible >> i & 1u) && mu.env[i] < 0.75f) k |= 1u << WHITE[i];
        {
            if (ax_sec) k |= 1u << WHITE[8 + ax_sec];
            if (ax_sec_next && ax_sec_next < NSEC) { if (blink) k |= 1u << WHITE[8 + ax_sec_next]; }
            if (ui.pv[P_HOLD]) k |= 1u << WHITE[14];
        }
    }
    plat_glow(ui.pv[P_LIGHTS]);
    plat_play_red(ui.rec);
    plat_leds(b, k);
}

/* ---- the music, for the pictures */
static void trail(void);
static void music(void)
{
    int l;
    trail();
    const uint32_t st = ax_stepn, ms = plat_ms();
    float dt = (float)(ms - ui.t_frame) * 0.001f, sl;
    if (dt > 0.12f) dt = 0.12f;
    ui.t_frame = ms;
    mu.dt = dt; mu.tm += dt;
    if (mu.tm > 4000.0f) mu.tm -= 4000.0f;
    if (st != mu.seen_step) { mu.seen_step = st; mu.step_ms = ms; }
    sl = 15000.0f / (ax_bpm > 40.0f ? ax_bpm : 120.0f);
    mu.step = (float)(st ? (st - 1u) & 4095u : 0u) + (mu.playing ? clf((float)(ms - mu.step_ms) / sl, 0.0f, 0.99f) : 0.0f);
    mu.beat = mu.step * 0.25f - fm_floorf(mu.step * 0.25f);
    mu.fired = 0;
    for (l = 0; l < NL; l++) {
        const uint32_t h = ax_hits[l];
        mu.env[l] *= fm_expf(-dt * (l >= L_BASS ? 4.5f : 7.0f));
        if (h != mu.hits[l]) { mu.hits[l] = h; mu.fired |= 1u << l; mu.env[l] = 1.0f; }
    }
    mu.kick = mu.env[L_KICK];
    mu.en = clf(ax_energy, 0.0f, 1.0f); mu.rise = ax_rise; mu.playing = ax_playing; mu.sec = ax_sec; mu.w = ax_world_now;
    rings_run();
    if (ax_sec != ui.was_sec) { ui.was_sec = ax_sec; if (mu.playing && (ax_sec == SEC_DROP || ax_sec == SEC_PEAK)) fx_flash = 1.0f; }
    if (ax_world_now != ui.was_w || ax_seed_now != ui.was_seed) {
        if (ax_world_now != ui.was_w) { ui.t_world = ms; if (mu.w == W_DUB || mu.w == W_DRIFT) pt_seed(); }
        ui.was_w = ax_world_now; ui.was_seed = ax_seed_now; ui.seed_ask = ax_seed_now; ui.t_card = ms; if (!ui.w_wait) ui.go = 0;
        if (ax_seed_now < ax_tunes(0)) { ui.seed_w[ax_world_now] = ax_seed_now; ui.been |= (uint8_t)(1u << ax_world_now); }
        for (l = 0; l < NL; l++) ui.lseed[l] = ax_seed_now;
    }
    if (ax_mut_n != ui.mut_n) {
        static const char *const K[6] = {"", "A NEW RHYTHM", "NEW NOTES", "A NEW TONE", "ALL NEW", "BACK TO THE START"};
        ui.mut_n = ax_mut_n; ui.mut_l = (uint8_t)(ax_mut_layer < 0 ? 255 : ax_mut_layer); ui.mut_k = ax_mut_kind;
        if (ui.mut_l == 255) ui_say("UNDONE", "");
        else if (ms - ui.t_mut > 9000u || ui.mut_k == 4 || ui.now - ui.t_touch < 700u) { if (ms - ui.t_say > 2500u) ui_say(AX_LAYER[ui.mut_l], K[ui.mut_k < 6 ? ui.mut_k : 0]); }
        ui.t_mut = ms;
    }
    /* the lights of the effects */
    fx_flash *= fm_expf(-dt * 5.0f);
    if (fx_flash < 0.02f) fx_flash = 0.0f;
    if (ui.fx >> FX_CRASH & 1u && fx_flash < 0.3f && ms - ui.t_key[BLACK[FX_CRASH]] < 60u) fx_flash = 1.0f;
    { const float ic = ui.fx >> FX_FREEZE & 1u ? 1.0f : 0.0f; fx_ice += (ic - fx_ice) * 0.3f; if (fx_ice < 0.02f) fx_ice = 0.0f; }
    fx_dark = ui.fx >> FX_GATE & 1u ? (mu.beat < 0.5f ? 0.15f : 0.6f) : 0.0f;                 /* once a beat, not with every chop: a screen that flickers as fast can harm */
    { const float s = ui.fx >> FX_SIREN & 1u ? 1.0f : 0.0f, q = wv(mu.tm * 1.7f); fx_red = s * (q > 0.0f ? 1.0f : 0.1f); fx_blue = s * (q > 0.0f ? 0.1f : 1.0f); }
    if (ui.fx >> FX_RISER & 1u) fx_flash = fm_maxf(fx_flash, 0.35f * clf((float)(ms - ui.t_key[BLACK[FX_RISER]]) * 0.0004f, 0.0f, 1.0f));
    glitch = ui.fx >> FX_STUTTER & 1u ? (uint8_t)(1u + ((uint32_t)mu.step & 3u) * 2u) : 0;
}

/* ---- pieces of a page */
static void gauge(int x, int w, int y, int p, int hot)
{
    char v[16];
    const int a = ui.pv[p], lo = AX_P[p].lo, hi = AX_P[p].hi, bw = w - 14, bx = x + 7;
    const int hu = hot ? H_ACC : H_GREY, at = p == P_TEMPO ? (a ? cl((a - 60) * bw / 140, 0, bw) : 0) : (a - lo) * bw / (hi - lo);
    val_str(v, p, a);
    textc(x + w / 2, y, &FONT_XS, p == P_VOL8 && ui.page == PG_ARP ? "LEVEL" : AX_P[p].name, hu, hot ? 14 : 9);
    if (tw(&FONT_B, v) > w - 2) textc(x + w / 2, y + 16, &FONT_XS, v, hot ? H_ACC : H_GREY, 15); else textc(x + w / 2, y + 14, &FONT_B, v, hot ? H_ACC : H_GREY, 15);
    rrect(bx, y + 34, bw, 5, lv(H_GREY, 3));
    if (bipolar(p)) { const int m = bw / 2; if (at > m) rect(bx + m, y + 34, at - m, 5, lv(hu, hot ? 14 : 10)); else rect(bx + at, y + 34, m - at, 5, lv(hu, hot ? 14 : 10)); rect(bx + m, y + 32, 1, 9, lv(H_GREY, 8)); }
    else if (AX_P[p].txt) { const int n = hi - lo + 1, s = bw * 16 / n; rect(bx + (a - lo) * s / 16, y + 34, (s + 15) / 16, 5, lv(hu, hot ? 14 : 10)); }
    else rect(bx, y + 34, at, 5, lv(hu, hot ? 14 : 10));
    rect(bx + cl(at - 1, 0, bw - 3), y + 33, 3, 7, lv(hu, 15));
}
static void gauges(int y)
{
    int i;
    for (i = 0; i < 4; i++) { const int p = knob_par(i); if (p >= 0) gauge(i * 60, 60, y, p, ui.knob == i && ui.now - ui.t_knob < 1600u); }
}
static void filter_bar(int y)
{
    char b[16];
    const int v = ui.filt;
    text(10, y, &FONT_B, "DJ FILTER", H_ACC, 15);
    b[0] = 0; if (v < 0) { cat(b, "LOWS "); cati(b, -v * 2); } else if (v > 0) { cat(b, "HIGHS "); cati(b, v * 2); } else cat(b, "OPEN");
    textr(230, y, &FONT_B, b, H_ACC, 15);
    rrect(10, y + 24, 220, 10, lv(H_GREY, 3));
    if (v >= 0) rect(120, y + 25, v * 2, 8, lv(H_LAY + 1, 11)); else rect(120 + v * 2, y + 25, -v * 2, 8, lv(H_LAY + 4, 11));
    rect(119, y + 21, 2, 16, lv(H_GREY, 13)); rrect(120 + v * 21 / 10 - 4, y + 20, 8, 18, 0x3F);
}
static void bubble(void)                         /* what was just done; at home, the axolotl says it */
{
    const uint32_t a = ui.now - ui.t_say;
    int w, h, x, y = ui.page == PG_HOME ? 44 : 78;
    if (!ui.t_say || a > (ui.say_len == 2 ? 3600u : 1700u)) return;
    w = tw(&FONT_B, ui.say1);
    if (tw(&FONT_XS, ui.say2) > w) w = tw(&FONT_XS, ui.say2);
    w += 22; h = ui.say2[0] ? 38 : 24;
    if (w > 236) w = 236;
    x = 120 - w / 2;
    if (a < 90u) { y += 6 - (int)a / 15; }
    rrect(x - 2, y - 2, w + 4, h + 4, 0x30); rrect(x, y, w, h, 0x3F);
    if (ui.page == PG_HOME) { int i; for (i = 0; i < 10; i++) { hs(132 + i, 150 - i / 2, y + h + i, 0x30); hs(134 + i, 148 - i / 2, y + h + i - 1, 0x3F); } }
    {   /* dark on light: no edge wanted, so plain glyphs from the grey ramp */
        const int l1 = 120 - tw(&FONT_B, ui.say1) / 2, l2 = 120 - tw(&FONT_XS, ui.say2) / 2;
        int k;
        for (k = 0; k < 2; k++) {
            const felucca_font_t *f = k ? &FONT_XS : &FONT_B;
            const char *q = k ? ui.say2 : ui.say1;
            int X = k ? l2 : l1;
            for (; *q; q++) {
                const uint32_t gi = glyph(f, (uint8_t)*q), gw = f->bw[gi], bpr = (gw + 1u) / 2u;
                const uint8_t *gd = f->data + f->off[gi];
                uint32_t gx, gy;
                for (gy = 0; gy < f->h; gy++) for (gx = 0; gx < gw; gx++) { const uint32_t c = gd[gy * bpr + gx / 2u], al = gx & 1u ? c & 15u : c >> 4; if (al > 1u) px(X - f->pad + (int)gx, y + (k ? 21 : 4) + (int)gy, lv(H_GREY, 15 - (int)al * (k ? 12 : 15) / 15)); }
                X += f->adv[gi];
            }
        }
    }
}
static void sparkle(int x, int y)                /* something here just changed */
{
    const uint32_t a = ui.now - ui.t_mut;
    int i;
    if (a > 700u) return;
    for (i = 0; i < 8; i++) { const float t = (float)i * 0.125f + (float)a * 0.0004f, r = 6.0f + (float)a * 0.026f; const int X = x + (int)(r * wv(t)), Y = y + (int)(r * wv(t + 0.25f)); rect(X - 1, Y, 3, 1, 0x3F); rect(X, Y - 1, 1, 3, 0x3F); }
}
static void ribbon(int x, int y, int w, int h)   /* the form: each section as wide as it is long, as high as it is lively */
{
    int i, s, b, e0, e1, tot = 0, at = 0;
    for (i = 0; i < ax_rows; i++) { ax_form_row(i, &s, &b, &e0, &e1); tot += b; }
    for (i = 0; i < ax_rows; i++) {
        int x0, x1, k;
        ax_form_row(i, &s, &b, &e0, &e1);
        x0 = cl(x + at * w / tot, x, x + w); at += b; x1 = cl(x + at * w / tot - 1, x, x + w);
        for (k = x0; k < x1; k++) {
            const int e = e0 + (e1 - e0) * (k - x0) / (x1 - x0), hh = 2 + e * (h - 2) / 100;
            int j;
            for (j = 0; j < hh; j++) px(k, y + h - 1 - j, lv(SEC_HUE[s], i == ax_row ? 12 : i < ax_row ? 4 : 6));
        }
        if (i == ax_row && ax_sec_bars) {
            const int X = x0 + (int)((float)(x1 - x0) * ((float)ax_sec_bar + mu.step * 0.0625f - fm_floorf(mu.step * 0.0625f)) / (float)ax_sec_bars);
            rect(X - 1, y - 2, 3, h + 3, 0x30); rect(X, y - 2, 1, h + 3, 0x3F);
        }
    }
}
static int next_sec(void)
{
    int s, b, e0, e1;
    if (ax_sec_next < NSEC) return ax_sec_next;
    ax_form_row(ax_row + 1 < ax_rows ? ax_row + 1 : 1, &s, &b, &e0, &e1);
    return s;
}
static void key_name(char *d)
{
    static const char *const M[9] = {" MINOR", " DORIAN", " PHRYG", " SPAN", " HARM", " LYDIAN", " MIXO", " MAJOR", " ARAB"};
    const int sc = ui.pv[P_SCALE] ? ui.pv[P_SCALE] - 1 : ax_g.scale, key = ui.pv[P_KEY] ? ui.pv[P_KEY] - 1 : ax_g.key;
    d[0] = 0; cat(d, AX_NOTE[key % 12]); cat(d, M[sc % 9]);
}

/* ---- home */
static void home(void)
{
    char b[40];
    int l;
    const int knob = ui.t_knob && ui.now - ui.t_knob < 1700u, filt = ui.t_filt && ui.now - ui.t_filt < 1500u;
    pose_t p;
    dance(&p, mu.w, ui.fx);
    if (ui.fx >> FX_THROW & 1u) for (l = 3; l > 0; l--) { pose_t q = p; q.x += (float)(l & 1 ? 26 * l : -26 * l) * (0.7f + 0.3f * wv(mu.tm)); q.y -= 5.0f * (float)l; q.s *= 1.0f - 0.16f * (float)l; axolotl(&q, mu.w, 0); }
    if (mu.playing) ell(p.x, 190.0f, 38.0f - (114.0f - p.y) * 0.4f, 5.0f, H_A, 1, 1);
    axolotl(&p, mu.w, 1);
    if (fx_ice > 0.4f) ice(p.x, p.y);
    if (!mu.playing) for (l = 0; l < 3; l++) { const float t = mu.tm * 0.35f + (float)l * 0.33f, f = t - fm_floorf(t); text(160 + (int)(f * 26.0f + 5.0f * wv(f)), 92 - (int)(f * 46.0f), f > 0.5f ? &FONT_C : &FONT_B, "Z", H_GREY, (int)(15.0f * (1.0f - f)) + 3); }
    /* the top: where we are */
    dimrows(0, 44, mu.w == W_PSY ? 2 : 1);
    text(8, 3, &FONT_C, WORLD_LONG[mu.w], H_ACC, 15);
    tune_name(b, mu.w, ax_seed_now);
    text(8, 25, &FONT_S, b, H_GREY, 14);
    b[0] = 0; cati(b, (int)(ax_bpm + 0.5f)); textr(232, 3, &FONT_C, b, H_GREY, 15);
    if (ui.filt) { b[0] = 0; cat(b, ui.filt < 0 ? "LOW " : "HIGH "); cati(b, ui.filt < 0 ? -ui.filt * 2 : ui.filt * 2); textr(232, 27, &FONT_XS, b, H_LAY + (ui.filt < 0 ? 4 : 1), 14); }
    else { key_name(b); textr(232, 27, &FONT_XS, b, H_GREY, 10); }
    /* the bottom: the form, and the band */
    dimrows(184, 240, mu.w == W_PSY ? 2 : 1);
    if (filt) { dimrows(184, 240, 1); filter_bar(191); }
    else if (knob) { dimrows(184, 240, 1); gauges(192); }
    else {
        ribbon(8, 188, 224, 10);
        for (l = 0; l < NL; l++) {
            const int on = ax_audible >> l & 1, X = 14 + 53 * l / 2;
            const float e = on ? mu.env[l] : 0.0f;
            critter_draw(l, X, 237 - (int)(6.0f * e) + (on ? 0 : 4), 2, 1.0f - 0.10f * e, 0.95f + 0.16f * e, on);
            if ((ax_forced_on | ax_forced_off) >> l & 1) rect(X - 6, 205, 12, 2, ax_forced_on >> l & 1 ? 0x3F : lv(H_LAY, 11));
            if (ax_locks >> l & 1) padlock(X + 5, 208, lv(H_LAY + 1, 13));
            if (ui.mut_l == l) sparkle(X, 222);
        }
    }
    if (!knob && !filt && mu.playing && !ui.fx) {          /* the section, and what is coming */
        const uint32_t left = ax_sec_bars > ax_sec_bar ? ax_sec_bars - ax_sec_bar : 1u;
        const char *const s = ax_forced_on == 0 && ui.pv[P_HOLD] ? "HOLD" : AX_SECN[ax_sec];
        text(8, 167, &FONT_B, s, SEC_HUE[ax_sec], 14);
        if (ax_sec_next < NSEC || !ui.pv[P_HOLD]) { b[0] = 0; cati(b, ax_sec_next < NSEC ? 1 : (int)left); cat(b, " > "); cat(b, AX_SECN[next_sec()]); textr(232, 167, &FONT_B, b, SEC_HUE[next_sec()], left < 3u ? 15 : 10); }
    }
    if (!mu.playing) textc(120, 164, &FONT_B, "PRESS PLAY", H_ACC, ui.now >> 9 & 1u ? 15 : 9);
}

/* ---- the pages: the world goes on behind, a long way back */
static void head_(void)
{
    const page_t *g = &PG[ui.page];
    int i;
    text(8, 4, &FONT_C, g->name, g->layer >= 0 ? LH(ui.page == PG_DRUMS ? ui.lane : g->layer) : H_ACC, 15);
    if (g->n > 1) for (i = 0; i < g->n; i++) ell((float)(14 + tw(&FONT_C, g->name) + 9 + i * 11), 15.0f, 3.4f, 3.4f, H_GREY, i == ui.two ? 15 : 5, i == ui.two ? 15 : 5);
    if (g->layer >= 0) { const int l = ui.page == PG_DRUMS ? ui.lane : g->layer; critter_draw(l, 222, 30 - (int)(5.0f * mu.env[l]), 2, 1.0f, 1.0f, ax_audible >> l & 1); if (ui.mut_l == l) sparkle(222, 16); if (ax_locks >> l & 1) padlock(196, 10, lv(H_LAY + 1, 13)); }
}
static void lamp_step(int x, int y, int w, int h, int hu, int on, int acc, int now)
{
    rrect(x, y, w, h, on ? lv(hu, (acc ? 13 : 9) + (now ? 2 : 0)) : lv(H_GREY, now ? 6 : 2));
}
static void pg_drums(void)
{
    int l, i;
    const uint32_t cur = ax_stepn ? ax_stepn - 1u : 0u, half = cur & 16u;
    for (l = 0; l < 4; l++) {
        const dlane_t *d = &ax_g.d[l];
        const int y = 42 + l * 34, sel = l == ui.lane;
        if (sel) { rrect(2, y - 4, 236, 32, lv(H_LAY + l, 2)); frame(2, y - 4, 236, 32, lv(H_LAY + l, 8)); }
        critter_draw(l, 20, y + 23 - (int)(4.0f * mu.env[l]), sel ? 2 : 1, 1.0f, 1.0f, ax_audible >> l & 1);
        for (i = 0; i < 16; i++) {
            const uint32_t b = 1u << (i + (int)half);
            const int now = mu.playing && (int)(cur & 15u) == i, on = (d->on & b) != 0, gh = (d->gho & b) != 0, x = 38 + i * 12 + (i >> 2) * 2;
            lamp_step(x, gh && on ? y + 7 : y, 10, gh && on ? 10 : 24, H_LAY + l, on, (d->acc & b) != 0, now);
            if (on && (d->rat & b)) rect(x + 4, y, 2, 24, 0x30);
        }
    }
    textc(120, 174, &FONT_XS, "WHITE KEYS: STEPS     BLACK 1-4: LANE", H_GREY, 8);
}
static void pg_roll(int li)                      /* the bass's or the lead's line */
{
    mlane_t room;
    const mlane_t *m = ax_phrase(li, &room);     /* the phrase as it stands */
    const int sung = li && ax_g.sung && m == &room;
    const int hu = H_LAY + (li ? L_LEAD : L_BASS), n = m->len ? m->len : 16;
    int i, lo = 0, hi = 7;
    const uint32_t cur = ax_stepn ? ax_stepn - 1u : 0u;
    const float sw = 224.0f / (float)n;
    for (i = 0; i < n; i++) if (m->on >> i & 1u) { if (m->deg[i] < lo) lo = m->deg[i]; if (m->deg[i] > hi) hi = m->deg[i]; }
    {
        const float rh = 118.0f / (float)(hi - lo + 1);
        for (i = lo; i <= hi; i++) if (((i % 7) + 7) % 7 == 0) rect(8, 42 + (int)((float)(hi - i) * rh), 224, (int)rh, lv(hu, 2));
        for (i = 0; i <= n; i += 4) rect(8 + (int)(sw * (float)i), 42, 1, 118, lv(H_GREY, 3));
        if (mu.playing) rect(8 + (int)(sw * (float)(cur % (uint32_t)n)), 42, (int)sw, 118, lv(H_GREY, 3));
        for (i = 0; i < 224; i++) { const float s = ax_scope[(i * 256 / 224) & 255] * 40.0f; px(8 + i, 101 - (int)clf(s, -50.0f, 50.0f), lv(hu, 5)); }      /* the sound itself, behind */
        for (i = 0; i < n; i++)
            if (m->on >> i & 1u) {
                const int x = 8 + (int)(sw * (float)i), y = 42 + (int)((float)(hi - m->deg[i]) * rh), nx = (i + 1) % n, sl = (m->sld >> nx & 1u) && (m->on >> nx & 1u);
                const int now = mu.playing && (int)(cur % (uint32_t)n) == i, w = (int)(sw * (sung ? (float)__builtin_ctz(~(m->nx >> i >> 1)) + 0.8f : sl ? 1.0f : 0.4f + (float)(m->gate > 100 ? 100 : m->gate) * 0.005f));
                rrect(x + 1, y + 1, w < 4 ? 4 : w, (int)rh - 1 < 5 ? 5 : (int)rh - 1, now ? 0x3F : lv(hu, m->acc >> i & 1u ? 13 : 9));
                if (sl && nx) { const int y2 = 42 + (int)((float)(hi - m->deg[nx]) * rh); line((float)(x + (int)sw - 1), (float)y + rh * 0.5f, (float)(8 + (int)(sw * (float)nx) + 2), (float)y2 + rh * 0.5f, 2.0f, lv(hu, 9)); }
            }
    }
    { char b[8]; const int nn = ax_note_now[li]; b[0] = 0; if (nn) { cat(b, AX_NOTE[nn % 12]); cati(b, nn / 12 - 1); textr(204, 7, &FONT_B, b, H_GREY, 13); } }
    textc(120, 164, &FONT_XS, ui.rec ? "LISTENING... REC WHEN DONE" : "WHITE KEYS PLAY, IN KEY     REC: TEACH IT", ui.rec ? H_LAY : H_GREY, ui.rec ? 14 : 8);
}
/* where a sound has been, and where it is: the filter's path, and how far it has turned into something else */
#define NTRL 112
static struct { int8_t cut[2][NTRL], mo[2][NTRL]; uint8_t at; uint32_t t; } trl;
static void trail(void)
{
    int k;
    if (!mu.playing || ui.now - trl.t < 70u) return;
    trl.t = ui.now; trl.at = (uint8_t)((trl.at + 1u) % NTRL);
    for (k = 0; k < 2; k++) { trl.cut[k][trl.at] = (int8_t)(ax_move[k][0] * 100.0f); trl.mo[k][trl.at] = (int8_t)(ax_move[k][1] * 100.0f); }
}
static void trail_draw(int k, int y, int h, int hu)
{
    text(8, y - 1, &FONT_XS, "FILTER", hu, 14); textr(232, y - 1, &FONT_XS, "MORPH", H_GREY, 13);
    y += 13; h -= 13;
    {
    const int m = trl.mo[k][trl.at], cy = y + h / 2;
    int i;
    for (i = 0; i < NTRL; i++) {
        const int q = (trl.at + 1 + i) % NTRL, a = cy - trl.cut[k][q] * (h / 2 - 3) / 100, b = y + h - 2 - trl.mo[k][q] * (h - 4) / 100, x = 8 + i * 2, l = 3 + i * 11 / NTRL;
        rect(x, a, 2, y + h - a, lv(hu, 1 + i * 3 / NTRL)); rect(x, a - 1, 2, 3, lv(hu, l)); rect(x, b, 2, 2, lv(H_GREY, l));
    }
    ell(232.0f, (float)(cy - trl.cut[k][trl.at] * (h / 2 - 3) / 100), 4.0f, 4.0f, hu, 15, 12);
    ell(232.0f, (float)(y + h - 2 - m * (h - 4) / 100), 2.5f, 2.5f, H_GREY, 15, 15);
    }
}
static void pg_move(void) { trail_draw(0, 42, 118, H_LAY + L_LEAD); textc(120, 164, &FONT_XS, "THE LEAD'S SOUND, ON THE MOVE", H_GREY, 8); }
static void pg_arp(void)                         /* the bar it is playing, and itself crawling through it */
{
    const int T = ax_arp_rate ? ax_arp_rate : 16, now = ax_arp_at % T, hu = LH(L_ARP), cw = 224 / T;
    int i, v[32], vel[32], g[32], lo = 0, hi = 8;
    char b[24];
    for (i = 0; i < T; i++) { v[i] = ax_arp_look(i, &vel[i], &g[i]); if (v[i] > -99) { if (v[i] < lo) lo = v[i]; if (v[i] > hi) hi = v[i]; } }
    {
        const float rh = 76.0f / (float)(hi - lo + 1), x0 = 120.0f - (float)(cw * T) * 0.5f;
        float px_ = 0, py = 0;
        int j, k, has = 0;
        for (i = lo; i <= hi; i++) if ((i & 3) == 0) rect((int)x0, 38 + (int)((float)(hi - i) * rh), cw * T, (int)rh, lv(hu, 2));      /* the chord's lowest, in each octave */
        for (i = 0; i < T; i += T / 4) rect((int)x0 + i * cw, 38, 1, 76, lv(H_GREY, 4));
        for (i = 0; i < T; i++) if (v[i] > -99) { const int w = cw * g[i] / 100, h = (int)rh - 1; rrect((int)x0 + i * cw + 1, 39 + (int)((float)(hi - v[i]) * rh), w < 5 ? 5 : w, h < 6 ? 6 : h, lv(hu, i == now && mu.playing ? 15 : 4 + vel[i] / 13)); }
        if (mu.playing && (ax_audible >> L_ARP & 1u)) {      /* its last five notes are its body */
            for (j = 5, k = 0; j >= 0; j--) {
                const int n = now - j;
                float x, y, r;
                if (n < 0 || v[n] <= -99) continue;
                x = x0 + ((float)n + 0.5f) * (float)cw; y = 38.0f + ((float)(hi - v[n]) + 0.5f) * rh - (j == 0 ? 3.0f * mu.env[L_ARP] : 0.0f); r = 3.0f + (float)(5 - j) * 0.75f;
                if (has) line(px_, py, x, y, 3.0f, lv(hu, 8));
                ell(x, y, r, r, hu, 14, 7); px_ = x; py = y; has = 1; k = j;
            }
            if (has && k == 0) { ell(px_ + 3.0f, py - 1.5f, 2.6f, 2.6f, H_GREY, 15, 15); rect((int)px_ + 3, (int)py - 2, 2, 2, 0x30); line(px_, py - 5.0f, px_ - 3.0f, py - 11.0f, 1.5f, lv(hu, 12)); line(px_ + 2.0f, py - 5.0f, px_ + 5.0f, py - 11.0f, 1.5f, lv(hu, 12)); }
        }
    }
    trail_draw(1, 116, 47, hu);
    { static const char *const R[5] = {"1/8", "1/8T", "1/16", "1/16T", "1/32"}; b[0] = 0; cat(b, R[T == 8 ? 0 : T == 12 ? 1 : T == 16 ? 2 : T == 24 ? 3 : 4]); textr(204, 7, &FONT_B, b, H_GREY, 13); }
    textc(120, 165, &FONT_XS, ax_audible >> L_ARP & 1u ? "WHITE KEYS: GIVE IT ANOTHER CHORD" : "NOT PLAYING: HOME, THEN WHITE KEY 9", H_GREY, 8);
}
static void chord_name(char *d, int deg)
{
    const int sc = ui.pv[P_SCALE] ? ui.pv[P_SCALE] - 1 : ax_g.scale, key = ui.pv[P_KEY] ? ui.pv[P_KEY] - 1 : ax_g.key, ext = ui.pv[P_CCOL] ? ui.pv[P_CCOL] : ax_g.cext;
    const int r = ax_g.par ? 0 : deg, base = ax_semi(sc, r), th = ax_semi(sc, r + 2) - base, sv = ax_semi(sc, r + 6) - base;
    d[0] = 0; cat(d, AX_NOTE[(key + ax_semi(sc, deg) + 120) % 12]);
    if (ext == 4) { cat(d, "sus"); return; }
    if (ax_g.world != W_TECHNO && deg == 6 && ext >= 2) { cat(d, "9sus"); return; }
    if (th == 3) cat(d, "m");
    if (ext == 2) cat(d, sv == 11 ? "maj7" : "7");
    if (ext == 3) cat(d, sv == 11 ? "maj9" : ax_semi(sc, r + 8) - base == 13 ? "7" : "9");      /* (a flat ninth is not played) */
}
static void pg_chords(void)
{
    int i, k;
    char b[16];
    const int n = ax_g.nprog ? ax_g.nprog : 1, at = ax_chord_at;
    for (i = 0; i < 4; i++) {
        const int on = i == at % 4 && i < n, x = 8 + i * 57, h = 50 + (on ? (int)(5.0f * mu.env[L_CHORD]) : 0);
        rrect(x, 42, 53, h, lv(H_LAY + 5, i >= n ? 1 : on ? 9 : 3));
        if (i < n) { chord_name(b, ax_prog[i]); textc(x + 26, 57, tw(&FONT_C, b) < 50 ? &FONT_C : &FONT_B, b, on ? H_GREY : H_LAY + 5, on ? 15 : 11); }
    }
    for (i = 0; i < 32; i++) {                   /* when it is struck */
        const int on = ax_g.con >> i & 1u, now = mu.playing && (int)((ax_stepn ? ax_stepn - 1u : 0u) & 31u) == i;
        rrect(8 + i * 7, 104, 6, 12, on ? lv(H_LAY + 5, now ? 15 : 10) : lv(H_GREY, now ? 7 : 2));
    }
    for (i = 0, k = 0; i < 36; i++) {            /* the hand on a keyboard, C3 up */
        static const uint8_t BLK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
        int j, held = 0;
        for (j = 0; j < 4; j++) held |= ax_chord[j] == 48 + i;
        if (!BLK[i % 12]) { rect(15 + k * 10, 123, 9, 36, held ? lv(H_LAY + 5, 11 + (int)(4.0f * mu.env[L_CHORD])) : lv(H_GREY, 9)); k++; }
    }
    for (i = 0, k = 0; i < 36; i++) {
        static const uint8_t BLK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
        int j, held = 0;
        for (j = 0; j < 4; j++) held |= ax_chord[j] == 48 + i;
        if (BLK[i % 12]) rect(15 + k * 10 - 4, 123, 7, 22, held ? lv(H_LAY + 5, 11 + (int)(4.0f * mu.env[L_CHORD])) : lv(H_GREY, 0)); else k++;
    }
    textc(120, 164, &FONT_XS, ui.rec ? "LISTENING... REC WHEN DONE" : "WHITE KEYS PLAY CHORDS     REC: TEACH IT", ui.rec ? H_LAY : H_GREY, ui.rec ? 14 : 8);
}
static void pg_space(void)
{
    int i;
    static const uint8_t ET[8] = {3, 1, 2, 3, 4, 5, 6, 8};
    const float sp = 16.0f + 5.0f * (float)ET[ui.pv[P_ETIME]], fb_ = clf(0.62f + ((float)ui.pv[P_EFB] - 50.0f) * 0.007f, 0.1f, 1.0f), wet = clf(0.6f + ((float)ui.pv[P_ECHO] - 50.0f) * 0.01f, 0.1f, 1.1f);
    const float vb = (float)ui.pv[P_VERB] * 0.01f, vs = (float)ui.pv[P_VSIZE] * 0.01f;
    float g = 1.0f, x = 26.0f;
    for (i = 5; i > 0; i--) ring(120.0f, 172.0f, (40.0f + 90.0f * vs) * (float)i * 0.2f + 6.0f * mu.env[L_SNARE] + 10.0f, 2.0f + 5.0f * vb, lv(H_B, 1 + (int)(vb * 9.0f * (1.0f - (float)i * 0.12f))));
    hs(0, 240, 173, lv(H_GREY, 4)); rect(0, 174, 240, 8, 0x31);
    for (i = 0; i < 12 && x < 250.0f; i++) {     /* a jellyfish, and its repeats going away */
        const float late = mu.env[L_CHORD] * (i ? g : 1.0f);
        critter_draw(L_CHORD, (int)x, 150 - (int)(20.0f * late) - i * 3, i == 0 ? 3 : g > 0.55f ? 2 : 1, 1.0f, 1.0f, g > 0.12f);
        x += sp; g *= i == 0 ? wet * fb_ : fb_;
    }
    text(8, 32, &FONT_XS, "THE ECHO", H_LAY + 5, 12); textr(232, 32, &FONT_XS, "THE ROOM", H_B, 14);
}
static void pg_form(void)
{
    int i, s, b, e0, e1, tot = 0, at = 0, sp = 0;
    char t[32];
    const float pos = ax_sec_bars ? ((float)ax_sec_bar + mu.step * 0.0625f - fm_floorf(mu.step * 0.0625f)) / (float)ax_sec_bars : 0.0f;
    textc(120, 32, &FONT_L, ui.pv[P_HOLD] ? "HOLD" : AX_SECN[ax_sec], SEC_HUE[ax_sec], 14);
    for (i = 0; i < ax_rows; i++) { ax_form_row(i, &s, &b, &e0, &e1); tot += b; }
    for (i = 0; i < ax_rows; i++) {
        int x0, x1, k;
        ax_form_row(i, &s, &b, &e0, &e1);
        x0 = cl(at * 240 / tot, 0, 240); at += b; x1 = cl(at * 240 / tot, 0, 240);      /* (a new arrangement can come in while it is drawn) */
        for (k = x0; k < x1; k++) {
            const int e = e0 + (e1 - e0) * (k - x0) / (x1 - x0), y0 = 172 - e * 72 / 100;
            int y;
            for (y = y0; y < 172; y++) px(k, y, y < y0 + 3 ? lv(SEC_HUE[s], i == ax_row ? 15 : 10) : lv(SEC_HUE[s], (i == ax_row ? 9 : 4) - (y - y0) / 24));
            px(x0, 171, 0x30);
        }
        if (i == ax_row) sp = x0 + (int)((float)(x1 - x0) * pos);
        if (x1 - x0 > 24) { static const char *const ABBR[NSEC] = {"IN", "GRV", "BLD", "DROP", "PEAK", "BRK"}; textc((x0 + x1) / 2, 157, &FONT_XS, ABBR[s], H_GREY, i == ax_row ? 15 : 9); }
    }
    ax_form_row(ax_row, &s, &b, &e0, &e1);
    { pose_t p; dance(&p, mu.w, 0); p.s = 0.24f; p.x = (float)cl(sp, 14, 226); p.y = 172.0f - ((float)e0 + (float)(e1 - e0) * pos) * 0.72f - 19.0f - 5.0f * fm_fabsf(wv(mu.beat * 0.5f)); axolotl(&p, mu.w, 1); }      /* it walks the hills */
    t[0] = 0; cat(t, "BAR "); cati(t, (int)ax_sec_bar + 1); cat(t, " OF "); cati(t, (int)ax_sec_bars); text(8, 68, &FONT_XS, t, H_GREY, 11);
    t[0] = 0; cat(t, "NEXT: "); cat(t, AX_SECN[next_sec()]); textr(232, 68, &FONT_XS, t, SEC_HUE[next_sec()], 13);
}
static void pg_mix(void)
{
    int l;
    for (l = 0; l < NL; l++) {
        const int x = 14 + 53 * l / 2, v = ui.pv[l == L_ARP ? P_VOL8 : P_VOL0 + l], on = ax_audible >> l & 1, y = 146 - v * 96 / 100;
        rrect(x - 6, 46, 12, 104, lv(H_GREY, 2));
        rrect(x - 6, y, 12, 150 - y, lv(LH(l), on ? 5 : 2));
        if (on) { const int m = (int)((float)(150 - y) * clf(ax_glow[l], 0.0f, 1.0f)); rect(x - 4, 150 - m, 8, m, lv(LH(l), 11)); }
        rrect(x - 10, y - 3, 20, 7, l / 4 == ui.two ? 0x3F : lv(H_GREY, 10));
        critter_draw(l, x, 178 - (int)(3.0f * mu.env[l] * (float)on), 2, 0.92f, 0.95f, on);
        if (ax_locks >> l & 1) padlock(x - 3, 34, lv(H_LAY + 1, 13));
        if ((ax_forced_on | ax_forced_off) >> l & 1) rect(x - 8, 180, 16, 2, ax_forced_on >> l & 1 ? 0x3F : lv(H_LAY, 12));
    }
    textr(234, 9, &FONT_XS, "KEYS 1-9: IN / OUT   HOLD: LOCK", H_GREY, 9);
}
static void pg_setup(void)
{
    char b[40];
    pose_t p;
    dance(&p, mu.w, 0);
    p.x = 190.0f; p.y = 82.0f; p.s = 0.52f; axolotl(&p, mu.w, 1);
    b[0] = 0; cati(b, (int)(ax_bpm + 0.5f)); { const int x = text(10, 38, &FONT_L, b, H_ACC, 15); text(x + 6, 52, &FONT_B, "BPM", H_GREY, 10); }
    key_name(b); text(10, 74, &FONT_C, b, H_GREY, 14);
    b[0] = 0; cat(b, "CPU "); cati(b, (int)plat_cpu_pct()); cat(b, "%  PEAK "); cati(b, (int)plat_cpu_peak()); cat(b, "%"); text(10, 104, &FONT_XS, b, H_GREY, 9);
    text(10, 119, &FONT_XS, plat_usb_power() ? "ON USB POWER" : "ON ITS BATTERY", H_GREY, 9);
    text(10, 134, &FONT_XS, "MIDI IN: 1 LEAD 2 BASS 4 CHORDS 5 ARP", H_GREY, 9);
    text(10, 149, &FONT_XS, "CC 1 FILTER, CC 20-99 EVERY KNOB", H_GREY, 9);
    textr(232, 166, &FONT_XS, "AXO-1 " EN_VERSION, H_ACC, 11);
}
static void pg_save(void)
{
    int i;
    for (i = 0; i < 16; i++) {
        const int x = 5 + (i & 3) * 58, y = 32 + (i >> 2) * 37, held = ui.keys >> WHITE[i] & 1u;
        char b[4];
        rrect(x, y, 56, 34, slot[i].has ? lv(WORLD_HUE[slot[i].world], ui.cur_slot == i + 1 ? 8 : 4) : lv(H_GREY, 1));
        if (ui.cur_slot == i + 1) frame(x, y, 56, 34, 0x3F);
        if (held && !ui.key_done[WHITE[i]]) rect(x + 2, y + 28, cl((int)(ui.now - ui.t_key[WHITE[i]]) * 52 / 900, 0, 52), 4, 0x3F);
        b[0] = 0; cati(b, i + 1); text(x + 4, y + 2, &FONT_XS, b, H_GREY, slot[i].has ? 15 : 6);
        if (slot[i].has) { textr(x + 53, y + 2, &FONT_XS, AX_WORLD[slot[i].world][0] == 'D' && slot[i].world == W_DRIFT ? "DRIFT" : AX_WORLD[slot[i].world], WORLD_HUE[slot[i].world], 14); textc(x + 28, y + 16, &FONT_XS, noun(slot[i].world, slot[i].seed), H_GREY, 15); }
    }
    textc(120, 181, &FONT_XS, "TAP A WHITE KEY: PLAY IT     HOLD: SAVE HERE", H_GREY, 11);
    text(10, 200, &FONT_XS, "1: WAKES WITH", H_GREY, 9); text(10, 215, &FONT_B, WAKE[cfg.wake & 1], H_ACC, 15);
    text(98, 200, &FONT_XS, "2: PLAYS", H_GREY, 9); text(98, 215, &FONT_B, PLAYS[cfg.wake >> 1], H_ACC, 15);
    textr(232, 217, &FONT_XS, PLAYS2[cfg.wake >> 1], H_GREY, 12);
    { char n[32]; tune_name(n, mu.w, ax_seed_now); textr(232, 9, &FONT_XS, n, H_GREY, 14); }
}

/* ---- held HOME: what everything here does */
static void help(void)
{
    static const char *const H[NPG][5][2] = {
        {{"KEYS 1-9", "each player in / out"}, {"KEYS 10-14", "jump to a section"}, {"KEYS 15 16", "hold here, random world"}, {"SEQ LFO ENV", "drums, bass, chords"}, {"EDIT ARP", "lead, arp"}},
        {{"WHITE", "put a step in, accent, out"}, {"BLACK 1-4", "which drum"}, {"BLACK 5-11", "effects"}, {"ALGORITHM", "a new part for this drum"}, {"SEQ AGAIN", "more knobs"}},
        {{"WHITE", "play the bass, in key"}, {"REC", "teach it your line"}, {"ALGORITHM", "a new bass line"}, {"LFO AGAIN", "more knobs"}, {"HOLD LFO", "knobs back to the tune"}},
        {{"WHITE", "play a chord"}, {"REC", "teach it your chords"}, {"ALGORITHM", "new chords"}, {"ENV AGAIN", "more knobs"}, {"HOLD ENV", "knobs back to the tune"}},
        {{"WHITE", "play the lead, in key"}, {"REC", "teach it your tune"}, {"ALGORITHM", "a new lead line"}, {"EDIT AGAIN", "more knobs, then movement"}, {"HOLD EDIT", "knobs back to the tune"}},
        {{"WHITE", "give it a chord"}, {"ALGORITHM", "a new arpeggio"}, {"SPEED", "eighths up to 1/32"}, {"ARP AGAIN", "its sound, its movement"}, {"HOLD ARP", "knobs back to the tune"}},
        {{"KNOBS", "echo and room"}, {"FX AGAIN", "room size, dirt, air"}, {"BLACK 1", "throw the echo"}, {"BLACK 2", "freeze it"}, {"HOLD FX", "knobs back to the tune"}},
        {{"KEYS 1-9", "in / out"}, {"HOLD ONE", "lock: it stops evolving"}, {"KNOBS", "drum levels"}, {"SEL AGAIN", "the others, then the arp"}, {"HOLD SEL", "all level again"}},
        {{"TEMPO", "0 follows the tune"}, {"KEY SCALE", "auto, or yours"}, {"GLO AGAIN", "glue, MIDI, lights, clock"}, {"AND AGAIN", "the form"}, {"HOLD GLO", "all as it was"}},
        {{"LENGTH", "how long sections are"}, {"JOURNEY", "what comes after a tune"}, {"TENSION", "builds, rolls and drops"}, {"HOLD", "stay in this section"}, {"KEYS 10-14", "jump to a section"}},
        {{"TAP", "play a saved tune"}, {"HOLD", "save this one there"}, {"KNOB 1", "what it wakes up with"}, {"KNOB 2", "picked tunes, new or both"}, {"", ""}}};
    static const char *const A[5][2] = {{"PRESETS", "another world"}, {"ALGORITHM", "a new tune, or go back"}, {"SELECT", "the DJ filter"}, {"BLACK KEYS", "effects, while held"}, {"OCT+  OCT-", "mutate it, undo"}};
    int i, y = 30;
    dimrows(0, 240, 3);
    text(8, 4, &FONT_C, PG[ui.page].name, H_ACC, 15); textr(232, 8, &FONT_XS, "HOME TWICE: ALL AUTO", H_GREY, 10);
    for (i = 0; i < 5; i++, y += 19) if (H[ui.page][i][1][0]) { text(8, y + 2, &FONT_XS, H[ui.page][i][0], H_ACC, 13); text(94, y, &FONT_S, H[ui.page][i][1], H_GREY, 15); }
    hs(8, 232, y + 2, lv(H_GREY, 5)); y += 9;
    for (i = 0; i < 5; i++, y += 19) { text(8, y + 2, &FONT_XS, A[i][0], H_LAY + 1, 13); text(94, y, &FONT_S, A[i][1], H_GREY, 15); }
    textc(120, 226, &FONT_XS, "FX space   SEL mix   GLO setup, form", H_GREY, 10);
}
static void tips(void)                           /* now and then, something it can do that you have not tried */
{
    static const char *const T[8][2] = {
        {"ANOTHER WORLD?", "TURN PRESETS"}, {"NEVER HEARD THIS?", "TURN ALGORITHM FOR A NEW TUNE"}, {"THE BLACK KEYS", "ARE EFFECTS. HOLD ONE"}, {"THE WHITE KEYS", "BRING THE BAND IN AND OUT"},
        {"FEEL LIKE A DJ?", "TURN SELECT: THE FILTER"}, {"BORED OF THIS BIT?", "OCT+ MUTATES IT, OCT- GOES BACK"}, {"WANT TO GO DEEPER?", "SEQ LFO ENV EDIT ARP: THE PLAYERS"}, {"LOST?", "HOLD HOME ON ANY PAGE"}};
    int i;
    if (ui.page != PG_HOME || !mu.playing || ui.now - ui.t_touch < 14000u || ui.now - ui.t_tip < 30000u || ui.now - ui.t_say < 4000u) return;
    for (i = 0; i < 8; i++) if (!(cfg.learned >> i & 1u)) { saylong(T[i][0], T[i][1]); ui.t_tip = ui.now; return; }
}
static void card(void)                           /* a tune chosen, or just come in: its name, large */
{
    char b[32];
    const int w = ui.w_wait ? ui.w_want : ax_world_next, wait = ui.w_wait || ax_world_next != ax_world_now || ui.seed_ask != ax_seed_now;
    const uint32_t a = ui.now - ui.t_card;
    if (!ui.t_card || a > (wait ? 4000u : 1500u)) return;
    dimrows(60, 132, 2); hs(0, 240, 60, lv(WORLD_HUE[w], 11)); hs(0, 240, 131, lv(WORLD_HUE[w], 11));
    textc(120, 64, &FONT_L, WORLD_LONG[w], WORLD_HUE[w], 14);
    const int n = ui.w_wait ? ui.seed_want : ui.seed_ask;
    tune_name(b, w, n);
    textc(120, 97, &FONT_B, b, H_GREY, 15);
    if (wait && mu.playing) { const int left = 4 - (int)(((ax_stepn ? ax_stepn - 1u : 0u) & 15u) >> 2); int i; for (i = 0; i < 4; i++) rrect(94 + i * 14, 118, 11, 6, lv(WORLD_HUE[w], i < left ? 14 : 3)); }
    else if (n >= ax_tunes(w)) { rrect(103, 114, 34, 14, lv(WORLD_HUE[w], 14)); textc(120, 115, &FONT_XS, "NEW", H_GREY, 0); }
    else { b[0] = 0; cat(b, "NO. "); cati(b, n); textc(120, 115, &FONT_XS, b, H_GREY, 9); }
}
static void iris(void)                           /* a new world opens like an eye */
{
    const uint32_t a = ui.now - ui.t_world;
    int y;
    float r;
    if (!ui.t_world || a > 520u) return;
    r = 176.0f * ((float)a / 520.0f) * ((float)a / 520.0f) + 4.0f;
    for (y = 0; y < SH; y++) { const float d = (float)y - 112.0f, q = r * r - d * d; const int w = q > 0.0f ? (int)fm_sqrtf(q) : 0; hs(0, 120 - w, y, 0x30); hs(120 + w, 240, y, 0x30); }
}
static void fx_name(void)
{
    int i;
    for (i = 0; i < NFX; i++) if (ui.fx >> i & 1u) {
        const int n = tw(&FONT_C, AX_FXN[i]) + 24, y = ui.page == PG_HOME ? 158 : 150;
        rrect(120 - n / 2, y, n, 26, 0x31); frame(120 - n / 2, y, n, 26, lv(H_ACC, 13)); textc(120, y + 2, &FONT_C, AX_FXN[i], H_ACC, 15);
        return;
    }
}
static void ui_frame(void)
{
    int p;
    poll();
    for (p = 0; p < NP; p++) if (ui.now - ui.t_pv[p] > 400u) ui.pv[p] = (uint8_t)ax_get(p);      /* (moved over MIDI) */
    music();
    lights();
    tips();
    scene(mu.w);
    if (ui.page == PG_HOME) home();
    else {
        static void (*const DRAW[NPG])(void) = {0, pg_drums, 0, pg_chords, pg_move, pg_arp, pg_space, pg_mix, pg_setup, pg_form, pg_save};
        dimrows(0, 240, 2);
        head_();
        if (ui.page == PG_BASS) pg_roll(0); else if (ui.page == PG_LEAD && ui.two < 2) pg_roll(1); else DRAW[ui.page]();
        if (ui.t_filt && ui.now - ui.t_filt < 1300u) filter_bar(193);
        else if (PG[ui.page].n) { hs(0, 240, 186, lv(H_GREY, 4)); gauges(193); }
    }
    card();
    fx_name();
    bubble();
    ax_write();
    if (ui.help) help();
    iris();
    pal_mix(ui.w_wait ? mu.w : mu.w);
    push();
}

/* ---- waking up */
#define UI_SPLASH_N 30
static void ui_splash(int f)
{
    const float t = (float)f / (float)(UI_SPLASH_N - 1), e = 1.0f - (1.0f - t) * (1.0f - t);
    pose_t p;
    int i;
    if (f == 0) { prof_make(); pt_seed(); mu.w = W_DUB; pal_world = 255; }
    mu.tm += 0.033f; mu.dt = 0.033f;
    grad(0, 240, H_A, 1.0f + 5.0f * e, 0.6f);
    for (i = 0; i < NPT; i++) { pt[i].y -= 1.2f + 2.2f * pt[i].z; if (pt[i].y < 0.0f) pt[i].y += 240.0f; ring(pt[i].x, pt[i].y, 1.5f + 2.5f * pt[i].z, 1.0f, lv(H_A, 9)); }
    memset(&p, 0, sizeof p);
    p.x = 120.0f; p.y = 330.0f - 178.0f * e; p.s = 1.12f; p.sqx = 1.0f; p.sqy = 1.0f + 0.05f * wv(t); p.turn = 1.0f; p.len = 1.0f; p.al = p.ar = 0.2f + 0.24f * t; p.mouth = t > 0.6f ? 0.6f : 0.0f; p.gill = 1.0f - t; p.tail = mu.tm; p.lid = t < 0.55f ? 1.0f : 0.0f;
    axolotl(&p, W_DUB, 1);
    dimrows(0, 76, 1);
    textc(120, 14 - (int)(40.0f * (1.0f - e)), &FONT_L, "AXO-1", H_ACC, 15);
    if (t > 0.35f) textc(120, 50, &FONT_S, "THE EVER-EVOLVING SOUNDBOX", H_GREY, (int)(14.0f * (t - 0.35f) * 1.5f) + 1);
    pal_mix(W_DUB);
    push();
}
static void ui_boot(void)                        /* the settings and the tune to wake up with (before the sound starts) */
{
    settings_t c;
    int i;
    uint32_t w = W_DUB;
    memset(&ui, 0, sizeof ui);
    ui.now = plat_ms();
    if (plat_store_load(OBJ_PROJ, &c, sizeof c) == (int)sizeof c && c.magic == SET_MAGIC) cfg = c;
    if (cfg.wake > 5) cfg.wake = 0;
    ax_mode(cfg.wake >> 1);
    cfg_was = cfg;
    for (i = 0; i < NP; i++) { ui.pv[i] = AX_P[i].def; }
    setp(P_LIGHTS, cfg.lights); setp(P_MIDI, cfg.midi); setp(P_SYNC, cfg.sync);
    /* the dice: the power-on's noise and the count of power-ons, so that two are never alike, whatever the noise */
    if ((ui.dice = plat_dice()) != 0) { ui.dice = ax_hash(ui.dice + (uint32_t)(cfg.starts >> 3) * 0x9E3779B1u) | 1u; w = (cfg.starts % 8u + 1u + ax_hash(ui.dice + 1u) % (NW - 1)) % NW; }
    ax_dice(ui.dice);
    for (i = 0; i < NW; i++) ui.seed_w[i] = (uint16_t)(ui.dice ? ax_deal(i, 0, (int)(ax_hash(ui.dice + 2u + (uint32_t)i) % 199u)) : HERO[i]);
    for (i = 0; i < 16; i++)
        if (tune_read(i)) { slot[i].has = 1; slot[i].world = tbuf.g.world; slot[i].seed = tbuf.g.seed; }
    if (ui.dice) { cfg.starts = (uint16_t)(((cfg.starts >> 3) + 1u) << 3 | w); settings_keep(); }
    if ((cfg.wake & 1) && cfg.last && tune_load(cfg.last - 1)) return;
    ax_world((int)w, cfg.wake >> 1 == AX_FRESH ? ax_new((int)w, 0) : ui.seed_w[w]);                                      /* a world it did not begin in last time, and any tune of it */
}
static void ui_init(void)                        /* the first frame is next: start the music */
{
    int l;
    if (!prof_ok) prof_make();
    push_idle = poll;
    ui.now = plat_ms(); ui.t_frame = ui.now; ui.t_touch = ui.now; ui.t_tip = ui.now; ui.t_mut = ui.now;
    ui.was_w = 255; ui.mut_n = ax_mut_n; ui.t_filt = 0; ui.mut_l = 255;
    for (l = 0; l < NL; l++) mu.hits[l] = ax_hits[l];
    pt_seed();
    ax_play(1);
}
