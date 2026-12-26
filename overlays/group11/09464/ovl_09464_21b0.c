/* Effect 09464 (Seed Cannon): starts the shot, a particle effect at bone 11 of the caster and the seed, which flies
 * turning from there to the first target. */
#include "ffx/int64.h"
#include "effect.h"
#include "ovl_resident.h"
#include "externs.h"
#include "ffx/oef2.h"

extern void ronso_seed_cannon_shot_task(EgoTaskCall *);
extern float Ch_GetJimen(void *);

extern void EgoAddIVec_init(void *);
extern void EgoTrwGdHit_init(void *);

/* Adds `add` to `vec` every frame. */
static __inline__ void ego_add_ivec_init(EgoIVec *add, EgoIVec *vec)
{
    struct { EgoIVec *add; EgoIVec *vec; } args;
    args.add = add;
    args.vec = vec;
    EgoAddIVec_init(&args);
}

/* Throws `position` at `target`; `speed` receives the speed that reaches it. */
static __inline__ void ego_trw_gd_hit_init(EgoTrwGdHit *motion, EgoVec *position, EgoFloat4 *target, float ground,
                                           float gravity, int pickLater, float minTime, float *speed)
{
    EgoTrwGdHitInit args;
    args.obj = motion;
    args.parent = position;
    args.target = target;
    args.ground = ground;
    args.gravity = gravity;
    args.pickLater = pickLater;
    args.minTime = minTime;
    args.speed = speed;
    EgoTrwGdHit_init(&args);
}

void ronso_seed_cannon_shot_start(Work09464 *work)
{
    EgoFloat4 offset; /* DEBT(PADDING): not used; the shot of 09222 places the muzzle with it, this one takes a bone */

    ego_vec_init(&work->position, &g_scene_root);
    ego_chr_get_bone_pos(&g_ego_chrs[0], 11, &work->position.v);
    work->position.v.w = 1.0f;
    ego_vec_init(&work->scale, &g_scene_root);
    work->scale.v.x = 1.0f;
    work->scale.v.y = 1.0f;
    work->scale.v.z = 1.0f;
    work->scale.v.w = 0.6f;
    ego_std_mat_init(&work->transform, &g_scene_root, &g_root_mat, &work->position, &g_caster_ang.base, &work->scale);
    ego_part_init(&work->trail, &g_effect_root, &work->transform, g_particle_cfg, &g_particle_heap_mgr, 1);
    TkSetVibrateStream(7, 0, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));

    ego_vec_init(&work->meshPosition, &g_scene_root);
    *(u_long128 *)&work->meshPosition.v = *(u_long128 *)&work->position.v;
    ego_vec_init(&work->meshScale, &g_scene_root);
    work->meshScale.v.x = 1.0f;
    work->meshScale.v.y = 1.0f;
    work->meshScale.v.z = 1.0f;
    work->meshScale.v.w = 0.0015f;
    ego_ivec_init(&work->meshRotation, &g_scene_root);
    ((s64 *)&work->meshRotation.v)[0] = 0;
    ((s64 *)&work->meshRotation.v)[1] = 0;
    ego_add_ivec_init(&work->spin, &work->meshRotation);
    work->spin.v.x = 0x2000;
    work->spin.v.y = 0x1000;
    ((s64 *)&work->spin.v)[1] = 0;
    ego_std_mat_init(&work->meshTransform, &g_scene_root, &g_root_mat, &work->meshPosition, &work->meshRotation, &work->meshScale);

    sceVu0CopyVector(&work->target, &g_target_pos.v);
    ego_trw_gd_hit_init(&work->motion, &work->meshPosition, &work->target, Ch_GetJimen(MsGetChrHandle(g_target_ids[0])), 0.63f, 0,
                        3.0f, &work->speed);
    work->motion.bounce = 0.5f;
    work->motion.friction = 0.5f;
    ego_omd_init(&work->mesh, &g_effect_root, &work->meshTransform, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, 0));

    ego_task_init(&work->task, ronso_seed_cannon_shot_task, work);
    ego_task_push_back(&g_task_tag, &work->task);
    work->phase = SEED_FLIES;

    ego_se_init(&g_shot_ses[1], &g_scene_root, &g_target_mat, &g_root_pos, g_effect_oef2, 0);
    ego_se_start(&g_shot_ses[1], 0);
    ego_se_init(&g_shot_ses[0], &g_scene_root, &work->transform, &g_root_pos, g_effect_oef2, 2);
    ego_se_start(&g_shot_ses[0], 0);
    work->elapsed = 0.0f;
}
