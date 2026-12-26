/* Effect 09649 (Hellfire, short): cuts the piece of ground that will be torn out from the battle map, a square of
 * about 97 units near the caster, as a mesh of its own, and keeps its limits. */
#include "model_particle_scene.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "p8_math.h"
extern ParticleScene9649 *g_scene_work;
extern void *g_ground_slab_mesh;

void hellfire_init_ground_slab_bounds(void)
{
    float slabMtx[4][4];
    float slabInverse[4][4];
    float slabPos[4];
    float rot[4];
    float offset[4];
    float min[4];
    float max[4];
    ParticleScene9649 *scene = g_scene_work;

    offset[0] = 23.4334011f;
    offset[1] = 0.0f;
    offset[2] = -7.58119392f;
    offset[3] = 1.0f;

    rot[0] = 0.0f;
    rot[1] = wrapped_angle(scene->facing[1] - 1.2217306f);
    rot[2] = 0.0f;
    rot[3] = 0.0f;

    MMI_COPY_VEC_A3(slabPos, scene->startPlace);
    vec3_add_rotated_offset(rot, slabPos, offset);

    rot[1] = wrapped_angle(scene->facing[1] - 1.7453293f);

    sceVu0UnitMatrix(&slabMtx[0][0]);
    sceVu0RotMatrix(&slabMtx[0][0], &slabMtx[0][0], rot);

    VU0_SCALE_XYZ_VF1(slabMtx[3], slabPos, 0.1f);

    sceVu0InversMatrix(&slabInverse[0][0], &slabMtx[0][0]);

    min[0] = -4.9000001f;
    min[1] = 0.0f;
    min[2] = -4.9000001f;
    min[3] = 1.0f;
    max[0] = 4.80000019f;
    max[1] = 0.0f;
    max[2] = 4.80000019f;
    max[3] = 1.0f;
    yiRectToOMD(g_ground_slab_mesh, 0x80000, 0, 0, &slabInverse[0][0], min, max, 1);

    MMI_COPY_VEC_A3(scene->bounds.min, min);
    MMI_COPY_VEC_A3(scene->bounds.max, max);
}
