#include "paired_scene.h"
#include "effect_camera.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern Scene9654 *g_scene;

void zanmato_camera_init(void)
{
    Scene9654 *scene = g_scene;
    EffectCamera *camera;

    effect_camera_init(0);
    camera = effect_camera_get_slot(0);
    camera->useTransform = 1;
    sceVu0UnitMatrix(camera);
    sceVu0RotMatrixY(camera, camera, scene->scene.heading);
    MMI_COPY_VEC_A3(camera->transform.m[3], scene->scene.poses[0].position.f);
}
