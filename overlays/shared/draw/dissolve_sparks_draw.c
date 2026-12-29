/* EE GCC 2.9, -O2 -malign-loops=2 (four-byte loop alignment). */
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/dma_channel.h"
#include "vu0.h"
#include "vu0_overlay.h"
#include "ffx/funcs.h"
#include "shared/draw/dissolve/dissolve_sparks.h"

typedef union {
    u_long128 q;
    unsigned long long d[2];
    u32 w[4];
    s16 h[8];
    u8 b[16];
} PacketWord;

/* INLINE_ASM: Load the transform matrix into VU0 and advance/transform/double-buffer
 * GIF DMA-submit all active ring particles in batches of 16.
 * Evidence (docs/ASM_POLICY.md §6 rule 2): trapping add/addi/sub (`add $12,$2,%2`,
 * `addi $3,$6,-32`, `neg $3,$3`), branch into delay slot (`beqz $4` -> `addi` in
 * `b` delay slot), `.set noreorder` delay-slot loads (`blez` -> `lh`), explicit
 * 4-nop DMA wait padding, and fixed scratch registers ($2-$6, $10-$14) carried
 * across the batch/particle loops.
 * Consumes: particle (DissolveSpark *, updated in place as pointer advances),
 *           ring (DissolveSparkRing *), work (PacketWord *, 2x2KB DMA banks), matrix (float[4][4]).
 * Produces: updated particle positions/frames in *ring and completed GIF DMA transfers. */
/* sends the n vertices behind the two tags at bank */
static inline void sendRingBank(PacketWord *bank, int n)
{
    while (DMA_GIF_CHANNEL->chcr.word & 0x100) {
    }
    bank[1].b[0] = n;
    bank[0].b[0] = n * 2 + 1;
    OVL_GIF_DMA_KICK(bank);
}

static inline void drawRingLoop(DissolveSpark *p, int count, PacketWord *work, const void *matrix)
{
    PacketWord *bank = work, *out = bank + 2;
    int n = 0, batch = 0;

    OVL_LOAD_ROWS4(16, 17, 18, 19, matrix);
    for (; count > 0; count--, p++) {
        int frame = p->velocity.frame;
        Vu0Vec v;

        if (frame >= 32) {
            continue;
        }
        v = vu0m_addv(vu0m_load(&p->position), vu0m_load(&p->velocity), 3);
        p->velocity.frame = frame + 1;
        vu0m_store(&p->position, v);
        ovl_put_rgb_alpha(out, p->position.color.word, (frame < 16 ? frame : 32 - frame) * 8);
        ovl_put_screen_point(out + 1, ovl_screen_point(vu0m_scalev(v, 1.0f / 16.0f, 3)));
        out += 2;
        if (++n == 16) {
            sendRingBank(bank, n);
            bank = work + (++batch & 1) * 128;
            out = bank + 2;
            n = 0;
        }
    }
    if (n) {
        sendRingBank(bank, n);
    }
}
#define DRAW_RING_LOOP(particle, ring, work, matrix) drawRingLoop(particle, (ring)->count, work, matrix)

void opus_dissolve_sparks_draw(DissolveSparkRing *ring, float matrix[4][4])
{
    PacketWord *work;
    PacketWord *setup;
    DissolveSpark *particle;

    work = op_spr_alloc(0x1100);
    setup = work + 256;
    setup->d[0] = 0x70000002;
    setup->d[1] = 0;
    setup[1].d[0] = 0x1000000000008001ULL;
    setup[1].d[1] = 0xEEEEEEEEULL;
    setup[2].w[0] = 0x48;
    setup[2].w[1] = 0;
    setup[2].d[1] = GS_REG_ALPHA_1;
    sceGsSyncPath(0, 0);
    sceDmaSend(g_OpDmaGif, (void *)((uptr)setup | 0x80000000));

    work[0].d[0] = 0x70000000;
    work[1].d[0] = 0x2024400000008000ULL;
    work[1].d[1] = 0x41;
    OVL_REPEAT_2(work, 0x800, 0x810);

    particle = ring->particles;
    DRAW_RING_LOOP(particle, ring, work, matrix);

    sceGsSyncPath(0, 0);
    op_spr_free(0x1100);
}
