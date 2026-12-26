/* Effect 09437 (Blitz Ace): the caster stands in front of the target at once, 35 units and its width away, and three
 * clouds of random size start there one after the other, after 0, 5 and 8 frames, each a little closer to the target. */
#include "common.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"

void blitz_ace_approach_target(void)
{
    BlitzAceWork *work = g_scene_work;
    float rot[4];
    float offset[4];
    P8Vec *approach = &work->approach;
    P8PObj *dust;
    float scale;

    rot[0] = 0.0f;
    rot[1] = work->yaw;
    rot[2] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = effect_target_get_width(0) + 35.0f;
    effect_target_get_pos(0, approach, 3);
    work->approach.f[1] = work->origin.f[1];
    vec3_add_rotated_offset(rot, approach, offset);
    copy_vec(&work->casterPosition, approach);

    dust = &work->particles[12];
    scale = (op_random(0.2f) + 1.0f) * 0.0125f;
    particle_mgr_start(&g_particle_mgr, dust, BLITZ_ACE_PARTICLE_DUST, scale, 0, 0, 0);
    copy_vec(&work->particles[12].trans, approach);
    dust->rot.f[1] = work->yaw;
    dust->offset.f[2] = -5.0f;

    dust = &work->particles[13];
    scale = (op_random(0.2f) + 1.0f) * 0.0125f;
    particle_mgr_start(&g_particle_mgr, dust, BLITZ_ACE_PARTICLE_DUST, scale, 5, 0, 0);
    copy_vec(&work->particles[13].trans, approach);
    dust->rot.f[1] = work->yaw;
    dust->offset.f[2] = -13.0f;
    dust->offset.f[0] = 5.0f;

    dust = &work->particles[14];
    scale = (op_random(0.2f) + 1.0f) * 0.0125f;
    particle_mgr_start(&g_particle_mgr, dust, BLITZ_ACE_PARTICLE_DUST, scale, 8, 0, 0);
    copy_vec(&work->particles[14].trans, approach);
    dust->rot.f[1] = work->yaw;
    dust->offset.f[2] = -17.0f;
    dust->offset.f[0] = -3.0f;
}
