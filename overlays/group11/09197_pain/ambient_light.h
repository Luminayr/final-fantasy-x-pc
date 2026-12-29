#ifndef OVL_09197_BG_AMBIENT_H
#define OVL_09197_BG_AMBIENT_H

#include "shared/ego/node/node.h"

/* Background ambient color offset node (EgoBgAmb) in 09197 (Pain). */
typedef struct EgoBgAmb {
    EgoNode node;       /* 0x00 */
    u8 pad1C[4];
    float current[4];   /* 0x20 */
    float target[4];    /* 0x30 */
    float delta[4];     /* 0x40 */
    float step;         /* 0x50 */
    float progress;     /* 0x54 */
    int smooth;         /* 0x58 */
    u8 pad5C[4];
} EgoBgAmb;


#endif /* OVL_09197_BG_AMBIENT_H */
