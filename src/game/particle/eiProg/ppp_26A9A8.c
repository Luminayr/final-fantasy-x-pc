/* tu_289 0x26a9a8-0x26ac38: low; ~ppp (config/tu_map.tsv) */
#include "common.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/particle_light.h"

void pppSetUpdatePaused(int a0)
{
    g_pppUpdatePaused = a0;
}

void pppDumpHeap(R6BlkHead *h) {
    R6Blk *b = EE_GET(R6Blk *, h->first);

    do {
        func_002EF240(g_pppDumpHeapBlockFmt, b->w8, b, EE_GET(struct R6Blk *, b->next), b->w4, (int)((sptr)EE_GET(struct R6Blk *, b->next) - (sptr)b));
        b = EE_GET(struct R6Blk *, b->next);
    } while (b != 0);
}

void pppCreateHeap(HHead *h, HBlk *buf, int size)
{
    HBlk *end = (HBlk *)((char *)buf + size) - 1;


    buf->next = EE_PUT(end);
    h->first = EE_PUT(buf);
    buf->prev = 0;
    buf->used = 0;
    end->prev = EE_PUT(buf);
    h->last = EE_PUT(end);
    h->cur = 0;
    end->next = 0;
    end->used = 1;
    h->used = 0;
}

void *pppAlloc(HHead *h, int size)
{
    HBlk *b;
    HBlk *n;
    HBlk *nb;

    size = ((size + 15) & 0xFFFFFFF0) + sizeof(HBlk);
    /* DEBT(GOTO): the search loop is entered from three places (layout of the original) */
    if (h->cur == 0) {
        goto init; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
    b = EE_GET(struct HBlk *, EE_GET(HBlk *, h->cur)->next);
    goto search; /* DEBT(GOTO): preserve ee-gcc CFG */
wrap:
    b = EE_GET(HBlk *, h->last);
    h->cur = 0;
    goto search; /* DEBT(GOTO): preserve ee-gcc CFG */
init:
    b = EE_GET(struct HBlk *, EE_GET(HBlk *, h->first)->next);
    h->cur = h->first;
search:
    for (;;) {
        if (b->prev == 0) {
            if (h->cur != 0) {
                goto wrap; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
            return 0;
        }
        b = EE_GET(struct HBlk *, b->prev);
        if (b->used == 0) {
            n = EE_GET(struct HBlk *, b->next);
            if ((char *)n - (char *)b >= size) {
                h->used += size;
                nb = (HBlk *)((char *)n - size);
                if (nb != b && (u32)((char *)nb - (char *)b) >= 16) {
                    nb->prev = EE_PUT(b);
                    nb->next = EE_PUT(n);
                    n->prev = EE_PUT(nb);
                    h->cur = EE_PUT(b);
                    b->next = EE_PUT(nb);
                    b = nb;
                } else {
                    h->cur = 0;
                }
                b->used = 1;
                return b + 1;
            }
        }
    }
}

void pppFree(HHead *h, HBlk *p)
{
    HBlk *b = p - 1;
    HBlk *prev;
    HBlk *next;

    b->used = 0;
    h->used -= (char *)EE_GET(struct HBlk *, b->next) - (char *)b;
    h->cur = EE_PUT(b);
    prev = EE_GET(struct HBlk *, b->prev);
    if (prev != 0 && prev->used == 0) {
        prev->next = b->next;
        next = EE_GET(struct HBlk *, b->next);
        next->prev = EE_PUT(prev);
        b = prev;
    }
    next = EE_GET(struct HBlk *, b->next);
    if (next->used == 0) {
        b->next = next->next;
        next = EE_GET(struct HBlk *, next->next);
        next->prev = EE_PUT(b);
    }
}

void func_0026AB90(void) {
}

void func_0026AB98(void) {
}

void func_0026ABA0(void) {
}

void func_0026ABA8(void) {
}

void func_0026ABB0(void) {
}

void func_0026ABB8(void) {
}

void func_0026ABC0(void) {
}

void func_0026ABC8(void) {
}

void func_0026ABD0(void) {
}

void pppCallSlotCallback(ScriptWork *base, EvW4 *ev, T6_PrEnt *ctx)
{
    DISC_WORD(ScriptSlotCallback) *tbl = g_pppSlotCallbackTable;
    ScriptSlotCallback fn;

    *SLOT_WORK(int, base, ctx, 0) = ev->w4;
    if (tbl != 0) {
        fn = EE_GET(ScriptSlotCallback, tbl[EE_GET(struct T6_PrCls *, base->cls)->callbackIndex]);
        if (fn != 0) {
            fn(base, ev->w4);
        }
    }
}
