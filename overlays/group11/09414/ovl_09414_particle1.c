#include "particle_runtime.h"
#include "p8_api.h"
extern HeapMgr g_particle_heap_mgr;
extern int g_effect_frame;
extern char g_msg_smoke_close[];
extern Slot80 g_smoke_part;

int sahagin_eaten_smoke_close(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(&g_smoke_part);
    effect_debug_log(g_msg_smoke_close,g_effect_frame);
    return 1;
}
