/* SPDX-License-Identifier: GPL-3.0-only */
/* AXO-1 platform interface (DUB-1's, cut to what this app needs): everything the UI wants from the hardware.
 * The device's implementation (plat_fm1.c) wraps Felucca's HAL and panel map; the web preview's
 * (web/axo_web.c) is the same calls over a page, so the whole app runs in a browser. */
#pragma once
#include <stdint.h>

/* big zero-initialised buffers go in the .pool RAM region on the device */
#ifndef EN_POOL
#ifdef EN_HOST
#define EN_POOL
#else
#define EN_POOL __attribute__((section(".pool")))
#endif
#endif

/* panel controls, by printed label (panel.c turns these into matrix ids) */
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC,
       B_OCTDN, B_OCTUP, NB };
enum { EN_SELECT, EN_ALGO, EN_PRESET, EN_K1, EN_K2, EN_K3, EN_K4, NE };
#define NKEYS 27                       /* F3 .. G5 */

uint32_t plat_ms(void);
uint32_t plat_buttons(void);           /* held: bit B_* */
uint32_t plat_keys(void);              /* held: bit k = key k (0 = F3) */
int32_t plat_enc(int role);            /* detents since the last call, + = clockwise; EN_* */
uint32_t plat_master(void);            /* MASTER pot, 0..4096 gain Q12 */
void plat_leds(uint32_t buttons, uint32_t keys);   /* lit: bit B_*, bit key */
void plat_glow(int on);                /* the unlit buttons glow dimly (call before plat_leds) */
void plat_play_red(int red);           /* PLAY lights green; red while recording (before plat_leds) */

int plat_midi_in(uint32_t *pkt);       /* a 4-byte USB-MIDI packet: 1 = got one (from the audio ISR) */
void plat_midi_out(uint32_t pkt);

/* persistent storage: A/B sectors with a CRC, torn-write safe. A write stops the sound for a moment */
enum { OBJ_PROJ, OBJ_PANEL, OBJ_NOBJ };
int plat_store_load(uint32_t obj, void *dst, uint32_t max);          /* bytes loaded, < 0 = none / bad */
int plat_store_save(uint32_t obj, const void *src, uint32_t len);    /* 0 = ok */
int plat_tune_load(int slot, void *dst, uint32_t max);               /* a saved tune, 0..15 */
int plat_tune_save(int slot, const void *src, uint32_t len);

uint32_t plat_cpu_pct(void);
uint32_t plat_cpu_peak(void);          /* the heaviest block of the last ~2 s, % of its time */
uint32_t plat_xruns(void);
uint32_t plat_dice(void);              /* noise, another number at every power-on; 0: none, start the same way each time */
int32_t plat_battery(void);            /* the divider's reading, raw (0..1023, smoothed); -1: none */
int plat_usb_power(void);
