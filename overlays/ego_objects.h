#ifndef FFX_EGO_OBJECTS_H
#define FFX_EGO_OBJECTS_H

#include "ego_init.h"
#include "target_group.h"
#include "scene_translation.h"
#include "model_light_fade.h"
#include "particle_tracker.h"
#include "blur_node.h"
#include "color_transition.h"
#include "effect_resource_nodes.h"

/* Calls for the less common objects of the Ego runtime, see ego_init.h. */

struct Pool;

typedef struct EgoBonePos {
    EgoVec position;
    u8 pad30[0x20];
} EgoBonePos;

typedef struct EgoShake {
    EgoNode node;
    float x, xRange;            /* 0x1C */
    float y, yRange;            /* 0x24 */
    float frames;               /* 0x2C */
    u8 flags;                   /* 0x30 */
} EgoShake;

extern void EgoBgVal_init(void *);
extern void EgoBgVal_start_fade(void *);
extern void EgoBgVal_start_fade_with_threshold(void *);
extern void EgoGrpPos_init(void *);
extern void EgoBonePos_init(void *);
extern void EgoRtPos2_init(void *);
extern void EgoThLine_init(void *);
extern void EgoThTgt_init(void *);
extern void EgoThCst_init(void *);
extern void EgoShake_start(void *);
extern void EgoFlash_init(void *);
extern void EgoFlash_start_fade_and_detach(void *);
extern void EgdBlur2_init(void *);
extern void ego_color_scalar_fade_start(void *);
extern void EgoRtPos2_visit(void *);
extern void EgoAddIVec_init(void *);
extern void EgoFlash_start_fade(void *);
extern void EgdBlur2_detach(void *);
extern void EgdBlur2_free(void *);
extern void EgoRtPos2_detach_thunk(void *);
extern void EgoRtPos2_free_thunk(void *);
extern void EgoBoneMat_detach_thunk(void *);
extern void EgoBoneMat_free_thunk(void *);
extern void EgoBonePos_detach_thunk(void *);
extern void EgoBonePos_free(void *);
extern void EgoThLine_detach(void *);
extern void EgoThLine_free(void *);
extern void EgoThTgt_detach(void *);
extern void EgoThTgt_free(void *);
extern void EgoThCst_detach(void *);
extern void EgoThCst_free(void *);

/* Light of the battle map. */
static __inline__ void ego_bg_val_init(ModelLight *light, EgoNode *parent)
{
    struct {
        ModelLight *light;
        EgoNode *parent;
    } args;
    args.light = light;
    args.parent = parent;
    EgoBgVal_init(&args);
}

/* Scales of the fog color and of the map colors that the light fades to. */
static __inline__ void ego_bg_val_set_level(ModelLight *light, float level)
{
    light->factors[0] = light->factors[1] = light->factors[2] = light->factors[3] = level;
    light->color[0] = light->color[1] = light->color[2] = level;
}

static __inline__ void ego_bg_val_start_fade(ModelLight *light, int mode, float rate)
{
    struct {
        ModelLight *light;
        int mode;
        float rate;
    } args;
    args.light = light;
    args.mode = mode;
    args.rate = rate;
    EgoBgVal_start_fade(&args);
}

static __inline__ void ego_bg_val_start_fade_with_threshold(ModelLight *light, int mode, float rate,
                                                            float endThreshold)
{
    struct {
        ModelLight *light;
        int mode;
        float rate;
        float endThreshold;
    } args;
    args.light = light;
    args.mode = mode;
    args.rate = rate;
    args.endThreshold = endThreshold;
    EgoBgVal_start_fade_with_threshold(&args);
}

/* Position that follows the center of a group. */
static __inline__ void ego_grp_pos_init(EgoVec *position, EgoNode *parent, TargetGroup *group)
{
    struct {
        EgoVec *position;
        EgoNode *parent;
        TargetGroup *group;
    } args;
    args.position = position;
    args.parent = parent;
    args.group = group;
    EgoGrpPos_init(&args);
}

