#include "jecht_shot.h"
#include "ovl_resident.h"
#include "ffx/oef2.h"

extern int op_oef2_tex_clut_cue_check(s32);

/* Task of the energy: it gathers, then bursts. */
void jecht_shot_impact_burst_task(EgoTaskCall *call)
{
    ImpactBurst *burst = call->context;

again:
    switch (burst->state) {
    case JECHT_BURST_GATHER:
        burst->timer = 0xB0;
        burst->state++;
        /* fallthrough */
    case JECHT_BURST_GATHERS:
        if (burst->timer <= 0) {
            burst->state++;
        }
        break;
    case JECHT_BURST_SHRINKS:
        burst->scale.v.w *= 0.5f;
        if (burst->scale.v.w <= 1.0f) {
            burst->state = JECHT_BURST_LOAD_TEXTURES;
        }
        break;
    case JECHT_BURST_LOAD_TEXTURES:
        op_oef2_tex_clut_cue_multi(g_tex_se_oef2, 11, 20, OEF2_USER_EGO);
        burst->state++;
        /* fallthrough */
    case JECHT_BURST_START:
        if (op_oef2_tex_clut_cue_check(OEF2_USER_EGO) == 0) {
            ego_vec_init(&burst->burstScale, &g_scene_root);
            burst->burstScale.v.x = 1.0f;
            burst->burstScale.v.y = 1.0f;
            burst->burstScale.v.z = 1.0f;
            burst->burstScale.v.w = 15.75f;
            /* DEBT(CAST): the pointer is loaded as an EgoNode *, only so the order of the loads is right. */
            ego_std_mat_init(&burst->burstFrame, &g_scene_root, (EgoStdMat *)*(EgoNode **)&burst->frame.parent, burst->frame.n0, &g_root_rot,
                             &burst->burstScale);
            ego_part_init(&burst->burst, &g_effect_root, &burst->burstFrame, g_particle_cfg, &g_particle_heap_mgr, 4);
            burst->state++;
        }
        break;
    case 12:
        burst->state = JECHT_BURST_END;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case JECHT_BURST_END: {
        u32 finished = burst->glow.flags & 4;

        if (finished & burst->burst.flags) {
            ego_task_unlink(call->task);
            burst->state = JECHT_TASK_FINISHED;
        }
        break;
    }
    }
    burst->timer--;
}
