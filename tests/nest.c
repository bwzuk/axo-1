/* SPDX-License-Identifier: GPL-3.0-only */
/* On the FM-1 the sound interrupts the main loop anywhere, also in the middle of writing a tune, and may write music itself
 * with the same scratch. Here it is let in thousands of times between two throws of the writer's dice. The sound must be,
 * sample for sample, that of an engine that writes nothing; and every tune that waits must be the one its number stands for.
 * tests/run.sh builds and runs it: nest.exe WORLD SECONDS */
#include <stdio.h>
#include <stdlib.h>
int memcmp(const void *, const void *, size_t);
static void nest(void);
#define AX_INTERRUPT nest()
#include "../firmware/src/dsp/axo.c"
void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }
static int writing, inside, every = 37, blocks, want, wrote;
static unsigned calls, nested;
static uint32_t sum;
static void a_block(void)
{
    static int32_t o[512];
    int i;
    if (blocks % 172 == 60) ax_mutate(0);
    if (blocks % 700 == 300) ax_reroll(blocks / 700 % NL, blocks);
    if (blocks % 900 == 500) ax_mutate(1);
    en_render(o, 256, 4096);
    for (i = 0; i < 512; i++) sum = sum * 31u + (uint32_t)o[i];
    blocks++;
}
static void nest(void)
{
    if (!writing || inside || ++calls % (unsigned)every || blocks >= want) return;
    inside = 1; nested++; every = 17 + (int)(calls * 7919u % 97u); a_block(); inside = 0;
}
static uint32_t play(int w, int secs, int fresh)
{
    uint32_t s;
    en_init(); ax_dice(4242u + (uint32_t)w); ax_mode(fresh ? AX_MIX : AX_PICKED);
    ax_world(w, 7); ax_set(P_EVOLVE, 100); ax_set(P_HOLD, 1); ax_play(1);
    blocks = 0; sum = 1; want = secs * 172;
    while (blocks < want) {
        if (fresh) {
            const int was = wr.open;
            writing = 1; ax_write(); writing = 0;
            if (was && !wr.open) {                                   /* one is ready: is it what its number stands for? */
                static genome_t g; look_t k; const uint32_t c = rg;
                grow(&g, wr.world, wr.number); look(&k, &g); rg = c;
                wrote++;
                if (memcmp(&k, &wr.best, sizeof k)) { printf("FAIL world %d: tune %d is not what its number says\n", wr.world, wr.number); exit(1); }
                ready[wr.world][0] = ready[wr.world][1] = 0;         /* and on */
            }
        }
        if (blocks < want) a_block();
    }
    s = sum;
    return s;
}
int main(int c, char **v)
{
    const int w = c > 1 ? atoi(v[1]) : 0, secs = c > 2 ? atoi(v[2]) : 120, both = c > 3;
    const uint32_t s = play(w, secs, both && v[3][0] == 'w');
    printf("%08x world %d: %d s, %u interruptions, %d new tunes\n", (unsigned)s, w, secs, nested, wrote);
    return 0;
}
