#include "looping_particle.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "externs.h"
extern float g_spirit_scale;
extern int g_effect_frame;
extern float g_spirit_path_pos[];
extern char g_msg_s1_spirit_init[];

int yu_yevon_s1_spirit_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_spirit_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, YU_YEVON_PARTICLE_SPIRIT);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.127597004f);
    return 1;
}

int yu_yevon_s1_spirit_update(Slot80 *part)
{
    SetPartScale(part, g_spirit_scale);
    sceVu0CopyVector(&part->pose.position.x, g_spirit_path_pos);
    pppSetMatrix(part);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    return RunLoopingPart(part, YU_YEVON_PARTICLE_SPIRIT);
}
