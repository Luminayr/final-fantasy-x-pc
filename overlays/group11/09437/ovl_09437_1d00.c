#include "common.h"

#include "ovl_resident.h"
#include "scene.h"

extern void op_et_sword_attribute_origin_on(void);

void blitz_ace_particle_task(P8Task *task)
{
    BlitzAceWork *work = g_scene_work;
    s32 done;

    if (Sg_GetPause() == 0) {
        done = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);
    } else {
        done = 0;
    }
    if (done == 1 && work->finished == 1) {
        Ch_SetHideEffect(effect_target_get_weapon_handle(-1, 0), 0);
        op_et_sword_attribute_origin_on();
        MsEffectTerminate(g_effect_id);
    }
}