/* Position of a bone of a model. */
static __inline__ void ego_bone_pos_init(EgoBonePos *position, EgoNode *parent, Chr *chr, int bone)
{
    struct {
        EgoBonePos *position;
        EgoNode *parent;
        sptr chr;               /* handle, a Chr * */
        int bone;
    } args;
    args.position = position;
    args.parent = parent;
    args.chr = (sptr)chr;
    args.bone = bone;
    EgoBonePos_init(&args);
}

/* Position of the point's own offset under a matrix. */
static __inline__ void ego_rt_pos2_init(SceneTranslation *position, EgoNode *parent, EgoStdMat *source)
{
    struct {
        SceneTranslation *position;
        EgoNode *parent;
        EgoStdMat *source;
    } args;
    args.position = position;
    args.parent = parent;
    args.source = source;
    EgoRtPos2_init(&args);
}

/* Computes the position now; objects that carry `mark` were visited already. */
static __inline__ void ego_rt_pos2_visit(SceneTranslation *position, u8 mark)
{
    struct { SceneTranslation *position; u8 done, mark; } args;
    args.position = position;
    args.mark = mark;
    EgoRtPos2_visit(&args);
}

/* `spin` is added to `rotation` every frame. */
static __inline__ void ego_add_ivec_init(EgoIVec *spin, EgoIVec *rotation)
{
    struct { EgoIVec *spin; EgoIVec *rotation; } args;
    args.spin = spin;
    args.rotation = rotation;
    EgoAddIVec_init(&args);
}

/* Position that runs along the path of a particle. */
static __inline__ void ego_th_line_init(ParticleTracker *tracker, EgoNode *parent, ParticleNode *particle)
{
    struct {
        ParticleTracker *tracker;
        EgoNode *parent;
        ParticleNode *particle;
    } args;
    args.tracker = tracker;
    args.parent = parent;
    args.particle = particle;
    EgoThLine_init(&args);
}

static __inline__ void ego_th_tgt_init(LinkedEffectNode *target, EgoNode *parent, EgoVec *position,
                                       LinkedEffectNode *link)
{
    struct {
        LinkedEffectNode *target;
        EgoNode *parent;
        EgoVec *position;
        LinkedEffectNode *link;
    } args;
    args.target = target;
    args.parent = parent;
    args.position = position;
    args.link = link;
    EgoThTgt_init(&args);
}

/* Path of particles from `origin` to `target`. */
static __inline__ void ego_th_cst_init(ParticleNode *particle, EgoNode *parent, LinkedEffectNode *target,
                                       EgoVec *origin, struct Pool *pool, ParticlePathTiming *timing,
                                       EgoBoneMat *transform)
{
    struct {
        ParticleNode *particle;
        EgoNode *parent;
        LinkedEffectNode *target;
        EgoVec *origin;
        struct Pool *pool;
        ParticlePathTiming *timing;
        EgoBoneMat *transform;
    } args;
    args.particle = particle;
    args.parent = parent;
    args.target = target;
    args.origin = origin;
    args.pool = pool;
    args.timing = timing;
    args.transform = transform;
    EgoThCst_init(&args);
}

/* Shakes the screen by a random distance between `x` and `xEnd`, `y` and `yEnd`, to random sides. */
static __inline__ void ego_shake_start(EgoShake *shake, float x, float xEnd, float y, float yEnd, float frames,
                                       int detach)
{
    struct {
        EgoShake *shake;
        float x;
        float xEnd;
        float y;
        float yEnd;
        float frames;
        int detach;
    } args;
    args.shake = shake;
    args.x = x;
    args.xEnd = xEnd;
    args.y = y;
    args.yEnd = yEnd;
    args.frames = frames;
    args.detach = detach;
    EgoShake_start(&args);
}

/* Colored flash of the whole screen. */
static __inline__ void ego_flash_init(ColorTransition *flash, EgoNode *parent)
{
    struct {
        ColorTransition *flash;
        EgoNode *parent;
    } args;
    args.flash = flash;
    args.parent = parent;
    EgoFlash_init(&args);
}

