#ifndef FFX_EGO_INIT_H
#define FFX_EGO_INIT_H

#include "ego.h"
#include "effect_character.h"
#include "p6_overlay.h"

/* Calls of the Ego runtime. Each runtime function takes one pointer to a block that holds its arguments; the helpers
 * below build that block. Every overlay links its own copy of the runtime, so the "syms" of a unit give the address of
 * each EgoX_y that it calls.
 *
 * The members have their real pointer types on purpose: the compiler may then reorder their stores, as retail does.
 * For the same reason pass a symbol directly (&g_effect_root), not through a local variable. */

/* --- tasks --- */

extern void EgoTaskTag_init(void *);
extern void EgoTask_init(void *);
extern void EgoTaskTag_push_back(void *);
extern void EgoListItm_unlink(void *);
extern void EgoTask_free(void *);

static __inline__ void ego_task_tag_init(EgoTaskTag *tag)
{
    EgoTaskTag *arg = tag;
    EgoTaskTag_init(&arg);
}

static __inline__ void ego_task_init(EgoTask *task, void (*func)(EgoTaskCall *), void *context)
{
    EgoTaskInit args;
    args.obj = task;
    args.func = func;
    args.context = context;
    EgoTask_init(&args);
}

static __inline__ void ego_task_push_back(EgoTaskTag *tag, EgoTask *task)
{
    EgoTaskArg args;
    args.task = tag;
    args.link = &task->link;
    EgoTaskTag_push_back(&args);
}

static __inline__ void ego_task_unlink(EgoTask *task)
{
    EgoTask *arg = task;
    EgoListItm_unlink(&arg);
}

static __inline__ void ego_task_free(EgoTask *task)
{
    EgoTask *arg = task;
    EgoTask_free(&arg);
}

/* --- transforms; `parent` is the node whose ring the object joins --- */

/* Matrix that follows a bone of a model. */
typedef struct EgoBoneMat {
    EgoStdMat base;             /* 0x000 */
    sptr chr;                   /* 0x150 handle, a Chr * */
    int bone;                   /* 0x154 */
} EgoBoneMat;

/* Position, rotation and scale of a battle character. */
typedef struct EgoChrPos {
    EgoVec base;
    u8 chrId;                   /* 0x30 */
    u8 b31;
    u8 pad32[14];
} EgoChrPos;

typedef struct EgoChrAng {
    EgoIVec base;
    u8 pad30[4];
    u8 chrId;                   /* 0x34 */
    u8 pad35[11];
} EgoChrAng;

typedef struct EgoChrScl {
    EgoVec base;
    float factor[4];            /* 0x30 */
    u8 chrId;                   /* 0x40 */
    u8 pad41[15];
} EgoChrScl;

extern void EgoCtrl_init(void *);
extern void EgoVec_init(void *);
extern void EgoChrPos_init(void *);
extern void EgoChrAng_init(void *);
extern void EgoChrScl_init(void *);
extern void EgoIVec_init(void *);
extern void EgoStdMat_init(void *);
extern void EgoStdMat_visit_thunk(void *);
extern void EgoBoneMat_init(void *);

/* Node that only holds others. */
static __inline__ void ego_ctrl_init(EgoNode *node, EgoNode *parent)
{
    struct { EgoNode *node; EgoNode *parent; } args;
    args.node = node;
    args.parent = parent;
    EgoCtrl_init(&args);
}

static __inline__ void ego_chr_pos_init(EgoChrPos *position, EgoNode *parent)
{
    struct { EgoChrPos *position; EgoNode *parent; } args;
    args.position = position;
    args.parent = parent;
    EgoChrPos_init(&args);
}

static __inline__ void ego_chr_ang_init(EgoChrAng *rotation, EgoNode *parent)
{
    struct { EgoChrAng *rotation; EgoNode *parent; } args;
    args.rotation = rotation;
    args.parent = parent;
    EgoChrAng_init(&args);
}

static __inline__ void ego_chr_scl_init(EgoChrScl *scale, EgoNode *parent)
{
    struct { EgoChrScl *scale; EgoNode *parent; } args;
    args.scale = scale;
    args.parent = parent;
    EgoChrScl_init(&args);
}

static __inline__ void ego_vec_init(EgoVec *vec, EgoNode *parent)
{
    struct { EgoVec *vec; EgoNode *parent; } args;
    args.vec = vec;
    args.parent = parent;
    EgoVec_init(&args);
}

static __inline__ void ego_ivec_init(EgoIVec *vec, EgoNode *parent)
{
    struct { EgoIVec *vec; EgoNode *parent; } args;
    args.vec = vec;
    args.parent = parent;
    EgoIVec_init(&args);
}

