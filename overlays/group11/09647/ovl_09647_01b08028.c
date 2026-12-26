#include "ego_look_ang.h"

extern EgoClass g_ego_look_ang_class; /* EgoLookAng */

void EgoLookAng_init(EgoLookAngInit *args)
{
    EgoLookAng *look = args->obj;
    EgoNode *parent = args->parent;

    look->base.node.mark = 0xFF;
    look->base.node.last = &look->base.node;
    look->base.node.first = &look->base.node;
    look->base.node.parent = parent;
    look->base.node.b1B = 0;
    if (parent != 0) {
        look->base.node.next = parent;
        look->base.node.prev = parent->last;
        if (parent->last == parent) {
            parent->first = &look->base.node;
        } else {
            parent->last->next = &look->base.node;
        }
        parent->last = &look->base.node;
        parent->count++;
    }
    look->targetPos = args->target;
    look->angleOffset[1] = 0;
    look->angleOffset[2] = 0;
    look->originPos = args->origin;
    look->flag52 = 0;
    look->flag50 = 0;
    look->flag51 = 0;
    look->angleOffset[0] = 0;
    args->obj->base.node.klass = &g_ego_look_ang_class;
}