static __inline__ void ego_flash_start_fade(ColorTransition *flash, float rate, int repetitions)
{
    struct {
        ColorTransition *flash;
        float rate;
        int repetitions;
    } args;

    args.flash = flash;
    args.rate = rate;
    args.repetitions = repetitions;
    EgoFlash_start_fade(&args);
}

static __inline__ void ego_flash_start_fade_and_detach(ColorTransition *flash, float rate, int detach)
{
    struct {
        ColorTransition *flash;
        float rate;
        int detach;
    } args;
    args.flash = flash;
    args.rate = rate;
    args.detach = detach;
    EgoFlash_start_fade_and_detach(&args);
}

static __inline__ void ego_blur_init(BlurNode *blur, EgoNode *parent, EgoVec *position, EgoStdMat *transform)
{
    struct {
        BlurNode *blur;
        EgoNode *parent;
        EgoVec *position;
        EgoStdMat *transform;
    } args;
    args.blur = blur;
    args.parent = parent;
    args.position = position;
    args.transform = transform;
    EgdBlur2_init(&args);
}

static __inline__ void ego_blur_start_fade(BlurNode *blur, int mode, float colorRate, float scalarRate)
{
    struct {
        BlurNode *blur;
        int mode;
        float colorRate;
        float scalarRate;
    } args;
    args.blur = blur;
    args.mode = mode;
    args.colorRate = colorRate;
    args.scalarRate = scalarRate;
    ego_color_scalar_fade_start(&args);
}

static __inline__ void ego_blur_detach(BlurNode *blur)
{
    struct { BlurNode *blur; } args;
    args.blur = blur;
    EgdBlur2_detach(&args);
}

static __inline__ void ego_blur_free(BlurNode *blur)
{
    BlurNode *arg = blur;

    EgdBlur2_free(&arg);
}

static __inline__ void ego_rt_pos2_detach(SceneTranslation *position)
{
    SceneTranslation *arg = position;
    EgoRtPos2_detach_thunk(&arg);
}

static __inline__ void ego_rt_pos2_free(SceneTranslation *position)
{
    SceneTranslation *arg = position;
    EgoRtPos2_free_thunk(&arg);
}

static __inline__ void ego_bone_mat_detach(EgoBoneMat *mat)
{
    EgoBoneMat *arg = mat;
    EgoBoneMat_detach_thunk(&arg);
}

static __inline__ void ego_bone_mat_free(EgoBoneMat *mat)
{
    EgoBoneMat *arg = mat;
    EgoBoneMat_free_thunk(&arg);
}

static __inline__ void ego_bone_pos_detach(EgoBonePos *position)
{
    EgoBonePos *arg = position;
    EgoBonePos_detach_thunk(&arg);
}

static __inline__ void ego_bone_pos_free(EgoBonePos *position)
{
    EgoBonePos *arg = position;
    EgoBonePos_free(&arg);
}

static __inline__ void ego_th_line_detach(ParticleTracker *tracker)
{
    ParticleTracker *arg = tracker;
    EgoThLine_detach(&arg);
}

static __inline__ void ego_th_line_free(ParticleTracker *tracker)
{
    ParticleTracker *arg = tracker;
    EgoThLine_free(&arg);
}

static __inline__ void ego_th_tgt_detach(LinkedEffectNode *target)
{
    LinkedEffectNode *arg = target;
    EgoThTgt_detach(&arg);
}

static __inline__ void ego_th_tgt_free(LinkedEffectNode *target)
{
    LinkedEffectNode *arg = target;
    EgoThTgt_free(&arg);
}

static __inline__ void ego_th_cst_detach(ParticleNode *particle)
{
    ParticleNode *arg = particle;
    EgoThCst_detach(&arg);
}

static __inline__ void ego_th_cst_free(ParticleNode *particle)
{
    ParticleNode *arg = particle;
    EgoThCst_free(&arg);
}

#endif