static __inline__ void ego_std_mat_init(EgoStdMat *mat, EgoNode *parent, EgoStdMat *parentMat, EgoVec *position,
                                        EgoIVec *rotation, EgoVec *scale)
{
    EgoStdMatInit args;
    args.obj = mat;
    args.ringParent = parent;
    args.parent = parentMat;
    args.n0 = position;
    args.n1 = rotation;
    args.n2 = scale;
    EgoStdMat_init(&args);
}

/* Computes the matrix now; objects that carry `mark` were visited already. */
static __inline__ void ego_std_mat_visit(EgoStdMat *mat, u8 mark)
{
    struct { EgoStdMat *mat; u8 done, mark; } args;
    args.mat = mat;
    args.mark = mark;
    EgoStdMat_visit_thunk(&args);
}

static __inline__ void ego_bone_mat_init(EgoBoneMat *mat, EgoNode *parent, EgoVec *position, EgoIVec *rotation,
                                         EgoVec *scale)
{
    struct { EgoBoneMat *mat; EgoNode *parent; EgoVec *position; EgoIVec *rotation; EgoVec *scale; } args;
    args.mat = mat;
    args.parent = parent;
    args.position = position;
    args.rotation = rotation;
    args.scale = scale;
    EgoBoneMat_init(&args);
}

/* --- end of an object: leave the ring of the parent, then free --- */

extern void EgoNode_detach(void *);
extern void EgoNode_free(void *);
extern void EgoVec_detach_thunk(void *);
extern void EgoIVec_detach_thunk(void *);
extern void EgoIVec_free_thunk(void *);
extern void EgoVec_free(void *);
extern void EgoStdMat_detach_thunk(void *);
extern void EgoStdMat_free_thunk(void *);

static __inline__ void ego_node_detach(EgoNode *node)
{
    EgoNode *arg = node;
    EgoNode_detach(&arg);
}

static __inline__ void ego_node_free(EgoNode *node)
{
    EgoNode *arg = node;
    EgoNode_free(&arg);
}

static __inline__ void ego_vec_detach(EgoVec *vec)
{
    EgoVec *arg = vec;
    EgoVec_detach_thunk(&arg);
}

static __inline__ void ego_vec_free(EgoVec *vec)
{
    EgoVec *arg = vec;
    EgoVec_free(&arg);
}

static __inline__ void ego_ivec_detach(EgoIVec *vec)
{
    EgoIVec *arg = vec;
    EgoIVec_detach_thunk(&arg);
}

static __inline__ void ego_ivec_free(EgoIVec *vec)
{
    EgoIVec *arg = vec;
    EgoIVec_free_thunk(&arg);
}

static __inline__ void ego_std_mat_detach(EgoStdMat *mat)
{
    EgoStdMat *arg = mat;
    EgoStdMat_detach_thunk(&arg);
}

static __inline__ void ego_std_mat_free(EgoStdMat *mat)
{
    EgoStdMat *arg = mat;
    EgoStdMat_free_thunk(&arg);
}

/* --- particles --- */

extern void EgoNdPart_init(void *);
extern void EgoNdPart_start_color_fade_thunk(void *);
extern void EgoNdPart_set_delay_thunk(void *);
extern void EgoNdPart_free(void *);
extern void EgoNdPart_stop_thunk(void *);

static __inline__ void ego_part_init(EgoNdPart *part, EgoNode *parent, EgoStdMat *transform, EgoPartRes *res,
                                     struct HeapMgr *heap, int index)
{
    EgoPartArg args;
    args.obj = part;
    args.parent = parent;
    args.transform = transform;
    args.res = res;
    args.heap = heap;
    args.idx = index;
    EgoNdPart_init(&args);
}

static __inline__ void ego_part_start_color_fade(EgoNdPart *part, EgoFloat4 *color, s16 duration)
{
    struct { EgoNdPart *part; EgoFloat4 *color; s16 duration; } args;
    args.part = part;
    args.color = color;
    args.duration = duration;
    EgoNdPart_start_color_fade_thunk(&args);
}

static __inline__ void ego_part_set_delay(EgoNdPart *part, int delay)
{
    EgoPartControl args;
    args.obj = part;
    args.val = delay;
    EgoNdPart_set_delay_thunk(&args);
}

static __inline__ void ego_part_free(EgoNdPart *part)
{
    EgoNdPart *arg = part;
    EgoNdPart_free(&arg);
}

static __inline__ void ego_part_stop(EgoNdPart *part)
{
    EgoNdPart *arg = part;
    EgoNdPart_stop_thunk(&arg);
}

/* --- meshes --- */

