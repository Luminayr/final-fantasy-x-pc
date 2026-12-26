#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s3_smoke_init[];

void geosgano_escape_s3_smoke_init(Slot80 *part)
{
    effect_debug_log(g_msg_s3_smoke_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, ESCAPE_PARTICLE_SMOKE_S3);
    SetPartPosition(part, -1.0f, -40.5f, 18.0f);
    SetPartAngles(part, 0, -0xE000, 0);
    SetPartScale(part, 0.09249600023f);
}

int geosgano_escape_s3_smoke_update(Slot80 *part)
{
    pppSetMatrix(part);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(part, ESCAPE_PARTICLE_SMOKE_S3);
}
