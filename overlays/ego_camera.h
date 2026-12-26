#ifndef FFX_EGO_CAMERA_H
#define FFX_EGO_CAMERA_H

#include "ego_init.h"
#include "ego_cam_type.h"

/* Calls of the camera of an effect (EgoCam), see ego_cam_type.h. */

extern int EgoCam_init(void *);
extern void EgoCam_set_eye_src(void *);
extern void EgoCam_set_target_src(void *);
extern void EgoCam_set_eye_damp(void *);
extern void EgoCam_set_target_damp(void *);
extern void EgoCam_set_roll(void *);
extern void EgoCam_set_screen_offset(void *);
extern void EgoCam_start_depth_ramp(void *);
extern void EgoCam_start_depth_ramp_apply(void *);
extern void EgoCam_init_no_pause(void *);
extern void EgoCam_start_orbit(void *);
extern void EgoCam_set_target(void *);
extern void EgoCam_set_target_goal(void *);
extern void EgoCam_set_eye(void *);
extern void EgoCam_set_flag(void *);
extern void EgoCam_detach(void *);
extern void EgoCam_free(void *);

/* `depth` is the distance of the projection plane. */
static __inline__ void ego_cam_init(EgoCam *cam, EgoNode *parent, float depth)
{
    struct { EgoCam *cam; EgoNode *parent; float depth; } args;
    args.cam = cam;
    args.parent = parent;
    args.depth = depth;
    EgoCam_init(&args);
}

/* The camera looks at `source`; for the reversed names see ego_cam_type.h. */
static __inline__ void ego_cam_set_eye_src(EgoCam *cam, EgoVec *source)
{
    struct { EgoCam *cam; EgoVec *source; } args;
    args.cam = cam;
    args.source = source;
    EgoCam_set_eye_src(&args);
}

/* The camera stands at `source`. */
static __inline__ void ego_cam_set_target_src(EgoCam *cam, EgoVec *source)
{
    struct { EgoCam *cam; EgoVec *source; } args;
    args.cam = cam;
    args.source = source;
    EgoCam_set_target_src(&args);
}

static __inline__ void ego_cam_set_eye_damp(EgoCam *cam, float damp)
{
    struct { EgoCam *cam; float damp; } args;
    args.cam = cam;
    args.damp = damp;
    EgoCam_set_eye_damp(&args);
}

static __inline__ void ego_cam_set_target_damp(EgoCam *cam, float damp)
{
    struct { EgoCam *cam; float damp; } args;
    args.cam = cam;
    args.damp = damp;
    EgoCam_set_target_damp(&args);
}

/* `angle`: 0x10000 = full turn. */
static __inline__ void ego_cam_set_roll(EgoCam *cam, int angle)
{
    struct { EgoCam *cam; int angle; } args;
    args.cam = cam;
    args.angle = angle;
    EgoCam_set_roll(&args);
}

static __inline__ void ego_cam_set_screen_offset(EgoCam *cam, EgoFloat4 *offset)
{
    struct { EgoCam *cam; EgoFloat4 *offset; } args;
    args.cam = cam;
    args.offset = offset;
    EgoCam_set_screen_offset(&args);
}

static __inline__ void ego_cam_start_depth_ramp(EgoCam *cam, float depth, float rate, u32 mode)
{
    struct { EgoCam *cam; float depth, rate; u32 mode; } args;
    args.cam = cam;
    args.depth = depth;
    args.rate = rate;
    args.mode = mode;
    EgoCam_start_depth_ramp(&args);
}

/* Version that also sets the depth at once. */
static __inline__ void ego_cam_start_depth_ramp_apply(EgoCam *cam, float depth, float rate, u32 mode)
{
    struct { EgoCam *cam; float depth, rate; u32 mode; } args;
    args.cam = cam;
    args.depth = depth;
    args.rate = rate;
    args.mode = mode;
    EgoCam_start_depth_ramp_apply(&args);
}

/* Without the call that pauses the battle's own special camera, which EgoCam_init makes. */
static __inline__ void ego_cam_init_no_pause(EgoCam *cam, EgoNode *parent, float depth)
{
    struct { EgoCam *cam; EgoNode *parent; float depth; } args;
    args.cam = cam;
    args.parent = parent;
    args.depth = depth;
    EgoCam_init_no_pause(&args);
}

static __inline__ void ego_cam_set_target(EgoCam *cam, EgoFloat4 *position)
{
    struct { EgoCam *cam; EgoFloat4 *position; } args;
    args.cam = cam;
    args.position = position;
    EgoCam_set_target(&args);
}

static __inline__ void ego_cam_set_target_goal(EgoCam *cam, EgoFloat4 *position)
{
    struct { EgoCam *cam; EgoFloat4 *position; } args;
    args.cam = cam;
    args.position = position;
    EgoCam_set_target_goal(&args);
}

static __inline__ void ego_cam_set_eye(EgoCam *cam, EgoFloat4 *position)
{
    struct { EgoCam *cam; EgoFloat4 *position; } args;
    args.cam = cam;
    args.position = position;
    EgoCam_set_eye(&args);
}

/* 0: every frame the rest of the turn is multiplied by the rate, 1: the rate is taken off it. The names are inferred,
 * but the member has a type other than int: retail does not keep its store in order with the stores to the angles. */
enum CamOrbitMode {
    CAM_ORBIT_START = 0,
    CAM_ORBIT_CHANGE = 1
};

/* The camera turns by `angles` (0x10000 = full turn), with `rates` as `mode` says. */
static __inline__ void ego_cam_start_orbit(EgoCam *cam, EgoInt4 *angles, EgoFloat4 *rates, int mode)
{
    struct { EgoCam *cam; EgoInt4 *angles; EgoFloat4 *rates; enum CamOrbitMode mode; } args;
    args.cam = cam;
    args.angles = angles;
    args.rates = rates;
    args.mode = mode;
    EgoCam_start_orbit(&args);
}

static __inline__ void ego_cam_set_flag(EgoCam *cam, u32 shift, u32 set)
{
    struct { EgoCam *cam; u32 shift; u32 set; } args;
    args.cam = cam;
    args.shift = shift;
    args.set = set;
    EgoCam_set_flag(&args);
}

static __inline__ void ego_cam_detach(EgoCam *cam)
{
    EgoCam *arg = cam;
    EgoCam_detach(&arg);
}

static __inline__ void ego_cam_free(EgoCam *cam)
{
    struct { EgoCam *cam; } args;
    args.cam = cam;
    EgoCam_free(&args);
}

#endif
