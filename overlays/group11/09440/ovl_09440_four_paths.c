/* Set up four curved paths from the effect origin to the battle position. */
#include "paths.h"

extern void **particle_mgr_get_shape_anim(P8PppMgr *, int);
extern void vec3_add_rotated_offset(void *, void *, void *), effect_target_get_pos(int, void *, int);
extern void animated_trail_init(void *, void *, void *);
extern PathTask *effect_task_alloc(void (*)(PathTask *));
extern void effect_task_enqueue(PathTask *);


#define INTERPOLATE(out, start, end, weight, reg) do { \
 \
    u32 factor __asm__(reg); \
    VECTOR_DELTA(out, start, end); \
    factor = (weight); \
    OVL_SCALE_XYZ_INPLACE(out, factor); \
    addStart(out, start); \
} while (0)

#define MAKE_PATH(type, sign, narrow, qreg, mreg, treg) do { \
    float *objectPosition; \
 \
    if ((type) == 1) {  } \
    if ((type) == 2) quarter = path->spline.control[1]; \
    if ((type) == 2) { \
 \
        float scale; \
        P8PppMgr *asset; \
        scale = 0.012f; \
        asset = &D_01B0A1F8; \
        particle_mgr_start(asset, &path->moving, 2, 0, 0, 0, scale); \
    } else particle_mgr_start(&D_01B0A1F8, &path->moving, (type), 0, 0, 0, (narrow) ? 0.012f : 0.008f); \
    record->moving.rot.f[1] = work->angle; \
    if (narrow) { \
        frame.offset.w[0] = 0; \
        frame.offset.f[2] = -20; \
    } else { \
        frame.offset.f[0] = (sign) * 2.0f; \
        frame.offset.f[2] = -18; \
    } \
    vec3_add_rotated_offset(rotation, frame.point.f, offset); \
 \
     \
    frame.point.f[1] += 1; \
    objectPosition = path->moving.trans.f; \
    copyPathPoint(objectPosition, frame.point.f); \
    copyPathPoint(*pathBase, frame.point.f); \
    copyPathPoint(spline->control[0], frame.point.f); \
    if (!(narrow)) copyPathPoint(quarter, frame.point.f); \
    if (narrow) spline->control[0][1] = work->origin[1] - 18; \
    else middle[-2][1] = work->origin[1] - 18; \
    endpoint = end; \
    effect_target_get_pos(0, end, 4); \
    if (narrow) end[1] -= 3; \
    frame.offset.f[0] = (sign) * 3.0f; \
    frame.offset.w[2] = 0; \
    vec3_add_rotated_offset(rotation, end, offset); \
    frame.point.w[0] = 0; frame.point.w[1] = 0; frame.point.w[2] = 0; \
    frame.point.f[3] = 1; \
    frame.offset.f[0] = (sign) * ((narrow) ? 10.0f : 20.0f); \
    frame.offset.w[2] = 0; \
    vec3_add_rotated_offset(rotation, frame.point.f, offset); \
    INTERPOLATE(quarter, spline->control[0], end, 0x3E800000u, qreg); \
    BEND_POINT(spline->control[1], (narrow) ? 30.0f : 10.0f); \
    INTERPOLATE(*middle, spline->control[0], end, 0x3F000000u, mreg); \
    BEND_POINT(spline->control[2], (narrow) ? 10.0f : 5.0f); \
    INTERPOLATE(threeQuarter, spline->control[0], end, 0x3F400000u, treg); \
} while (0)

#define BEND_GENERAL(control, drop) do { \
    float x, y, z; \
    y = (control)[1]; \
    z = (control)[2]; \
    x = (control)[0]; \
    y -= (drop); \
    (control)[1] = y; \
    (control)[0] = x + frame.point.f[0]; \
    (control)[2] = z + frame.point.f[2]; \
} while (0)


#define BEND_TEN(control) do { \
    float x, y, z; \
    y = (control)[1]; \
    x = (control)[0]; \
 \
     \
    y -= 10.0f; \
    z = (control)[2]; \
    (control)[1] = y; \
    (control)[0] = x + frame.point.f[0]; \
    (control)[2] = z + frame.point.f[2]; \
} while (0)

