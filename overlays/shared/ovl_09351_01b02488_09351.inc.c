/* Hellfire: draws the particles that are models, such as the slabs of rock. Used by 09351 and 09607; the includer
 * defines SHARED_FN, the function, MESH_SCENE, the type of the scene, and what draw_model_particles.inc needs. It
 * declares MeshModelEntry and Particle. */
#include "vu0_overlay.h"

void SHARED_FN(void)
{
    float mtx[4][4];
    float rotatedCenter[4];
    MESH_SCENE *scene;
    Particle *particle;
    s32 i;
    MeshModelEntry *entry;
    float *displacement;

    hellfire_draw_state_init();
    scene = g_scene_work;
#include "draw_model_particles.inc"
}