/* Mesh that is drawn under a matrix. */
typedef struct EgoOmd {
    EgoNode node;
    EgoStdMat *transform;       /* 0x1C */
    void *mesh;                 /* 0x20 */
    u8 red, green, blue, alpha; /* 0x24 0x80 = unchanged */
} EgoOmd;

extern void EgoOmd_init(void *);
extern void EgoOmd_detach(void *);
extern void EgoOmd_detach_thunk(void *);
extern void EgoOmd_free(void *);

static __inline__ void ego_omd_init(EgoOmd *omd, EgoNode *parent, EgoStdMat *transform, void *mesh)
{
    struct { EgoOmd *omd; EgoNode *parent; EgoStdMat *transform; void *mesh; } args;
    args.omd = omd;
    args.parent = parent;
    args.transform = transform;
    args.mesh = mesh;
    EgoOmd_init(&args);
}

static __inline__ void ego_omd_detach(EgoOmd *omd)
{
    EgoOmd *arg = omd;
    EgoOmd_detach(&arg);
}

static __inline__ void ego_omd_detach_thunk(EgoOmd *omd)
{
    EgoOmd *arg = omd;
    EgoOmd_detach_thunk(&arg);
}

static __inline__ void ego_omd_free(EgoOmd *omd)
{
    EgoOmd *arg = omd;
    EgoOmd_free(&arg);
}

/* --- sounds --- */

struct Oef2Hdr;
extern void EgoSe_init(void *);
extern void EgoSe_start_thunk(void *);

static __inline__ void ego_se_init(EgoSe *se, EgoNode *parent, EgoStdMat *frame, EgoVec *position, struct Oef2Hdr *res,
                                   int index)
{
    struct { EgoSe *se; EgoNode *parent; EgoStdMat *frame; EgoVec *position; struct Oef2Hdr *res; int index; } args;
    args.se = se;
    args.parent = parent;
    args.frame = frame;
    args.position = position;
    args.res = res;
    args.index = index;
    EgoSe_init(&args);
}

static __inline__ void ego_se_start(EgoSe *se, int delay)
{
    struct { EgoSe *se; int delay; } args;
    args.se = se;
    args.delay = delay;
    EgoSe_start_thunk(&args);
}

/* --- characters --- */

extern void EgoChr_init(void *);
extern void EgoChr_init_from_handle(void *);
extern void EgoChr_restore_thunk(void *);
extern void EgoChr_detach_thunk(void *);
extern void EgoChr_get_pos_thunk(void *);
extern void EgoChr_get_ground_pos_thunk(void *);
extern void EgoChr_get_btl_pos_thunk(void *);
extern void EgoChr_get_optpos17_thunk(void *);
extern void EgoChr_get_optpos17_grounded_thunk(void *);
extern void EgoChr_get_bone_pos_thunk(void *);
extern void EgoChr_get_scale_thunk(void *);
extern void EgoChr_get_clamped_width_thunk(void *);
extern void EgoChr_get_yaw16_thunk(void *);
extern void EgoChr_get_root_mtx_thunk(void *);
extern void EgoChr_get_bone_mtx(void *);
extern void EgoChr_set_hide(void *);
extern void EgoChr_set_clip(void *);
extern void EgoChr_set_org_mtx_thunk(void *);
extern void EgoChr_clear_org_mtx_thunk(void *);
extern void EgoChr_set_transparent_thunk(void *);
extern void EgoChr_set_draw_situation_thunk(void *);

/* A block of a character and the place for the result. */
typedef struct EgoChrQuery {
    EgoChr *chr;
    EgoFloat4 *out;
} EgoChrQuery;

static __inline__ void ego_chr_init(EgoChr *chr, EgoNode *parent, int id, u8 flags)
{
    struct { EgoChr *chr; EgoNode *parent; int id; u8 flags; } args;
    args.chr = chr;
    args.parent = parent;
    args.id = id;
    args.flags = flags;
    EgoChr_init(&args);
}

/* The same for a model that is allocated already. */
static __inline__ void ego_chr_init_from_handle(EgoChr *chr, EgoNode *parent, Chr *handle, u8 flags)
{
    struct { EgoChr *chr; EgoNode *parent; Chr *handle; u8 flags; } args;
    args.chr = chr;
    args.parent = parent;
    args.handle = handle;
    args.flags = flags;
    EgoChr_init_from_handle(&args);
}

static __inline__ void ego_chr_restore(EgoChr *chr)
{
    EgoChr *arg = chr;
    EgoChr_restore_thunk(&arg);
}

static __inline__ void ego_chr_detach(EgoChr *chr)
{
    EgoChr *arg = chr;
    EgoChr_detach_thunk(&arg);
}

static __inline__ void ego_chr_get_pos(EgoChr *chr, EgoFloat4 *out)
{
    EgoChrQuery args;
    args.chr = chr;
    args.out = out;
    EgoChr_get_pos_thunk(&args);
}

