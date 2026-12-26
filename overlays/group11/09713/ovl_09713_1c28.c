/* Event scene 09713 (inside Sin): a second light ("spirit 2" in its debug message) that is never seen: it is the sixth
 * entry of the timeline, and the init sets up only five. It would stay at the origin with the size g_spirit2_scale, which
 * nothing changes, and start again whenever it has ended. */
#include "looping_particle.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "externs.h"

extern float g_spirit2_scale;
extern int g_effect_frame;
extern char g_msg_s1_spirit2_init[];

int yu_yevon_s1_spirit2_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_spirit2_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, YU_YEVON_PARTICLE_SPIRIT2);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.127597004f);
    return 1;
}

int yu_yevon_s1_spirit2_update(Slot80 *part)
{
    SetPartScale(part, g_spirit2_scale);
    pppSetMatrix(part);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    return RunLoopingPart(part, YU_YEVON_PARTICLE_SPIRIT2);
}
