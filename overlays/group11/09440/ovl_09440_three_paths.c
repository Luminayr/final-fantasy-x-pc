/* Set up three curved paths from the effect origin to the battle position. */
#include "paths.h"

extern void **particle_mgr_get_shape_anim(P8PppMgr *, int);
extern void vec3_add_rotated_offset(void *, void *, void *), effect_target_get_pos(int, void *, int);
extern void animated_trail_init(void *, void *, void *);
extern PathTask *effect_task_alloc(void (*)(PathTask *));
extern void effect_task_enqueue(PathTask *);

static __inline__ void interpolate(float *out, float *start, float *end, float t)
{
    VECTOR_DELTA(out, start, end);

    OVL_SCALE_XYZ_INPLACE_V0_A1(out, t);
    addStart(out, start);
}


#define DEFINE_THREE_QUARTER(name, reg) \
static __inline__ void name(float *out, float *start, float *end) \
{ \
 \
    float factor __asm__(reg); \
    VECTOR_DELTA(out, start, end); \
    factor = 0.75f; \
    OVL_SCALE_XYZ_INPLACE(out, factor); \
    addStart(out, start); \
}


DEFINE_THREE_QUARTER(centerThreeQuarter, "$3")
DEFINE_THREE_QUARTER(sideThreeQuarter, "$5")


#define DEFINE_QUARTER(name, reg) \
static __inline__ void name(float *out, float *start, float *end, float weight) \
{ \
 \
    float factor __asm__(reg); \
    VECTOR_DELTA(out, start, end); \
    /* DEBT(FAKE): The empty template supplies factor through the constrained inputs weight. */ \
    factor = weight; \
    OVL_SCALE_XYZ_INPLACE(out, factor); \
    addStart(out, start); \
}


DEFINE_QUARTER(centerQuarter, "$5")
DEFINE_QUARTER(sideQuarter, "$2")

static __inline__ void centerMiddle(float *out, float *start, float *end, float unused)
{
    unsigned int factor;
    VECTOR_DELTA(out, start, end);
    factor = 0x3f000000;
    OVL_SCALE_XYZ_INPLACE(out, factor);
    addStart(out, start);
}

static __inline__ PathFrame *stackFrame(PathFrame *base)
{

    return base;
}


#define SIDE_PATH(sign, finish, current, qInterp, mInterp) do { \
    PathFrame *scratch = (current); \
    float dx = (sign) > 0 ? initialX : -2.0f; \
 \
    float dz = -18.0f; \
    initialRotation = (sign) > 0 ? initialRotation : scratch->rotation.f; \
    initialOffset = (sign) > 0 ? frame.offset.f : initialOffset; \
 \
     \
    frame.offset.f[0] = dx; \
    frame.offset.f[2] = dz; \
    vec3_add_rotated_offset(initialRotation, frame.point.f, initialOffset); \
    frame.point.f[1] += 1; \
    objectPosition = path->moving.trans.f; \
    copyPathPoint(objectPosition, frame.point.f); \
    copyPathPoint(*pathBase, frame.point.f); \
    copyPathPoint(spline->control[0], frame.point.f); \
    copyPathPoint(quarter, frame.point.f); \
    middle[-2][1] = work->origin[1] - 18; \
    endpoint = end; \
    effect_target_get_pos(0, end, 4); \
    frame.offset.f[0] = (sign) * 3.0f; \
    frame.offset.w[2] = 0; \
    vec3_add_rotated_offset(scratch->rotation.f, end, scratch->offset.f); \
    frame.point.w[0] = 0; \
    frame.point.w[1] = 0; \
    frame.point.w[2] = 0; \
    frame.point.f[3] = 1; \
    frame.offset.f[0] = (sign) * 20.0f; \
    frame.offset.w[2] = 0; \
    vec3_add_rotated_offset(scratch->rotation.f, frame.point.f, scratch->offset.f); \
    qInterp(quarter, spline->control[0], end, 0.25f); \
    { \
        float x = spline->control[1][0], y = spline->control[1][1], z = spline->control[1][2]; \
        spline->control[1][1] = y - 10; \
        spline->control[1][0] = x + frame.point.f[0]; \
        spline->control[1][2] = z + frame.point.f[2]; \
    } \
    mInterp(*middle, spline->control[0], end, 0.5f); \
    spline->control[2][1] -= 5; \
    spline->control[2][0] += frame.point.f[0]; \
    spline->control[2][2] += frame.point.f[2]; \
    finish(threeQuarter, spline->control[0], end); \
    spline->center = 0; \
} while (0)

