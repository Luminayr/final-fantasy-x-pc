#include "particle_runtime.h"
#include "p8_api.h"
extern HeapMgr g_particle_heap_mgr;
extern int g_effect_frame;

extern Slot80 g_spinball_part,g_ballup_part;
extern char g_msg_s1_spinball_close[],g_msg_s2_ballup_close[];

int blitzoff_spinball_close(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(&g_spinball_part);
    effect_debug_log(g_msg_s1_spinball_close,g_effect_frame);
    return 1;
}
