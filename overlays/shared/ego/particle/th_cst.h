#ifndef FFX_EGO_TH_CST_H
#define FFX_EGO_TH_CST_H

#include "shared/ego/particle/th.h"
#include "shared/ego/node/node.h"

typedef struct {
    EgoThCst *node;
    EgoFloat4 *position;
    EgoFloat4 *direction;
} EgoThCstAddBp;

typedef struct {
    void *paths;
    EgoFloat4 *target;
    struct ParticlePathTiming *timing;
    void *pool;
    EgoFloat4 *position;
    EgoFloat4 *direction;
} ThCpUpdate;

typedef struct {
    float v[2];
} ArcDrawScale;


extern void EgoThCst_add_bp(EgoThCstAddBp *);

#endif
