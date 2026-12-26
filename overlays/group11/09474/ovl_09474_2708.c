/* 09474, Yojimbo is summoned: starts the burst at the tip of Yuna's staff. */
#include "vector_ops.h"
#include "yojimbo_scene.h"

void yojimbo_summon_get_staff_tip_pos(void *out_pos);

void yojimbo_summon_staff_burst_start(void)
{
    float rot[4];
    float offset[4];
    YojimboWork *work = g_scene;
    P8PObj *burst = &work->particles[6];

    particle_mgr_start(&g_particle_mgr, burst, YOJIMBO_PARTICLE_STAFF_BURST, 0.0075f, 0, 0, 0);
    copy_vec(&burst->trans, &work->origin);
    burst->rot.f[1] = work->yaw;
    rot[0] = 0.0f;
    rot[1] = work->yaw;
    rot[2] = 0.0f;
    rot[3] = 1.0f;
    offset[0] = -6.0f;
    offset[1] = -24.0f;
    offset[2] = 0.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rot, &burst->trans, offset);
    yojimbo_summon_get_staff_tip_pos(&burst->trans);
}
