#include "externs.h"
#include "ffx/particle_slot.h"
/* Overlay 09487: optional callbacks and particle cleanup. */
void _pppAllFreePObject(Slot80 *);
int particle_free_pobject_done(Slot80 *part)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(part);
    return 1;
}
