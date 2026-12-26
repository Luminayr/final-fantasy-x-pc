#include "p6_attach.h"

/* ScreenShake of ego_screen_shake.h. */
typedef struct {
    EgoNode node;
    float x, xRange;            /* 0x1C */
    float y, yRange;            /* 0x24 */
    float timer, frames;        /* 0x2C */
    float level;                /* 0x34 */
    float endStrength, strengthRange; /* 0x38 */
    u8 flags;                   /* 0x40 bit 0: runs, bit 1: detach at the end */
} EgoShake;

typedef struct {
    EgoShake *shake;
    float x, xEnd;
    float y, yEnd;
    float strength, endStrength;
    float frames;
    int detach;
} EgoShakeStart;

extern EgoClass g_ego_shake_class; /* EgoShake */

void EgoShake_start(EgoShakeStart *args)
{
    EgoShake *shake = args->shake;

    shake->x = args->x;
    shake->xRange = args->xEnd - args->x;
    shake->y = args->y;
    shake->yRange = args->yEnd - args->y;
    shake->frames = args->frames;
    shake->timer = args->frames;
    shake->endStrength = args->endStrength;
    shake->strengthRange = args->endStrength - args->strength;
    shake->flags |= 1;
    if (args->detach != 0) {
        shake->flags |= 2;
    }
}

void EgoShake_init(EgoAttachArg *args)
{
    EgoShake *shake = (EgoShake *)args->node;

    EgoAttachNode(&shake->node, args->parent, &g_ego_shake_class);
    shake->flags = 0;
    shake->level = 0.0f;
}
