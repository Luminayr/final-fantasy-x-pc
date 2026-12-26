#include "looping_particle.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "externs.h"

extern float g_flash_scale;
extern int g_effect_frame;
extern char g_msg_s1_flash_init[];

int yu_yevon_s1_flash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_flash_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, YU_YEVON_PARTICLE_FLASH);
    SetPartPosition(part, -11.0f, -80.0f, -7.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.127597004f);
    return 1;
}

int yu_yevon_s1_flash_update(Slot80 *part)
{
    SetPartScale(part, g_flash_scale);
    return RunPart(part);
}
