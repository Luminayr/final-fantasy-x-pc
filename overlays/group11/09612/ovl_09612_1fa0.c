#include "effect_camera.h"
#include "particle_part_scene.h"

#include "ovl_resident.h"
#include "vu0.h"
#include "p8_api.h"

extern PartScene9612 *g_scene_work;

void ifrit_summon_camera_init(void)
{
    PartScene9612 *scene = g_scene_work;
    EffectCamera *camera;

    effect_camera_init(0);
    camera = effect_camera_get_slot(0);
    camera->useTransform = 1;
    sceVu0UnitMatrix(camera);
    sceVu0RotMatrixY(camera, camera, scene->yaw);
    MMI_COPY_VEC_A3(camera->transform.m[3], scene->position);
}