static __inline__ void ego_chr_get_ground_pos(EgoChr *chr, EgoFloat4 *out)
{
    EgoChrQuery args;
    args.chr = chr;
    args.out = out;
    EgoChr_get_ground_pos_thunk(&args);
}

static __inline__ void ego_chr_get_btl_pos(EgoChr *chr, EgoFloat4 *out)
{
    EgoChrQuery args;
    args.chr = chr;
    args.out = out;
    EgoChr_get_btl_pos_thunk(&args);
}

/* Position of the point that is aimed at. */
static __inline__ void ego_chr_get_optpos17(EgoChr *chr, EgoFloat4 *out)
{
    EgoChrQuery args;
    args.chr = chr;
    args.out = out;
    EgoChr_get_optpos17_thunk(&args);
}

/* Position of the point that is aimed at, or the ground below it. */
static __inline__ void ego_chr_get_optpos17_grounded(EgoChr *chr, EgoFloat4 *out, int ground)
{
    struct { EgoChr *chr; EgoFloat4 *out; int ground; } args;
    args.chr = chr;
    args.out = out;
    args.ground = ground;
    EgoChr_get_optpos17_grounded_thunk(&args);
}

static __inline__ void ego_chr_get_bone_pos(EgoChr *chr, int bone, EgoFloat4 *out)
{
    struct { EgoChr *chr; int bone; EgoFloat4 *out; } args;
    args.chr = chr;
    args.bone = bone;
    args.out = out;
    EgoChr_get_bone_pos_thunk(&args);
}

static __inline__ void ego_chr_get_scale(EgoChr *chr, EgoFloat4 *out)
{
    EgoChrQuery args;
    args.chr = chr;
    args.out = out;
    EgoChr_get_scale_thunk(&args);
}

/* Scale 1 with the width of the character, held between `min` and `max`, as the uniform factor w. */
static __inline__ void ego_chr_get_clamped_width(EgoChr *chr, EgoFloat4 *out, float min, float max)
{
    struct { EgoChr *chr; EgoFloat4 *out; float min, max; } args;
    args.chr = chr;
    args.out = out;
    args.min = min;
    args.max = max;
    EgoChr_get_clamped_width_thunk(&args);
}

static __inline__ void ego_chr_get_yaw16(EgoChr *chr, EgoInt4 *out)
{
    struct { EgoChr *chr; EgoInt4 *out; } args;
    args.chr = chr;
    args.out = out;
    EgoChr_get_yaw16_thunk(&args);
}

static __inline__ void ego_chr_get_root_mtx(EgoChr *chr, EgoFloat4 *matrix)
{
    EgoChrQuery args;
    args.chr = chr;
    args.out = matrix;
    EgoChr_get_root_mtx_thunk(&args);
}

static __inline__ void ego_chr_get_bone_mtx(EgoChr *chr, int bone, EgoFloat4 *matrix)
{
    struct { EgoChr *chr; int bone; EgoFloat4 *matrix; } args;
    args.chr = chr;
    args.bone = bone;
    args.matrix = matrix;
    EgoChr_get_bone_mtx(&args);
}

static __inline__ void ego_chr_set_hide(EgoChr *chr, int hide)
{
    struct { EgoChr *chr; int hide; } args;
    args.chr = chr;
    args.hide = hide;
    EgoChr_set_hide(&args);
}

static __inline__ void ego_chr_set_clip(EgoChr *chr, int clip)
{
    struct { EgoChr *chr; int clip; } args;
    args.chr = chr;
    args.clip = clip;
    EgoChr_set_clip(&args);
}

/* Lets the character follow a matrix. */
static __inline__ void ego_chr_set_org_mtx(EgoChr *chr, EgoStdMat *mat)
{
    struct { EgoChr *chr; EgoStdMat *mat; } args;
    args.chr = chr;
    args.mat = mat;
    EgoChr_set_org_mtx_thunk(&args);
}

static __inline__ void ego_chr_clear_org_mtx(EgoChr *chr)
{
    EgoChr *arg = chr;
    EgoChr_clear_org_mtx_thunk(&arg);
}

static __inline__ void ego_chr_set_transparent(EgoChr *chr, float level, int frames)
{
    struct { EgoChr *chr; float level; int frames; } args;
    args.chr = chr;
    args.level = level;
    args.frames = frames;
    EgoChr_set_transparent_thunk(&args);
}

static __inline__ void ego_chr_set_draw_situation(EgoChr *chr, u8 situation)
{
    struct { EgoChr *chr; u8 situation; } args;
    args.chr = chr;
    args.situation = situation;
    EgoChr_set_draw_situation_thunk(&args);
}

#endif
