/* Effect 09533 (event effect): one step and the end of a particle of Sin, "s4_sin" in the log texts. */
#include "ffx/particle_step.h"
#include "particle_runtime.h"
#include "ovl_globals.h"
#include "p8_api.h"
#include "ovl_resident.h"

extern HeapMgr g_particle_heap_mgr;
extern int g_effect_frame;
extern char g_msg_s4_sin_close[];

int ss_liki_sin_update(Slot80 *part)
{
    pppSetMatrix(part);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    return _pppRunPart(part, PARTICLE_STEP_CALLBACKS) == 0;
}

int ss_liki_sin_close(Slot80 *part)
{
    effect_debug_log(g_msg_s4_sin_close, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(part);
    return 1;
}
