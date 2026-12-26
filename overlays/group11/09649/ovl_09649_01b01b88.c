#define MESH_SCENE ParticleScene9649
#define MESH_DRAW hellfire_draw_mesh_mtx
#define MESH_FIRST_MODEL 13
#include "draw_model_particles.h"
#include "vu0_overlay.h"

void hellfire_draw_slab_particles(void)
{
    float mtx[4][4];
    float rotatedCenter[4];
    MESH_SCENE *scene = g_scene_work;
    Particle *particle;
    s32 i;
    MeshModelEntry *entry;
    float *displacement;

    hellfire_draw_state_init();
#include "draw_model_particles.inc"
}
