/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1's side of an update, for tests/ota_real.mjs: the firmware's own ota.c (step 1) and the update loader's own
 * ldr_core.c (step 2), as wasm, over 1 MiB of simulated NOR flash (erase to FF, programming only clears bits). */
#include <stdint.h>
#define IMP(n) __attribute__((import_module("h"), import_name(n)))
#define EXP __attribute__((visibility("default"), used))
IMP("send") void h_send(const uint8_t *p, uint32_t n);
IMP("poll") uint32_t h_poll(uint8_t *p, uint32_t max);      /* 0 nothing; 1 the upgrade command; else a frame's length + 2 */
IMP("ms") uint32_t h_ms(void);
IMP("idle") void h_idle(void);
IMP("wrote") void h_wrote(uint32_t off, uint32_t n);        /* before each erase / program: may pull the plug (throws) */
IMP("commit") void h_commit(void);
#include "../firmware/src/ota.c"
EXP uint8_t flash[1u << 20];
EXP uint8_t ram_record[112];
static uint8_t frame[700]; static uint32_t frame_n, upgrade, ready;
void *memcpy(void *d, const void *s, unsigned long n) { uint8_t *a = d; const uint8_t *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { uint8_t *a = d; while (n--) *a++ = (uint8_t)c; return d; }
static void take(void) { uint32_t k; if (ready) return; k = h_poll(frame, sizeof frame); if (k == 1u) upgrade = 1; else if (k) { frame_n = k - 2u; ready = 1; } }
static int ota_wire_send(const uint8_t *p, uint32_t n) { h_send(p, n); return 0; }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { take(); if (!ready) return 0; *p = frame; *n = frame_n; return 1; }
static void ota_frame_done(void) { ready = 0; }
static uint32_t ota_now_ms(void) { return h_ms(); }
static void ota_idle(void) { h_idle(); }
static int in(uint32_t o, uint32_t n, uint32_t lo, uint32_t hi) { return o >= lo && o <= hi && n <= hi - o; }
static int nor_erase(uint32_t o) { h_wrote(o, 4096); memset(flash + o, 0xFF, 4096); return 0; }
static int nor_prog(uint32_t o, const uint8_t *p, uint32_t n) { uint32_t i; h_wrote(o, n); for (i = 0; i < n; i++) flash[o + i] &= p[i]; return 0; }
static int ota_erase(uint32_t o) { return in(o, 4096, OTA_AREA, OTA_AREA + OTA_AREA_LEN) && !(o & 4095u) ? nor_erase(o) : -8; }
static int ota_prog(uint32_t o, const void *p, uint32_t n) { return in(o, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN) ? nor_prog(o, p, n) : -8; }
static int ota_fread(uint32_t o, void *p, uint32_t n) { memcpy(p, flash + o, n); return 0; }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { memcpy(ram_record, parm, 112); h_commit(); }
/* the loader's hooks and window, as loader.c */
static int ldr_fread(uint32_t o, void *p, uint32_t n) { memcpy(p, flash + o, n); return 0; }
static int ldr_ok(uint32_t o, uint32_t n) { return in(o, n, 0x4000u, 0x93000u) || in(o, n, 0x93000u, 0xFC000u); }
static int ldr_erase(uint32_t o) { return ldr_ok(o, 4096) && !(o & 4095u) ? nor_erase(o) : -1; }
static int ldr_prog(uint32_t o, const void *p, uint32_t n) { return ldr_ok(o, n) && n <= 256u && (o & 255u) + n <= 256u ? nor_prog(o, p, n) : -1; }
static void ldr_record_clear(void) { memset(ram_record, 0, 112); }
static void ldr_record_set(const uint8_t *r) { memcpy(ram_record, r, 112); }
static uint32_t count_[2]; static volatile uint32_t *ldr_count(void) { return count_; }
static void ldr_progress(uint32_t a, uint32_t b) { (void)a; (void)b; h_idle(); }
#include "../firmware/loader/ldr_core.c"
EXP int rec_ok(uint32_t where) { return ldr_rec_ok(where ? flash + OTA_RES : ram_record); }
EXP void app_run(void) { ota_boot_cleanup(); for (;;) { h_idle(); if (!ready) take(); ota_service(); if (upgrade) { upgrade = 0; ota_session(); } } }
EXP void loader_run(void) { ldr_arm(); for (;;) { h_idle(); if (!ready) take(); ota_service(); if (upgrade) { upgrade = 0; if (!ldr_session()) return; } } }
