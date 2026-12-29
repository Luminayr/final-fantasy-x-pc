#ifndef FFX_JP_060_GROUP_H
#define FFX_JP_060_GROUP_H

#include "shared/ego/node/node.h"

/* In this early version the character nodes have no cached transforms. */
typedef struct {
    EgoNode node;
    int id;
    struct Chr *handle;
    u8 flags;
} EgoEarlyChr;

typedef struct {
    EgoEarlyChr *slot;
    EgoNode *parent;
    int id;
    u8 flags;
} EgoEarlyChrArg;

typedef struct {
    EgoNode node;
    EgoEarlyChr slots[8];
    int count;
    u8 *ids;
    int context;
    int sourceId;
    u8 flags;
} EgoEarlyTgts;

typedef struct {
    EgoEarlyTgts *group;
    EgoNode *parent;
    int sourceId;
    int context;
    u8 flags;
} EgoEarlyTgtsInit;


#endif
