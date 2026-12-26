#include "effect.h"
#include "ovl_resident.h"
#include "externs.h"

/* Steps of the scene, named after the motion of the caster that they play or wait for. */
enum SeedCannonStep {
    SEED_CANNON_START = 0,
    SEED_CANNON_PLAY_B8 = 1,
    SEED_CANNON_WAIT_B8 = 2,    /* then the shot starts with motion B9 */
    SEED_CANNON_HOLDS_B9 = 3,
    SEED_CANNON_WAIT_BA = 4
};

extern u16 g_scene_state;
extern float g_scene_time_sec;

extern s32 MsTestCheckMotion(s32);

void ronso_seed_cannon_scene_task(EgoTaskCall *call)
{
    switch (g_scene_state) {
    case SEED_CANNON_START:
        g_scene_state++;
        /* fallthrough */
    case SEED_CANNON_PLAY_B8:
        MsEffectSetMotion(g_caster_id, 0xB8);
        g_scene_time_sec = 0.0f;
        g_scene_state = SEED_CANNON_WAIT_B8;
        break;
    case SEED_CANNON_WAIT_B8:
        if (MsTestCheckMotion(g_caster_id) != 0) {
            MsEffectSetMotion(g_caster_id, 0xB9);
            ronso_seed_cannon_shot_start(&g_seed_shot);
            g_scene_state = SEED_CANNON_HOLDS_B9;
        }
        break;
    case SEED_CANNON_HOLDS_B9:
        if (g_scene_time_sec >= 0.8f) {
            MsEffectSetMotion(g_caster_id, 0xBA);
            g_scene_state++;
        }
        break;
    case SEED_CANNON_WAIT_BA:
        if (MsTestCheckMotion(g_caster_id) != 0) {
            MsEffectEndMotion(g_caster_id, 0);
            ego_task_unlink(call->task);
        }
        break;
    }
    g_scene_time_sec += (1.0f / 30.0f);
}
