#ifndef OVL_09386_EGO_BONE_POS_H
#define OVL_09386_EGO_BONE_POS_H

#include "shared/ego/effect_scheduler.h"

struct Chr;

/* Class "EgoBonePos" (shared by 10 containers via 09386_83e8 / 09386_84c8). */
typedef struct EgoBonePosNode {
    EgoVec position;            /* 0x00 */
    EgoFloat4 offset;           /* 0x30 */
    struct Chr *chr;            /* 0x40 */
    int bone;                   /* 0x44 */
} EgoBonePosNode;

typedef struct EgoBonePosInitMsg {
    EgoBonePosNode *obj;
    EgoNode *parent;
    struct Chr *chr;
    int bone;
} EgoBonePosInitMsg;

typedef struct EgoBonePosVisitMsg {
    EgoBonePosNode *obj;
    u8 flags;
} EgoBonePosVisitMsg;


#endif /* OVL_09386_EGO_BONE_POS_H */
