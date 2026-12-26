#include "particle_step.h"
#include "ovl_09468_node.h"

extern HeapMgr *g_PppCurrentHeapMgr;

/* DEBT(FAKE): the unused result keeps the call below from becoming a jump; written out it is 7 instructions
 * off. Name guessed. */
static __inline__ int free_particles(HeapMgr *heap, Slot80 *slot)
{
    g_PppCurrentHeapMgr = heap;
    _pppAllFreePObject(slot);
    return 0;
}

void EgoWotPart_cleanup(EgoWotPartRef *args) {
    EgoWotPart *part = args->part;
    if (!(part->flags & 4)) {
        free_particles(part->heap, &part->particle);
    }
}
