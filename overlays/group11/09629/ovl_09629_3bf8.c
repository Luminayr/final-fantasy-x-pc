/* Effect 09629 (Draws sword.): the task that directs the scene. It switches on eight pairs of field particles one after
 * the other, 30 frames apart, then hides the party and lets the caster play its motion with a glow over the model,
 * three pulses of the scene light and a trail of sprites that starts at bone 250. When the motion is over, the party is
 * shown again and the task ends. The scene deals no damage. */
#include "draws_sword_scene.h"
#include "ovl_resident.h"

/* Steps of the scene, in the order in which they run. */
enum DrawsSwordStep {
    DRAWS_SWORD_SETUP = 0,
    DRAWS_SWORD_START_FP_0 = 40,            /* a pair of field particles in each of these steps */
    DRAWS_SWORD_START_FP_1 = 41,
    DRAWS_SWORD_START_FP_2 = 42,
    DRAWS_SWORD_START_FP_3 = 43,
    DRAWS_SWORD_START_FP_4 = 44,
    DRAWS_SWORD_START_FP_5 = 45,
    DRAWS_SWORD_START_FP_6 = 46,
    DRAWS_SWORD_START_FP_7 = 47,
    DRAWS_SWORD_START_AURA = 48,
    DRAWS_SWORD_START_CASTER = 10,          /* hides the party (battle list 9); motion, glow and light */
    DRAWS_SWORD_START_TRAIL = 11,
    DRAWS_SWORD_WAIT_END = 12,
    DRAWS_SWORD_END = 10000                 /* when the motion has ended */
};

enum { FP_INTERVAL = 30 };                  /* frames from one pair to the next */

extern struct Oef2Hdr *g_effect_oef2;  /* resources of the effect */
extern int g_caster_id;          /* caster */
extern EgoVec g_root_pos;       /* position 0 */
extern EgoStdMat g_root_mat;    /* world */
extern EgoNode g_scene_root;      /* parent of the positions, matrices and sounds */
extern EgoNode g_effect_root;      /* parent of the particles */
extern struct HeapMgr g_particle_heap_mgr;
extern EgoPartRes *g_particle_cfg;
extern u8 g_chr_glow_mdc_buf[];

extern void draws_sword_chr_glow_start(void *work, EgoChr *caster, EgoStdMat *mat, void *buffer, int size);

