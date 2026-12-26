/* Summon of Yojimbo (09474) and Dark Yojimbo (09632): puts Yojimbo's place 20 to the left and 20 forward of the
 * origin, makes the gate smaller (0.7), and starts a flash that turns the picture black in 11 frames after a delay of
 * 150, and a blur that grows from 50 to 100 in 158 frames. */
#include "blur_track.h"
#include "color_track.h"
#include "p8_types.h"
#include "vu0.h"

/* The includer names the type of its work area in EFFECT_WORK (YojimboWork). Without it the parts that are used here
 * are placed by BASIS_OFFSET, POSITION_OFFSET and DESTINATION_OFFSET. It also defines EFFECT_STATE, the work area. */
#ifndef EFFECT_WORK
#define EFFECT_WORK Effect
typedef struct {
    u8 pad[BASIS_OFFSET];
    P8Mtx gateMatrix;
    u8 beforePosition[POSITION_OFFSET - BASIS_OFFSET - sizeof(P8Mtx)];
    float casterPosition[4];
    u8 beforeDestination[DESTINATION_OFFSET - POSITION_OFFSET - sizeof(P8Vec)];
    float gatePosition[4];
    P8Vec origin;
    ColorTrack flash;
    ColorTrack gateFlash;
    BlurTrack blur;
    u8 beforeAngle[0x8C];
    float yaw;
} Effect;
extern Effect *EFFECT_STATE;
#endif

extern void vec3_add_rotated_offset(void *, void *, void *);
extern void effect_color_flash_start(void *, int);
extern void effect_screen_blur_start(void *, int);

/* Scale all four components of a basis vector in place. */
#define SCALE_BASIS(p, factor) \
    VU0_SCALE_XYZW_VF1_INPLACE(p, factor)

void yojimbo_summon_flash_blur_start(void)
{
    float angle[4], offset[4];
    EFFECT_WORK *work = EFFECT_STATE;
    ColorTrack *flash;
    BlurTrack *blur;

    MMI_COPY_VEC_A3(work->casterPosition, &work->origin);
    angle[0] = 0.0f;
    angle[1] = work->yaw;
    angle[2] = 0.0f;
    angle[3] = 0.0f;
    offset[0] = -20.0f;
    offset[2] = -20.0f;
    offset[1] = 0.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(angle, work->casterPosition, offset);

    flash = &work->gateFlash;
    flash->end[3] = 128;
    flash->delay = 150;
    flash->blend = 68;
    flash->start[0] = flash->start[1] = flash->start[2] = flash->start[3] = 0;
    flash->end[0] = 0;
    flash->end[1] = 0;
    flash->end[2] = 0;
    flash->fix = 0;
    effect_color_flash_start(flash, 11);

    SCALE_BASIS(&work->gateMatrix.r[0], 0.7f);
    SCALE_BASIS(&work->gateMatrix.r[1], 0.7f);
    SCALE_BASIS(&work->gateMatrix.r[2], 0.7f);

    work->gatePosition[1] = work->casterPosition[1] - 10.0f;
    blur = &work->blur;
    blur->onFinish = 0;
    blur->start = 50;
    blur->end = 100;
    blur->delay = 0;
    effect_screen_blur_start(blur, 158);
}
