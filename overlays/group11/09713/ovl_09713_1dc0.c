/* Overlay 09713: the end of a particle of the scene: a line in the debug log, then its objects are freed. */
#include "common.h"
#include "ffx/particle_slot.h"
#include "externs.h"
extern char g_msg_s1_spirit2_close[];


int yu_yevon_s1_spirit2_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_spirit2_close, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(part);
    return 1;
}
