/* Effect 09437 (Blitz Ace): loads the ball (model 0x4029) and, if there is one, a second model, and removes them at
 * the end. */
#include "common.h"

#include "ovl_resident.h"
#include "scene.h"

void blitz_ace_cleanup(void)
{
    BlitzAceWork *work = g_scene_work;
    Sg_SetPause(0);
    Ch_Dispose(effect_target_get_handle(1));
    if (work->partnerModel != -1) {
        Ch_Dispose(effect_target_get_handle(2));
    }
    effect_target_set_org_mtx(-1, 0);
}

void blitz_ace_load_extra_chrs(void)
{
    BlitzAceWork *work = g_scene_work;
    effect_chr_load_start(BLITZ_ACE_MODEL_BALL);
    if (work->partnerModel != -1) {
        effect_chr_load_start(work->partnerModel);
    }
}