void draws_sword_scene_task(EgoTaskCall *call)
{
    EgoFloat4 vector;           /* not used */
    SceneWork *work = call->context;

retry:
    switch (work->state) {
    case DRAWS_SWORD_SETUP:
        ego_chr_init(&work->caster, &g_scene_root, g_caster_id, 0);
        ego_vec_init(&work->position, &g_scene_root);
        ego_chr_get_pos(&work->caster, &work->position.v);
        work->position.v.w = 1.0f;
        ego_ivec_init(&work->angles, &g_scene_root);
        ego_chr_get_yaw16(&work->caster, &work->angles.v);
        ego_vec_init(&work->scale, &g_scene_root);
        ego_chr_get_scale(&work->caster, &work->scale.v);
        ego_std_mat_init(&work->casterMat, &g_scene_root, &g_root_mat, &work->position, &work->angles, &work->scale);

        ego_vec_init(&work->partOffset, &g_scene_root);
        work->partOffset.v.x = 0.0f;
        work->partOffset.v.y = -30.0f;
        work->partOffset.v.z = 5.0f;
        work->partOffset.v.w = 1.0f;
        ego_ivec_init(&work->partAngles, &g_scene_root);
        work->partAngles.v.x = 0;
        work->partAngles.v.y = 0;
        work->partAngles.v.z = 0;
        ego_vec_init(&work->partScale, &g_scene_root);
        work->partScale.v.x = 1.0f;
        work->partScale.v.y = 1.0f;
        work->partScale.v.z = 1.0f;
        work->partScale.v.w = 8.0f;
        ego_se_init(&work->se[0], &g_scene_root, &g_root_mat, &g_root_pos, g_effect_oef2, 0);
        work->se[0].flags |= 6;
        ego_se_start(&work->se[0], 0);
        ego_std_mat_init(&work->partMat, &g_scene_root, &work->casterMat, &work->partOffset, &work->partAngles,
                         &work->partScale);
        {
            int count;
            u8 *id = MsGetBattleList(BATTLE_LIST_MONSTERS, &count);
            int i;

            for (i = 0; i < count; i++)
                Ch_SetCalcNorm(MsGetChrHandle(*id++), 1);
        }
        work->state = DRAWS_SWORD_START_FP_0;
        goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case DRAWS_SWORD_START_FP_0:
        draws_sword_fp_enable_start(&work->fpEnable[0], 0);
        work->frames = FP_INTERVAL;
        work->state++;
        break;
    case DRAWS_SWORD_START_FP_1:
        if (work->frames <= 0) {
            draws_sword_fp_enable_start(&work->fpEnable[1], 1);
            work->frames = FP_INTERVAL;
            work->state++;
        }
        break;
    case DRAWS_SWORD_START_FP_2:
        if (work->frames <= 0) {
            draws_sword_fp_enable_start(&work->fpEnable[2], 2);
            work->frames = FP_INTERVAL;
            work->state++;
        }
        break;
    case DRAWS_SWORD_START_FP_3:
        if (work->frames <= 0) {
            draws_sword_fp_enable_start(&work->fpEnable[3], 3);
            work->frames = FP_INTERVAL;
            work->state++;
        }
        break;
    case DRAWS_SWORD_START_FP_4:
        if (work->frames <= 0) {
            draws_sword_fp_enable_start(&work->fpEnable[4], 4);
            work->frames = FP_INTERVAL;
            work->state++;
        }
        break;
    case DRAWS_SWORD_START_FP_5:
        if (work->frames <= 0) {
            draws_sword_fp_enable_start(&work->fpEnable[5], 5);
            work->frames = FP_INTERVAL;
            work->state++;
        }
        break;
    case DRAWS_SWORD_START_FP_6:
        if (work->frames <= 0) {
            draws_sword_fp_enable_start(&work->fpEnable[6], 6);
            work->frames = FP_INTERVAL;
            work->state++;
        }
        break;
    case DRAWS_SWORD_START_FP_7:
        if (work->frames <= 0) {
            draws_sword_fp_enable_start(&work->fpEnable[7], 7);
            work->frames = 50;
            work->state++;
        }
        break;
    case DRAWS_SWORD_START_AURA:
        if (work->frames <= 0) {
            draws_sword_aura_fp_start(&work->aura);
            work->frames = 70;
            work->state = DRAWS_SWORD_START_CASTER;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case DRAWS_SWORD_START_CASTER:
        if (work->frames <= 0) {
            int count;
            u8 *id;
            int i;

            draws_sword_chr_glow_start(work->glow, &work->caster, &work->casterMat, g_chr_glow_mdc_buf, 0x60000);
            draws_sword_light_pulse_start(&work->light, &work->caster, &work->casterMat);
            id = MsGetBattleList(BATTLE_LIST_PARTY, &count);
            for (i = 0; i < count; i++)
                MsSetChrVisible(*id++, 0);
            MsEffectSetMotion(g_caster_id, 218);
            work->frames = 100;
            work->state++;
        }
        /* fallthrough */
    case DRAWS_SWORD_START_TRAIL:
        if (work->frames <= 0) {
            ego_se_init(&work->se[1], &g_scene_root, &work->partMat, &g_root_pos, g_effect_oef2, 2);
            ego_se_start(&work->se[1], 0);
            ego_part_init(&work->part, &g_effect_root, &work->partMat, g_particle_cfg, &g_particle_heap_mgr, 0);
            draws_sword_blade_trail_start(&work->trail, &work->caster);
            work->frames = 120;
            work->state++;
        }
        break;
    case DRAWS_SWORD_WAIT_END:
        if (work->frames <= 0) {
            work->state = DRAWS_SWORD_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case DRAWS_SWORD_END:
        if (MsEffectCheckMotion(g_caster_id) != 0) {
            work->trail.state = TRAIL_END;
            {
                int count;
                u8 *id = MsGetBattleList(BATTLE_LIST_PARTY, &count);
                int i;

                for (i = 0; i < count; i++)
                    MsSetChrVisible(*id++, 1);
            }
            {
                int count;
                u8 *id = MsGetBattleList(BATTLE_LIST_MONSTERS, &count);
                int i;

                for (i = 0; i < count; i++)
                    Ch_SetCalcNorm(MsGetChrHandle(*id++), 0);
            }
            ego_chr_detach(&work->caster);
            ego_chr_restore(&work->caster);
            ego_task_unlink(call->task);
        }
        break;
    }

    work->frames--;
    work->totalFrames++;
}
