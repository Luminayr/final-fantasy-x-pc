/* tu_289 0x26a9a8-0x26ac38: low; ~ppp (config/tu_map.tsv) */
/* Heap of the ppp particle system: a linked list of blocks inside a given buffer, with create, allocate, free and
 * dump. pppMain.c uses it for all particle objects. The file also has the flag that pauses all particle updates,
 * set by a field script command, and the property callback that calls a function from the slot callback table by the
 * class index of the object. */
#include "common.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/particle_light.h"

void pppSetUpdatePaused(int paused)
{
    g_pppUpdatePaused = paused;
}

void pppDumpHeap(HHead *h) {
    HBlk *b = EE_GET(HBlk *, h->first);

    do {
        printf(g_pppDumpHeapBlockFmt, b->used, b, EE_GET(HBlk *, b->next), b->prev, (int)((sptr)EE_GET(HBlk *, b->next) - (sptr)b));
        b = EE_GET(HBlk *, b->next);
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
    if (h->cur != 0) {
        b = EE_GET(HBlk *, EE_GET(HBlk *, h->cur)->next);
    } else {
        b = EE_GET(HBlk *, EE_GET(HBlk *, h->first)->next);
        h->cur = h->first;
    }
retry:
    for (;;) {
        if (b->prev == 0) {
            if (h->cur != 0) {
                b = EE_GET(HBlk *, h->last);
                h->cur = 0;
                goto retry; /* DEBT(GOTO): search once more from the end (a nested loop is 54 instructions off) */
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

void pppEmptyProg1_Step(void) {
}

void pppEmptyProg1_Con(void) {
}

void pppEmptyProg1_Des(void) {
}

void pppEmptyProg2_Step(void) {
}

void pppEmptyProg2_Con(void) {
}

void pppEmptyProg2_Des(void) {
}

void pppEmptyProg3_Step(void) {
}

void pppEmptyProg4_Step(void) {
}

void pppEmptyProg4_Con(void) {
}

void pppCallSlotCallback(ScriptWork *base, ParticleCallbackKey *ev, T6_PrEnt *ctx)
{
    DISC_WORD(ScriptSlotCallback) *tbl = g_pppSlotCallbackTable;
    ScriptSlotCallback fn;

    *SLOT_WORK(int, base, ctx, 0) = ev->argument;
    if (tbl != 0) {
        fn = EE_GET(ScriptSlotCallback, tbl[EE_GET(struct T6_PrCls *, base->cls)->callbackIndex]);
        if (fn != 0) {
            fn(base, ev->argument);
        }
    }
}
