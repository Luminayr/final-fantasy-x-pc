#include "razzia.h"
#include "ovl_resident.h"
#include "externs.h"

void razzia_sandy_anim_task(EgoTaskCall *call)
{
    RazziaMotion *motion = call->context;
    EgoChr *character = motion->character;
    EgoFloat4 color; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */

    switch (motion->state) {
    case RAZZIA_MOTION_PLAY_B8:
        MsEffectSetMotion(character->id, 0xB8);
        motion->state++;
        break;
    case RAZZIA_MOTION_PLAY_B9:
        if (MsEffectCheckMotion(character->id) != 0) {
            MsEffectSetMotion(character->id, 0xB9);
            motion->state++;
        }
        break;
    case RAZZIA_MOTION_HOLDS_B9:
        break;
    case RAZZIA_MOTION_PLAY_BA:
        MsEffectSetMotion(character->id, 0xBA);
        motion->timer = 0x40;
        motion->state++;
        break;
    case RAZZIA_MOTION_PLAY_SOUND:
        if (motion->timer <= 0) {
            ego_vec_init(&motion->position, &g_scene_root);
            ego_chr_get_pos(motion->character, &motion->position.v);
            motion->position.v.w = 1.0f;
            ego_se_init(&motion->sound, &g_scene_root, &g_root_mat, &motion->position, g_effect_oef2, RAZZIA_SE_MOTION);
            ego_se_start(&motion->sound, 0);
            motion->state++;
        }
        break;
    case RAZZIA_MOTION_WAIT_BA:
        if (MsEffectCheckMotion(character->id) != 0) {
            MsEffectEndMotion(character->id, 0);
            ego_task_unlink(call->task);
            motion->state = RAZZIA_MOTION_FINISHED;
        }
        break;
    }

    motion->timer--;
}
