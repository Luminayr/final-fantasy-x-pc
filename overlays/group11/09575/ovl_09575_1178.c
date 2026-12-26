/* The same in 2 overlays (units.json lists them), here for 09575 (Blaster, Hyper Blaster): the end of a particle,
 * which frees its objects. */
#include "ffx/particle_slot.h"

extern struct HeapMgr *g_PppCurrentHeapMgr;
extern struct HeapMgr g_particle_heap_mgr;
void _pppAllFreePObject(Slot80 *);

int particle_free_pobject_done(Slot80 *part)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(part);
    return 1;
}
