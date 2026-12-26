#include "looping_particle.h"
#include "p8_api.h"
#include "timed_effect.h"
#include "externs.h"

extern float g_swimsplash_paths[2][2][4];
extern Slot80 g_swimsplash_parts[];
extern int g_effect_frame;
extern TtRing g_s3_tt_scene;
extern char g_msg_s3_swimsplash_init[];

int geosgano_swimsplash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s3_swimsplash_init, g_effect_frame);
    if (part - g_swimsplash_parts == 0) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_SWIMSPLASH_0);
        part->pose.position.x = -155.0405579f;
        part->pose.position.y = -121.0739441f;
        part->pose.position.z = 146.0440063f;
        part->pose.position.w = 0.0f;
        SetPartAngles(part, 0, 0x7183, 0);
        SetPartScale(part, 0.1104919985f);
    } else {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_SWIMSPLASH_1);
        part->pose.position.x = -159.4998474f;
        part->pose.position.y = -121.0054626f;
        part->pose.position.z = 137.3176575f;
        part->pose.position.w = 0.0f;
        SetPartAngles(part, 0, 0x6A24, 0);
        SetPartScale(part, 0.1003910005f);
    }
    return 1;
}

int geosgano_swimsplash_update(Slot80 *part)
{
    float diff[4];
    float scaled[4];
    float t = (float)(g_s3_tt_scene.frame - 0x10A) / 51.0f;

    if (part - g_swimsplash_parts == 0) {
        sceVu0SubVector(diff, g_swimsplash_paths[0][1], g_swimsplash_paths[0][0]);
        sceVu0ScaleVectorXYZ(scaled, diff, t);
        sceVu0AddVector(&part->pose.position.x, g_swimsplash_paths[0][0], scaled);
    } else {
        sceVu0SubVector(diff, g_swimsplash_paths[1][1], g_swimsplash_paths[1][0]);
        sceVu0ScaleVectorXYZ(scaled, diff, t);
        sceVu0AddVector(&part->pose.position.x, g_swimsplash_paths[1][0], scaled);
    }
    return RunPart(part);
}
