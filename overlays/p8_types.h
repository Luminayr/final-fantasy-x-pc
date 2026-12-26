#ifndef FFX_P8_TYPES_H
#define FFX_P8_TYPES_H

#include "common.h"
#include "ffx/script_slot.h"

/* Effect task node (0x1C bytes; 0x100 of them in a pool, see effect_task_pool_init). */
typedef struct P8Task P8Task;
typedef void (*P8TaskFn)(P8Task *t);
struct P8Task {
    P8Task *prev;      /* 0x00 */
    P8Task *next;      /* 0x04 */
    P8Task *top;       /* 0x08: top of this task's child stack (self when empty) */
    P8Task *link;      /* 0x0C: next entry down the child stack */
    P8TaskFn fn;       /* 0x10 */
    union {            /* 0x14: interpreted by the active callback */
        int value;
        void *work;
        s16 half[2];
    } arg;
    u8 group;          /* 0x18 */
};

/* Per-target damage record (g_target_damage is g_targets.dmg). */
typedef struct P8Dmg {
    int a;              /* 0x00 MsGetDamageInfo outputs, sums over the hits: HP damage */
    int b;              /* 0x04 the second of its values */
    int c;              /* 0x08 the third */
    int amount;         /* 0x0C MsGetDamageInfo result: the number of hits */
    int e;              /* 0x10 MsGetDamageStatus result: 1 if the target dies */
    int f;              /* 0x14 statuses that the hits set, bits of statusFlags */
    int g;              /* 0x18 the same, bits of statusFlags2 */
} P8Dmg;

/* Same layout as P7Targets. */
typedef struct P8Targets {
    int chr;            /* 0x000 effect owner */
    int count;          /* 0x004 number of targets */
    u8 *list;           /* 0x008 target chr ids */
    int mode;           /* 0x00C */
    struct Chr *handle; /* 0x010 owner handle */
    u8 ids[48];         /* 0x014 */
    sptr handles[48];   /* 0x044 indexed by chr id: Chr * (the loop over `count` loads it again after each store) */
    P8Dmg dmg[8];       /* 0x104 */
    int total;          /* 0x1E4 number of all hits, sum of dmg[].amount */
    int arg;            /* 0x1E8 */
} P8Targets;

/* Pool-backed doubly linked list (the effect_list_... functions, ovl_09053_pool.c). */
typedef struct P8Node {
    struct P8Node *prev;
    struct P8Node *next;
    void *val;
} P8Node;

typedef struct P8List {
    /* The pool updates the list ends through the same links as a node. */
    union {
        P8Node node;
        struct {
            P8Node *head;
            P8Node *tail;
            P8Node *cur;
        } iter;
    } links;
    int count;         /* 0x0C */
} P8List;

/* 16-byte vector; copied as one quadword (lq/sq) through .q. */
typedef union P8Vec {
    u_long128 q;
    float f[4];
    struct {
        float x, y, z, w;
    } v;
} P8Vec;

typedef struct P8Mtx {
    P8Vec r[4];
} P8Mtx;

typedef struct HeapCfg P8PppCfg;

/* ppp particle manager: a HeapMgr, the config and the list of the live objects. */
typedef struct P8PppMgr {
    u8 main[0x10];     /* 0x00 */
    u8 sub[0x10];      /* 0x10 */
    struct T6_LtRes *res; /* 0x20 */
    struct ShapeAnimation **tbl; /* 0x24 */
    struct T6_LtGrp *grp; /* 0x28 */
    P8PppCfg *cfg;     /* 0x2C */
    P8List list;       /* 0x30 */
} P8PppMgr;

typedef struct P8PObj P8PObj;
typedef void (*P8PObjFn)(P8PObj *o);

/* ppp part object driven by the particle_mgr_... functions. */
struct P8PObj {
    u8 pad00[0x1E];
    u16 enabled;       /* 0x1E */
    u8 pad20[0x20];
    P8Vec position;    /* 0x40 */
    int rotation[4];   /* 0x50 */
    P8Vec scale;       /* 0x60 */
    s16 channels[4];   /* 0x70 */
    u8 pad78[8];
    union {
        P8Vec mtx[4];  /* 0x80: first three rows form the explicit basis in mode 2 */
        float matrix[4][4];
    } basis;
    P8Vec rot;         /* 0xC0: euler angles */
    P8Vec trans;       /* 0xD0 */
    P8Vec offset;      /* 0xE0: transformed by the basis */
    P8Vec color;       /* 0xF0 */
    P8PObjFn on_frame; /* 0x100: called when frame == trigger */
    P8PObjFn on_tick;  /* 0x104 */
    ScriptSlotCallback *slotCallbacks;          /* 0x108 */
    PartCallback *partCallbacks;        /* 0x10C */
    void *attachment;  /* 0x110 */
    int delay;         /* 0x114 */
    int frame;         /* 0x118 */
    int trigger;       /* 0x11C */
    union {
        int chr;       /* 0x120: battle number of the target; 09392 and 09429 keep a bone here */
        int countdown; /* 09440 uses this word for the fade callback */
        int index;     /* 09475: hit triangle that the particle follows */
    } param;
    u16 flags;         /* 0x124: 0x8000 live, 0x4000 kill, 0x0001 paused */
    u8 mode;           /* 0x126: basis 0 euler zxy, 1 sceVu0RotMatrix, 2 mtx */
};

typedef struct {
    float value;
    u8 pad04[0xC];
    float value10;
    u8 pad14[0x2C];
} P8EffectTrack;

#endif
