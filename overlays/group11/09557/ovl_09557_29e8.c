/* Effect 09557 (Camisade): the motions of Cindy: charge (184, 185), leap (186, 187), fall (188, 189) and the way back
 * (181 to 183). During motion 182 she moves back to where she started. */
#include "camisade.h"
#include "camisade_steps.h"
#include "ovl_resident.h"

void camisade_cindy_anim_task(EgoTaskCall *call)
{
    EgoFloat4 rest;
    CasterMotion *motion = call->context;
    EgoChr *caster = motion->caster;

    switch (motion->state) {
    case CAMISADE_CASTER_MOTION_184:
        MsEffectSetMotion(caster->id, 184);
        motion->state++;
        break;
    case CAMISADE_CASTER_MOTION_185:
        if (MsEffectCheckMotion(caster->id) != 0) {
            MsEffectSetMotion(caster->id, 185);
            motion->state++;
        }
        break;
    case CAMISADE_CASTER_MOTION_185_HOLDS:
        break;
    case CAMISADE_CASTER_MOTION_186:
        MsEffectSetMotion(caster->id, 186);
        motion->state++;
        break;
    case CAMISADE_CASTER_MOTION_187:
        if (MsEffectCheckMotion(caster->id) != 0) {
            MsEffectSetMotion(caster->id, 187);
            motion->state++;
        }
        break;
    case CAMISADE_CASTER_MOTION_187_HOLDS:
        break;
    case CAMISADE_CASTER_MOTION_188:
        MsEffectSetMotion(caster->id, 188);
        motion->state++;
        break;
    case CAMISADE_CASTER_MOTION_189:
        if (MsEffectCheckMotion(caster->id) != 0) {
            MsEffectSetMotion(caster->id, 189);
            motion->state++;
        }
        break;
    case CAMISADE_CASTER_MOTION_189_HOLDS:
        break;
    case CAMISADE_CASTER_MOTION_181:
        MsEffectSetMotion(caster->id, 181);
        motion->state++;
        break;
    case CAMISADE_CASTER_MOTION_182:
        if (MsEffectCheckMotion(caster->id) != 0) {
            float frames = MsEffectSetMotion(caster->id, 182);
            motion->frames = frames;
            motion->totalFrames = frames;
            sceVu0SubVector(&motion->way, &motion->position->v, &motion->start);
            motion->state++;
        }
        break;
    case CAMISADE_CASTER_GOES_BACK:
        motion->frames -= 1.0f;
        sceVu0ScaleVector(&rest, &motion->way, motion->frames / motion->totalFrames);
        sceVu0AddVector(&motion->position->v, &motion->start, &rest);
        if (MsEffectCheckMotion(caster->id) != 0) {
            MsEffectSetMotion(caster->id, 183);
            motion->state++;
        }
        break;
    case CAMISADE_CASTER_MOTION_183_ENDS:
        if (MsEffectCheckMotion(caster->id) != 0) {
            MsEffectEndMotion(caster->id, 0);
            ego_chr_clear_org_mtx(caster);
            ego_task_unlink(call->task);
            motion->state = CAMISADE_CASTER_DONE;
        }
        break;
    }
    motion->timer--;
}
