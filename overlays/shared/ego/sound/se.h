#ifndef FFX_EGO_SE_H
#define FFX_EGO_SE_H

#include "shared/ego/effect_scheduler.h"

/* EgoSe_init_base attaches the node before looking up its bank 6 sound. */
typedef struct EgoSeInit {
    EgoSe *obj;
    EgoNode *parent;
    EgoStdMat *frame;           /* 0x08 */
    EgoVec *pos;                /* 0x0C */
    struct Oef2Hdr *res;        /* 0x10 */
    int index;                  /* 0x14 */
} EgoSeInit;

typedef struct EgoSeStart {
    EgoSe *obj;
    int delay;
} EgoSeStart;


#endif
