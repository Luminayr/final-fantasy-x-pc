#include "particle_draw_setup.h"

#include "ovl_resident.h"
#include "vu0.h"
#include "p8_api.h"
extern ParticleScene9649 *g_scene_work;

void hellfire_camera_init(void)
{
    ParticleScene9649 *scene = g_scene_work;
    ParticleMeshTransform *camera;

    effect_camera_init(0);
    camera = effect_camera_get_slot(0);
    camera->active = 1;
    sceVu0UnitMatrix(camera->matrix);
    sceVu0RotMatrixY(camera->matrix, camera->matrix, scene->heading);
    MMI_COPY_VEC_A3(camera->matrix[3], scene->startPlace);
}
