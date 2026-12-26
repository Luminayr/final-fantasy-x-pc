/* Effect 09558 (Passado): the glow where the needles come from. It stays until the scene lets it fade out, which
 * takes 20 frames. */
#include "scene.h"
#include "passado_steps.h"

void passado_muzzle_aura_task(EgoTaskCall *call)
{
    AttachedEffect *aura = call->context;
    EgoFloat4 color;

    switch (aura->state) {
    case PASSADO_AURA_HOLDS:
        break;
    case PASSADO_AURA_FADE_OUT:
        color.x = 1.0f;
        color.y = 1.0f;
        color.z = 1.0f;
        color.w = 0.0f;
        ego_part_start_color_fade(&aura->part, &color, 20);
        aura->state++;
        /* fallthrough */
    case PASSADO_AURA_FADES_OUT:
        if ((aura->part.flags & 1) == 0) {
            ego_part_free(&aura->part);
            ego_part_stop(&aura->part);
            ego_task_unlink(call->task);
            aura->state = PASSADO_DONE;
        }
        break;
    }
    aura->timer--;
}