void banishing_blade_three_paths_start(void)
{
    PathFrame frame;


    EffectWork *work = D_01B0A2C0;
    /* DEBT(FAKE): Keep the quarter-point address live across the dispatch. */
    int quarterIndex;
    void *shape = *particle_mgr_get_shape_anim(&D_01B0A1F8, 3);
    float angle;

    CurvedPath *path;
    PathSpline *spline;
    CurvedPath *record;

    Vec *pathBase;
    float *quarterPoint;
    Vec *middle;
    CurvedPath *middlePath;
    float *threeQuarter;
    float *end;
    int delay, i;
    float *originAddress;

    frame.rotation.w[0] = 0;
    angle = work->angle - 0.31415927f;
    if (angle > 3.1415927f)
        angle -= 6.2831855f;
    else if (angle < -3.1415927f)
        angle += 6.2831855f;

    path = work->paths;
    delay = 0;
    i = 0;
    originAddress = work->origin;
    frame.rotation.f[1] = angle;
    frame.rotation.w[2] = 0;
    frame.rotation.w[3] = 0;
    frame.offset.w[1] = 0;
    frame.offset.f[3] = 1;
    record = work->paths;

    threeQuarter = work->paths[0].spline.control[3];
    end = work->paths[0].spline.control[4];
    middlePath = work->paths;
    for (; i < 3; path++) {

        float *quarter;
        Vec *points = path->spline.control;
        float *objectPosition;
        float *endpoint;

        float initialX;

        float *initialRotation;

        float *initialOffset;
        PathTask *task;

        spline = &record->spline;
        copyPathPoint(frame.point.f, originAddress);
        particle_mgr_start(&D_01B0A1F8, &path->moving, 0, 0, 0, 0, 0.008f);
        record->moving.rot.f[1] = work->angle;
        pathBase = &path->startCopy;
        middle = &middlePath->spline.control[2];
        quarterIndex = 1;
        quarterPoint = points[quarterIndex];
        quarter = quarterPoint;
        switch (i) {
        case 0:
            frame.offset.w[0] = 0;
            frame.offset.f[2] = -20;
            vec3_add_rotated_offset(frame.rotation.f, frame.point.f, frame.offset.f);
            frame.point.f[1] += 1;
            objectPosition = path->moving.trans.f;
            copyPathPoint(objectPosition, frame.point.f);
            copyPathPoint(*pathBase, frame.point.f);
            copyPathPoint(spline->control[0], frame.point.f);
            spline->control[0][1] = work->origin[1] - 18;
            endpoint = end;
            effect_target_get_pos(0, end, 4);
            {
                float y = end[1];

                end[1] = y - 3;
            }
            centerQuarter(quarter, spline->control[0], end, 0.25f);
            spline->control[1][1] -= 30;
            centerMiddle(*middle, spline->control[0], end, 0.5f);
            spline->control[2][1] -= 10;
            centerThreeQuarter(threeQuarter, spline->control[0], end);
            {
                int flag = 1;
                spline->center = flag;
            }
            break;
        case 1:
            initialX = 2.0f;
            initialRotation = frame.rotation.f;
            initialOffset = frame.offset.f;
            SIDE_PATH(1, sideThreeQuarter, &frame, sideQuarter, interpolate);
            break;
        default:
            initialRotation = frame.rotation.f;
            initialOffset = frame.offset.f;
            SIDE_PATH(-1, centerThreeQuarter, stackFrame(&frame), centerQuarter, centerMiddle);
            break;
        }
        copyPathPoint(path->spline.endCopy[0], endpoint);
        copyPathPoint(path->spline.endCopy[1], endpoint);
        i++;
        threeQuarter = (void *)((u8 *)threeQuarter + sizeof(CurvedPath));
        end = (float *)((u8 *)end + sizeof(CurvedPath));
        middlePath++;
        animated_trail_init(path->sprite, shape, pathBase);
        record->intensity = 64;
        record->spline.delay = delay;
        record->scale = 0.5f;
        record->color[0] = record->color[1] = record->color[2] = record->color[3] = 64;
        delay += 6;
        record->spline.frames = 50;
        record->spline.mode = 2;
        task = effect_task_alloc(banishing_blade_path_task);
        record++;
        task->work = path;
        effect_task_enqueue(task);
    }
}
