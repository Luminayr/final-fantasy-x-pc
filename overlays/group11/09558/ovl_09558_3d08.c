/* Effect 09558 (Passado): the motions of Mindy, 184 to 187. The third one is held for 96 frames. */
#include "scene.h"
#include "passado_steps.h"
#include "ovl_resident.h"

void passado_mindy_anim_task(EgoTaskCall *call)
{
    Animation *animation = call->context;
    EgoChr *source = animation->source;

    for (;;) {
        switch (animation->state) {
        case PASSADO_CASTER_MOTION_184:
            MsEffectSetMotion(source->id, 184);
            animation->state++;
            break;
        case PASSADO_CASTER_MOTION_185:
            if (MsEffectCheckMotion(source->id) != 0) {
                MsEffectSetMotion(source->id, 185);
                animation->state++;
            }
            break;
        case PASSADO_CASTER_MOTION_186:
            MsEffectSetMotion(source->id, 186);
            animation->timer = 96;
            animation->state++;
            break;
        case PASSADO_CASTER_MOTION_186_WAITS:
            if (animation->timer <= 0) {
                animation->state = PASSADO_CASTER_MOTION_187;
                continue;
            }
            break;
        case PASSADO_CASTER_MOTION_187:
            MsEffectSetMotion(source->id, 187);
            animation->state++;
            break;
        case PASSADO_CASTER_MOTION_187_ENDS:
            if (MsEffectCheckMotion(source->id) != 0) {
                MsEffectEndMotion(source->id, 0);
                ego_task_unlink(call->task);
                animation->state = PASSADO_DONE;
            }
            break;
        }
        animation->timer--;
        break;
    }
}
