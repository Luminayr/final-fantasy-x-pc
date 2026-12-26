#ifndef OVL_TYPES_MSGB860_H
#define OVL_TYPES_MSGB860_H

#include "ego.h"

typedef struct MsgB860 MsgB860;
typedef struct NodeB860 NodeB860;

/* EgoShake of ovl_09557_4328.c */
struct NodeB860 {
    EgoClass *klass;            /* 0x00 */
    u8 pad04[0x04];
    NodeB860 *next;             /* 0x08 */
    u8 pad0C[0x04];
    NodeB860 *first;            /* 0x10 */
    u8 pad14[0x06];
    u8 tag;                     /* 0x1A */
    u8 pausable;                /* 0x1B */
    float x, xRange;            /* 0x1C */
    float y, yRange;            /* 0x24 */
    float timer, frames;        /* 0x2C */
    float level;                /* 0x34 strength of the last frame; nothing reads it */
    float endStrength, strengthRange; /* 0x38 at the end, and from the start to there */
    u8 flags;                   /* 0x40 bit 0: runs, bit 1: detach at the end */
};

struct MsgB860 {
    NodeB860 *node;
    u8 flags;
    u8 tag;
};

#endif /* OVL_TYPES_MSGB860_H */
