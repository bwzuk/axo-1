/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1 in a browser: the firmware's own UI (app/ui.c) and engine (dsp/axo.c, linked beside this file) over a
 * pretend FM-1. Asking for sound runs its clock: a block of 256 frames, and a picture every 33 ms, as on the
 * device. The page sends the panel's state in and takes the screen, the lights and the saved tunes out. */
#include <stdint.h>
#include "dsp/axo.h"
#include "app/plat.h"
#define X_ __attribute__((visibility("default"), used))
void *memset(void *d, int c, __SIZE_TYPE__ n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
int memcmp(const void *a, const void *b, __SIZE_TYPE__ n) { const unsigned char *p = a, *q = b; for (; n--; p++, q++) if (*p != *q) return *p < *q ? -1 : 1; return 0; }
static void str_cpy(char *d, const char *s, unsigned max) { unsigned i = 0; while (s[i] && i + 1 < max) { d[i] = s[i]; i++; } d[i] = 0; }
static void fmt_int(char *b, int32_t v) { char t[12]; int n = 0; if (v < 0) { *b++ = '-'; v = -v; } do t[n++] = (char)('0' + v % 10); while ((v /= 10)); while (n) *b++ = t[--n]; *b = 0; }

/* the panel */
static uint32_t frames_, btn_, keys_, led_b, led_k, led_red, led_glow, master_ = 4096, blits;
static int32_t enc_[NE];
static uint16_t screen[240 * 240];
uint32_t plat_ms(void) { return (uint32_t)((uint64_t)frames_ * 1000u / 44100u) + 1u; }
uint32_t plat_buttons(void) { return btn_; }
uint32_t plat_keys(void) { return keys_; }
int32_t plat_enc(int r) { const int32_t v = enc_[r]; enc_[r] = 0; return v; }
uint32_t plat_master(void) { return master_; }
void plat_leds(uint32_t b, uint32_t k) { led_b = b; led_k = k; }
void plat_glow(int on) { led_glow = (uint32_t)on; }
void plat_play_red(int r) { led_red = (uint32_t)r; }
#define MQ 128u
static uint32_t mq[MQ], mq_w, mq_r, oq[MQ], oq_w, oq_r;
int plat_midi_in(uint32_t *p) { if (mq_r == mq_w) return 0; *p = mq[mq_r++ % MQ]; return 1; }
void plat_midi_out(uint32_t p) { if (oq_w - oq_r < MQ) oq[oq_w++ % MQ] = p; }
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { plat_midi_out(st >> 4 | st << 8 | d1 << 16 | d2 << 24); }
uint32_t plat_cpu_pct(void) { return 0; }
uint32_t plat_cpu_peak(void) { return 0; }
uint32_t plat_xruns(void) { return 0; }
static uint32_t dice_;
uint32_t plat_dice(void) { return dice_; }
int32_t plat_battery(void) { return 800; }
int plat_usb_power(void) { return 1; }
/* its memory: 0 the settings, 1 the panel, 2..17 the tunes; the page keeps them */
#define NST 18
static struct { uint32_t len; uint8_t b[1024]; } st_[NST];
static uint32_t st_writes;
static int ld(int o, void *d, uint32_t max) { if (!st_[o].len) return -1; memcpy(d, st_[o].b, st_[o].len < max ? st_[o].len : max); return (int)(st_[o].len < max ? st_[o].len : max); }
static int sv(int o, const void *s, uint32_t n) { if (n > sizeof st_[0].b) return -1; memcpy(st_[o].b, s, n); st_[o].len = n; st_writes |= 1u << o; return 0; }
int plat_store_load(uint32_t o, void *d, uint32_t m) { return ld((int)o, d, m); }
int plat_store_save(uint32_t o, const void *s, uint32_t n) { return sv((int)o, s, n); }
int plat_tune_load(int i, void *d, uint32_t m) { return ld(2 + i, d, m); }
int plat_tune_save(int i, const void *s, uint32_t n) { return sv(2 + i, s, n); }

static void lcd_sync(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    uint32_t r;
    for (r = 0; r < h; r++) memcpy(screen + (y + r) * 240u + x, p + r * w, w * 2u);
}
#ifndef EN_VERSION
#define EN_VERSION "WEB"
#endif
#include "gfx.c"
#include "app/ui.c"

/* its life: a splash, then a picture every 33 ms between the blocks of sound */
static int32_t blk[512];
static float ol[256], or_[256];
static uint32_t t_pic;
static int splash_f = -1;
X_ float *w_l(void) { return ol; }
X_ float *w_r(void) { return or_; }
X_ uint16_t *w_screen(void) { return screen; }
X_ uint32_t w_pics(void) { return blits; }
X_ uint32_t w_led(int i) { return i == 0 ? led_b : i == 1 ? led_k : i == 2 ? led_red : led_glow; }
X_ void w_btn(uint32_t m) { btn_ = m; }
X_ void w_keys(uint32_t m) { keys_ = m; }
X_ void w_enc(int r, int n) { if (r >= 0 && r < NE) enc_[r] += n; }
X_ void w_master(uint32_t v) { master_ = v > 4096u ? 4096u : v; }
X_ void w_midi(uint32_t st, uint32_t d1, uint32_t d2) { if (mq_w - mq_r < MQ) mq[mq_w++ % MQ] = st >> 4 | st << 8 | d1 << 16 | d2 << 24; }
X_ uint32_t w_midi_out(void) { return oq_r == oq_w ? 0 : oq[oq_r++ % MQ]; }
X_ uint8_t *w_store(int o) { return st_[o].b; }
X_ uint32_t w_store_len(int o) { return st_[o].len; }
X_ void w_store_set(int o, uint32_t n) { st_[o].len = n > sizeof st_[0].b ? 0 : n; }
X_ uint32_t w_store_dirty(void) { const uint32_t d = st_writes; st_writes = 0; return d; }
X_ void w_boot(int splash) { en_init(); ui_boot(); splash_f = splash ? 0 : UI_SPLASH_N; if (!splash) ui_init(); }
X_ void w_dice(uint32_t r) { dice_ = r; }        /* before w_boot: this power-on's luck; 0, or not called: always the same start */
X_ void w_block(void)                            /* 256 frames more */
{
    uint32_t p, i, n = 24;
    while (n-- && plat_midi_in(&p)) ax_midi_in(p >> 8 & 255u, p >> 16 & 127u, p >> 24 & 127u);
    en_render(blk, 256, master_);
    for (i = 0; i < 256u; i++) { ol[i] = (float)blk[2 * i] * (1.0f / 8388608.0f); or_[i] = (float)blk[2 * i + 1] * (1.0f / 8388608.0f); }
    frames_ += 256u;
    if (plat_ms() - t_pic >= 33u) {
        t_pic = plat_ms();
        if (splash_f < UI_SPLASH_N) { ui_splash(splash_f++); if (splash_f == UI_SPLASH_N) ui_init(); }
        else ui_frame();
        blits++;
    } else if (splash_f >= UI_SPLASH_N) ui_input_only();
}
/* for the tests */
X_ int w_deal(uint32_t dice, int w, int t, int d) { ax_dice(dice); return ax_deal(w, t, d); }
X_ int w_past(int d) { int w, n; return ax_past(d, &w, &n) ? w << 16 | n : -1; }
X_ int w_row(int i) { int s, b, a, z; if (i >= ax_rows) return -1; ax_form_row(i, &s, &b, &a, &z); return s << 8 | b; }
X_ int w_page(int p) { if (p >= 0) go(p); return cfg.wake; }
X_ uint32_t w_tune_sum(void) { const uint8_t *p = (const uint8_t *)&ax_g; uint32_t h = 7; unsigned i; for (i = 0; i < sizeof ax_g; i++) h = h * 31u + p[i]; return h; }
X_ void w_frame(void) { ui_frame(); }
X_ void w_engine(void) { en_render(blk, 256, master_); }
X_ void w_scene(void) { scene(mu.w); }
X_ void w_push(void) { push(); }
X_ int w_state(int i) { switch (i) { case 0: return ax_playing; case 1: return ax_world_now; case 2: return ax_seed_now; case 3: return ax_sec; case 4: return ui.page; case 5: return ui.two; case 6: return (int)ax_bar; case 7: return ax_audible; case 8: return ax_locks; case 9: return ui.filt; case 10: return (int)ax_mut_n; default: return i - 100 < NP && i >= 100 ? ax_get(i - 100) : -1; } }
X_ void w_part(int i)
{
    static pose_t p; int l;
    if (i == 0) pal_mix(mu.w);
    if (i == 1) { dance(&p, mu.w, 0); axolotl(&p, mu.w, 1); }
    if (i == 2) for (l = 0; l < NL; l++) critter_draw(l, 14 + 53 * l / 2, 237, 2, 1.0f, 1.0f, 1);
    if (i == 3) { text(8, 3, &FONT_C, "PSY-TRANCE", H_ACC, 15); text(8, 25, &FONT_S, "SOGGY ACCORDION", H_GREY, 14); textr(232, 3, &FONT_C, "124", H_GREY, 15); textr(232, 27, &FONT_XS, "D DORIAN", H_GREY, 9); text(8, 167, &FONT_B, "GROOVE", H_ACC, 14); textr(232, 167, &FONT_B, "12 > BREAK", H_ACC, 14); }
    if (i == 4) ribbon(8, 188, 224, 10);
    if (i == 5) dimrows(0, 100, 1);
    if (i == 6) { music(); lights(); poll(); }
}