#define BEND_POINT(control, drop) do { if ((drop) == 10.0f) BEND_TEN(control); else BEND_GENERAL(control, drop); } while (0)

void banishing_blade_four_paths_start(void)
{
    PathFrame frame;
    EffectWork *work = D_01B0A2C0;
    void *shape = *particle_mgr_get_shape_anim(&D_01B0A1F8, 3);
    float angle;
    CurvedPath *cursor;


    Vec *pathBase;
    PathSpline *spline;
    float *rotation;
    float *offset;

    float *quarter;
    Vec *middle;
    unsigned int middleOffset;
    float *threeQuarter;
    float *end;
    int delay, i;
    float *endpoint, *originAddress;
    CurvedPath *record;
    unsigned int recordOffset;

    frame.rotation.w[0] = 0;
    angle = work->angle - 0.31415927f;
    if (angle > 3.1415927f)
        angle -= 6.2831855f;
    else if (angle < -3.1415927f)
        angle += 6.2831855f;
    cursor = work->paths;
    delay = 0;
    i = 0;
    originAddress = work->origin;
    frame.rotation.f[1] = angle;
    frame.rotation.w[2] = 0;
    frame.rotation.w[3] = 0;
    threeQuarter = work->paths[0].spline.control[3];
    frame.offset.w[1] = 0;
    rotation = frame.rotation.f;
    end = work->paths[0].spline.control[4];
    recordOffset = (unsigned int)(uptr)&((EffectWork *)0)->paths[0];
    middleOffset = (unsigned int)(uptr)&((EffectWork *)0)->paths[0].spline.control[2];
    offset = frame.offset.f;
    frame.offset.f[3] = 1;
    for (; i < 4; cursor++) {
        CurvedPath *path;
        int dispatch;
        int mode;
        int r3;
        int currentMode;
        int expectedMode;
        PathTask *task;
        middle = (Vec *)((u8 *)work + middleOffset);
        path = cursor;
        copyPathPoint(frame.point.f, originAddress);
        record = (CurvedPath *)((u8 *)work + recordOffset);
        spline = &record->spline;
        pathBase = &path->startCopy;

        dispatch = i;

        if (dispatch != 1)
            quarter = path->spline.control[1];
        switch (dispatch) {
        case 0:


            MAKE_PATH(1, 1, 1, "$2", "$3", "$2");
            {
                r3 = 1;
                spline->mode = 0;

                spline->center = r3;
            }
            break;
        case 1:


            MAKE_PATH(2, -1, 1, "$3", "$2", "$3");
            mode = i;
            goto writeMode; /* DEBT(GOTO): preserve ee-gcc CFG */
        case 2:


            MAKE_PATH(0, 1, 0, "$2", "$3", "$2");
            {
                r3 = i;
                spline->center = 0;

                spline->mode = r3;
            }
            break;
        default:


            MAKE_PATH(0, -1, 0, "$3", "$2", "$3");
            mode = 2;
        writeMode:
            spline->center = 0;

            spline->mode = mode;
            break;
        }
        copyPathPoint(path->spline.endCopy[0], endpoint);
        expectedMode = 2;
        copyPathPoint(path->spline.endCopy[1], endpoint);
        currentMode = spline->mode;
        if (currentMode == expectedMode) {
            animated_trail_init(path->sprite, shape, pathBase);
            record->scale = 0.5f;
            record->intensity = 64;
            record->color[0] = record->color[1] = record->color[2] = record->color[3] = 64;
        }
        spline->delay = delay;
        spline->frames = 50;
        threeQuarter = (void *)((u8 *)threeQuarter + sizeof(CurvedPath));
        end = (void *)((u8 *)end + sizeof(CurvedPath));
        middleOffset += sizeof(CurvedPath);
        task = effect_task_alloc(banishing_blade_path_task);
        recordOffset += sizeof(CurvedPath);
        task->work = path;
        i++;
        effect_task_enqueue(task);
        delay += 5;
    }
}
