#include "ego.h"
#include "p6_overlay.h"

#include "ovl_resident.h"
#include "externs.h"
typedef struct EgoMovMat {
    EgoClass *klass;            /* 0x000 */
    struct EgoMovMat *prev;     /* 0x004 */
    struct EgoMovMat *next;     /* 0x008 */
    struct EgoMovMat *tail;     /* 0x00C */
    struct EgoMovMat *head;     /* 0x010 */
    struct EgoMovMat *parent;   /* 0x014 */
    u16 child_count;            /* 0x018 */
    u8 visit_id;                /* 0x01A */
    u8 pausable;                /* 0x01B */
    u8 pad1C[0x04];             /* 0x01C */
    float localMatrix[4][4];    /* 0x020 */
    float localRotationMatrix[4][4]; /* 0x060 */
    float worldMatrix[4][4];    /* 0x0A0 */
    float worldRotationMatrix[4][4]; /* 0x0E0 */
    float angles[3];            /* 0x120 */
    void *parentMatrix;         /* 0x12C */
    float worldScale[4];        /* 0x130 */
    struct EgoMovMat *position; /* 0x140 */
    void *scale;                /* 0x144 */
    void *rotation;             /* 0x148 */
    u8 order;                   /* 0x14C */
    u8 pad14D[3];               /* 0x14D */
    float blend;                /* 0x150 */
    struct EgoMovMat *velocity; /* 0x154 */
} EgoMovMat;

typedef struct EgoMovMatInit {
    EgoMovMat *node;
    EgoMovMat *parent;
    EgoMovMat *position;
    EgoMovMat *velocity;
} EgoMovMatInit;

extern EgoClass g_ego_mov_mat_class; /* EgoMovMat */

static inline void link_node(EgoMovMat *mat, EgoMovMat *parent)
{
    mat->visit_id = 0xFF;
    mat->head = mat;
    mat->tail = mat;
    mat->parent = parent;
    mat->pausable = 0;
    if (parent != 0) {
        mat->prev = parent;
        mat->next = parent->head;
        if (parent->head == parent) {
            parent->tail = mat;
        } else {
            parent->head->prev = mat;
        }
        parent->head = mat;
        parent->child_count++;
    }
}

void EgoMovMat_init(EgoMovMatInit *args)
{
    EgoMovMat *mat = args->node;

    link_node(mat, args->parent);
    mat->scale = &g_ego_unit_scale;
    mat->position = args->position;
    mat->velocity = args->velocity;
    mat->rotation = &g_root_rot;
    mat->parentMatrix = &g_root_mat;
    mat->order = 0;
    mat->blend = 0.0f;
    mat->worldMatrix[1][0] = 0.0f;
    mat->worldMatrix[1][2] = 0.0f;
    mat->worldMatrix[1][3] = 0.0f;
    mat->angles[2] = 0.0f;
    mat->angles[1] = 0.0f;
    mat->angles[0] = 0.0f;
    mat->worldMatrix[1][1] = 1.0f;
    sceVu0UnitMatrix(mat->localRotationMatrix);
    sceVu0CopyMatrix(mat->worldRotationMatrix, mat->localRotationMatrix);
    sceVu0CopyMatrix(mat->localMatrix, mat->localRotationMatrix);
    sceVu0CopyVector(mat->worldScale, &g_ego_unit_scale.v);
    args->node->klass = &g_ego_mov_mat_class;
}

void EgoMovMat_free(void *msg)
{
}
