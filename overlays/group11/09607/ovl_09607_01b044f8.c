#include "model_particle_scene.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern ParticleScene9607 *g_scene_work;

void dark_hellfire_ground_cam_local(float *out)
{
    float inverse[4][4];
    ParticleScene9607 *scene = g_scene_work;

    sceVu0InversMatrix(inverse, effect_camera_get_slot(0));
    sceVu0ApplyMatrix(out, inverse, scene->ground);
}
