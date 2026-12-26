/* EgoShake::visit, shakes the picture. */
#include "common.h"

#include "ovl_resident.h"
#include "types/MsgB860.h"
#include "p6_short_visit.h"

extern void MsScreenOffset(float, float);
extern void EgoNode_detach(void *);
extern void effect_clear_screen_offset(void *);

void EgoShake_visit(MsgB860 *visit)
{
    void *detachMessage;
    void *offsetMessage;
    NodeB860 *node = visit->node;

    if (node->tag == visit->tag) {
        visit->flags = 0;
    } else {
        NodeB860 *child = node->first;
        while (child != node) {
            visit->node = child;
            child = child->next;
            visit->node->klass->methods[EGO_NODE_VISIT].visitShort((EgoShortVisit *)visit);
        }
        visit->node = node;
        node->tag = visit->tag;
        visit->flags = 1;
    }

    if (visit->flags & 1) {
        node = visit->node;
        if (node->flags & 1) {
            if (node->timer-- != 0.0f) {
                float random = frnd() - 0.99f;
                int signX = 1 - (MsRnd() & 2);
                float x = (node->x + node->xRange * random) * (float)signX;
                int signY = 1 - (MsRnd() & 2);
                float y = (node->y + node->yRange * random) * (float)signY;
                float amp = node->endStrength - (node->timer / node->frames) * node->strengthRange;
                node->level = amp;
                MsScreenOffset(x * amp, y * amp);
            } else {
                node->flags &= ~1;
                if (node->flags & 2) {
                    detachMessage = node;
                    EgoNode_detach(&detachMessage);
                    offsetMessage = node;
                    effect_clear_screen_offset(&offsetMessage);
                }
            }
        } else {
            MsScreenOffset(0.0f, 0.0f);
        }
    }
}
