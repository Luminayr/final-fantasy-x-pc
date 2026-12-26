/* Effect 09621 (Ultimate Jecht Shot): the shake of the screen (EgoShake), its start and its constructor. The start
 * gives the sizes in x and y and the strength, each with a value at the end, and the number of frames. */
#include "ego_screen_shake.h"
#include "p6_attach.h"

/* Arguments of EgoShake_start, see screen_shake_start. */
typedef struct {
    ScreenShake *shake;
    float x, xEnd, y, yEnd, strength, endStrength, frames;
    int detach;
} ScreenShakeStart;

typedef struct {
    ScreenShake *shake;
    EgoNode *parent;
} ScreenShakeInit;

extern EgoClass g_ego_shake_class; /* EgoShake */

void EgoShake_start(void *message)
{
    ScreenShakeStart *arg = message;
    ScreenShake *shake = arg->shake;

    shake->x = arg->x;
    shake->xRange = arg->xEnd - arg->x;
    shake->y = arg->y;
    shake->yRange = arg->yEnd - arg->y;
    shake->frames = arg->frames;
    shake->timer = arg->frames;
    shake->endStrength = arg->endStrength;
    shake->strengthRange = arg->endStrength - arg->strength;
    shake->flags |= 1;
    if (arg->detach) {
        shake->flags |= 2;
    }
}

void EgoShake_init(void *message)
{
    ScreenShakeInit *arg = message;
    ScreenShake *shake = arg->shake;

    EgoAttachNode(&shake->node, arg->parent, &g_ego_shake_class);
    shake->flags = 0;
    shake->level = 0.0f;
}
