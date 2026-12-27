/* SPDX-License-Identifier: GPL-3.0-only */
/* tests/monkey.c: the whole app under random hands. monkey SEED MINUTES: buttons, keys, knobs, MIDI at random, with
 * the compiler's checks on (bounds, overflow, bad shifts); fails on a sample that is not a number or over full scale,
 * or on silence that should not be there. */
#include <stdio.h>
#include <stdlib.h>
#define memset axo_memset
#define memcpy axo_memcpy
#define memcmp axo_memcmp
#include "../web/axo_web.c"
#undef memset
static uint32_t rs;
static uint32_t r(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
int main(int argc, char **argv)
{
    const int mins = argc > 2 ? atoi(argv[2]) : 5;
    int i, k, quiet = 0, worst = 0, worlds = 0; long n = (long)mins * 60 * 44100 / 256, b; float pk = 0;
    rs = (uint32_t)atoi(argc > 1 ? argv[1] : "1") * 7919u + 1u;
    w_boot(1);
    for (b = 0; b < n; b++) {
        if (b > 300 && r() % 60u == 0u) w_btn(r() % 3u ? 1u << (r() % NB) : 0u);
        else if (r() % 25u == 0u) w_btn(0);
        if (r() % 50u == 0u) w_keys(r() % 2u ? 0u : r() & r() & r() & 0x7FFFFFFu);
        if (r() % 40u == 0u) w_enc((int)(r() % NE), (int)(r() % 9u) - 4);
        if (r() % 900u == 0u) for (k = 0; k < 8; k++) w_enc((int)(r() % NE), (int)(r() % 61u) - 30);
        if (r() % 70u == 0u) { static const uint8_t ST[8] = {0x90, 0x91, 0x93, 0x80, 0xB0, 0xF8, 0xFA, 0x81}; w_midi(ST[r() % 8u], r() % 128u, r() % 128u); }
        w_block();
        while (w_midi_out()) {}
        worlds |= 1 << ax_world_now;
        for (i = 0, k = 0; i < 256; i++) {
            const float a = ol[i], c = or_[i];
            if (!(a > -1.0f && a < 1.0f && c > -1.0f && c < 1.0f)) { printf("seed %s: bad sample %g %g at %.1f s\n", argv[1], (double)a, (double)c, (double)b * 256 / 44100); return 1; }
            if (a > pk) pk = a;
            if (a > 0.0005f || a < -0.0005f) k = 1;
        }
        quiet = k || !ax_playing ? 0 : quiet + 1;
        if (quiet > worst) worst = quiet;
    }
    printf("seed %s: %d min, peak %.3f, worlds %x, evolutions %u, tunes saved %d, longest silence while playing %.1f s\n", argv[1], mins, (double)pk, worlds, (unsigned)ax_mut_n, slot[0].has + slot[1].has + slot[2].has + slot[3].has + slot[4].has + slot[5].has + slot[6].has + slot[7].has, worst * 256 / 44100.0);
    return 0;
}
