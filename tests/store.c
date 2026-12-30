/* SPDX-License-Identifier: GPL-3.0-only
 * tests/store.c: saved tunes on a flash another firmware has used (firmware/src/storage.c, the real code, on a pretend
 * flash). Another firmware can keep its sets in the same frames in the same format; AXO-1 then finds them:
 *  1. all 16 tunes can be saved, whatever was there; 2. the other firmware's are only taken when nothing else is left,
 *  one for each frame needed; 3. AXO-1's own tunes always read back, also with the power cut at every single flash
 *  operation of a save, in every state of the flash. sh tests/run.sh store */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
enum { OBJ_PROJ, OBJ_PANEL, OBJ_NOBJ };
static uint8_t fl[1 << 20];
static long ops, cut = -1;                       /* the operation the power goes in, -1 never */
static uint32_t rnd = 1;
static uint32_t rn(void) { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return rnd; }
#include "storage.c"
#define TN 16u
#define LEN 480u
static int bad;
#define CHECK(c, ...) do { if (!(c)) { if (bad++ < 12) { printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static int area(uint32_t o, uint32_t n) { return o >= 0x97000u && o + n <= 0xDB000u; }
static int st_read(uint32_t o, void *d, uint32_t n) { memcpy(d, fl + o, n); return 0; }
static int st_erase(uint32_t o)
{
    CHECK(area(o, 4096) && !(o & 4095u), "erase outside the area: %x", o);
    if (cut >= 0 && ops >= cut) { if (ops++ == cut) { uint32_t i; for (i = 0; i < 4096; i++) if (rn() & 1u) fl[o + i] = 255; } return -1; }
    ops++; memset(fl + o, 255, 4096); return 0;
}
static int st_prog(uint32_t o, const void *s, uint32_t n)
{
    const uint8_t *b = s; uint32_t i, m = n;
    CHECK(area(o, n), "write outside the area: %x", o);
    if (cut >= 0 && ops >= cut) { if (ops++ != cut) return -1; m = rn() % n; }
    else ops++;
    for (i = 0; i < m; i++) { CHECK((fl[o + i] & b[i]) == b[i], "written over something: %x", o + i); fl[o + i] &= b[i]; }
    return m == n ? 0 : -1;
}
static void reboot(void) { memset(&fs, 0, sizeof fs); cut = -1; }
static void fill(uint8_t *b, uint32_t k, uint32_t i, uint32_t v) { uint32_t j; for (j = 0; j < LEN; j++) b[j] = (uint8_t)(j * 7u + k * 31u + i * 5u + v * 113u); }
static int save(uint32_t k, uint32_t i, uint32_t v)       /* as plat_tune_save */
{
    uint8_t b[LEN]; int r;
    fill(b, k, i, v);
    r = fs_begin(k, i, LEN, 1);
    if (!r) r = fs_put(b, LEN);
    return r ? r : fs_commit();
}
static int holds(uint32_t k, uint32_t i, uint32_t v)      /* as plat_tune_load: 1 this version */
{
    uint8_t a[LEN], b[LEN]; uint32_t len; const int f = fs_find(k, i, 0, &len);
    fill(b, k, i, v);
    return f >= 0 && len == LEN && !fs_read(f, 0, a, LEN) && !memcmp(a, b, LEN);
}
static uint32_t left(uint32_t n) { uint32_t i, c = 0; for (i = 0; i < n; i++) c += (uint32_t)holds(2, i, 1); return c; }
int main(void)
{
    uint32_t n, i, v, worst = 16;
    long cuts = 0, k;
    static uint8_t keep[sizeof fl];
    for (n = 0; n <= FS_N; n++) {                /* n sets of the other firmware's, then AXO-1 */
        uint32_t ok = 0;
        memset(fl, 255, sizeof fl); reboot();
        for (i = 0; i < n; i++) CHECK(save(2, i, 1) == 0, "setup");
        reboot();
        for (i = 0; i < TN; i++) {
            const int r = save(1, i, 1);
            const uint32_t room = FS_N - (i + 1u), want = n < room ? n : room;
            ok += r == 0;
            if (r == 0) CHECK(left(n) == want, "%u sets: %u left after %u tunes, not %u", n, left(n), i + 1, want);
        }
        if (ok < worst) worst = ok;
        CHECK(ok == TN, "%u sets there: only %u of 16 tunes can be saved", n, ok);
        for (v = 2; v < 6; v++) for (i = 0; i < TN; i++) CHECK(save(1, (i * 5u + v) % TN, v) == 0, "%u sets: saving again", n);
        reboot();
        for (i = 0; i < TN; i++) CHECK(holds(1, i, 5), "%u sets: tune %u is not the last one saved", n, i);
    }
    for (n = 0; n <= FS_N; n++) {                /* one tune saved over and over: the others' stay while there is any room */
        memset(fl, 255, sizeof fl); reboot();
        for (i = 0; i < n; i++) save(2, i, 1);
        for (v = 1; v < 60; v++) CHECK(save(1, 3, v) == 0 && holds(1, 3, v), "%u sets: one tune, time %u", n, v);
        CHECK(left(n) == (n < FS_N - 2u ? n : FS_N - 2u), "%u sets: %u left after saving one tune over and over", n, left(n));
    }
    for (n = 0; n <= FS_N; n++) {                /* the power cut at every operation of every save */
        uint32_t have[TN] = {0};
        memset(fl, 255, sizeof fl); reboot();
        for (i = 0; i < n; i++) { save(2, i, 1); if (i & 1u) save(2, i, 1); }
        for (v = 1; v < 4; v++) for (i = 0; i < TN; i++) {
            const uint32_t s = (i * 3u + v) % TN; uint32_t j;
            memcpy(keep, fl, sizeof fl);
            for (k = 0;; k++) {
                memcpy(fl, keep, sizeof fl); reboot(); ops = 0; cut = k;
                const int r = save(1, s, v), done = ops <= k;
                reboot(); cuts++;
                for (j = 0; j < TN; j++) {
                    if (j == s) CHECK((have[j] && holds(1, j, have[j]) && r) || holds(1, j, v) || (!have[j] && r), "%u sets, cut %ld: the tune being saved is lost", n, k);
                    else if (have[j]) CHECK(holds(1, j, have[j]), "%u sets, cut %ld in saving %u: tune %u lost", n, k, s, j);
                }
                if (done) { if (r == 0) have[s] = v; break; }
                CHECK(save(1, s, v) == 0 && holds(1, s, v), "%u sets, cut %ld: cannot save afterwards", n, k);
            }
        }
    }
    printf("%s: at least %u of 16 tunes saved with 0 to 17 sets of another firmware there; %ld power cuts\n", bad ? "FAIL" : "ok", worst, cuts);
    return bad != 0;
}
