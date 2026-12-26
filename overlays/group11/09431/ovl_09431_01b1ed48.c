/* Effect 09431 (Total Annihilation): a node of the Ego runtime that shakes the picture. Every frame it moves the
 * screen by a new random offset; after the last frame it puts the screen back and, with flag 2, takes itself out of
 * the tree. */
#include "p6_short_visit.h"
#include "ovl_resident.h"

typedef struct EgoShake EgoShake;

struct EgoShake {
    EgoClass *klass;            /* 0x00 */
    u32 pad04;                  /* 0x04 */
    EgoShake *next;             /* 0x08 */
    u32 pad0c;                  /* 0x0c */
    EgoShake *child;            /* 0x10 */
    u32 pad14;                  /* 0x14 */
    u8 pad18[2];                /* 0x18 */
    u8 mark;                    /* 0x1a */
    u8 pad1b;                   /* 0x1b */
    float x, xRange;            /* 0x1c */
    float y, yRange;            /* 0x24 */
    float frames;               /* 0x2c */
    u8 flags;                   /* 0x30 */
};

/* EgoShortVisit for this type. */
typedef struct EgoShakeVisit {
    EgoShake *node;             /* 0x00 */
    u8 done;                    /* 0x04 */
    u8 mark;                    /* 0x05 */
} EgoShakeVisit;

extern void EgoNode_detach(EgoShake **);
extern void effect_clear_screen_offset(EgoShake **);

void EgoShake_visit(EgoShakeVisit *visit) {
    EgoShake *shake = visit->node;
    EgoShake *child;

    if (shake->mark == visit->mark) {
        visit->done = 0;
    } else {
        child = shake->child;
        while (child != shake) {
            visit->node = child;
            child = child->next;
            visit->node->klass->methods[EGO_NODE_VISIT].visitShort((EgoShortVisit *)visit);
        }
        visit->node = shake;
        shake->mark = visit->mark;
        visit->done = 1;
    }

    if (visit->done & 1) {
        shake = visit->node;
        if (shake->flags & 1) {
            if (shake->frames-- != 0.0f) {
                float random = frnd() - 0.99f;
                float offsetX = (shake->x + shake->xRange * random) * (float)(1 - (MsRnd() & 2));
                float offsetY = (shake->y + shake->yRange * random) * (float)(1 - (MsRnd() & 2));
                MsScreenOffset(offsetX, offsetY);
            } else {
                shake->flags &= ~1;
                if (shake->flags & 2) {
                    EgoShake *detachArg;
                    EgoShake *offsetArg;
                    detachArg = shake;
                    EgoNode_detach(&detachArg);
                    offsetArg = shake;
                    effect_clear_screen_offset(&offsetArg);
                }
            }
        } else {
            MsScreenOffset(0.0f, 0.0f);
        }
    }
}
