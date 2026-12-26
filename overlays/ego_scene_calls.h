#ifndef FFX_EGO_SCENE_CALLS_H
#define FFX_EGO_SCENE_CALLS_H

#include "ego_camera.h"
#include "ego_objects.h"

/* Calls of the Ego runtime that the camera and scene tasks of the summons share, see ego_init.h. */

extern void EgoCam_start_eye_ramp(void *);
extern void EgoCam_start_screen_offset(void *);
extern void EgoChr_cloth_reset(void *);
extern void EgoChr_play_motion(void *);
extern void EgoChr_set_draw_en_effect(void *);
extern void EgoChr_set_pos(void *);
extern void EgoChr_set_rot(void *);
extern void EgoChr_visit(void *);

/* The point that the camera looks at moves to `position` (EgoCam.eye, see ego_cam_type.h). */
static __inline__ void ego_cam_start_eye_ramp(EgoCam *cam, EgoFloat4 *position, float rate)
{
    struct { EgoCam *cam; EgoFloat4 *position; float rate; } args;
    args.cam = cam;
    args.position = position;
    args.rate = rate;
    EgoCam_start_eye_ramp(&args);
}

static __inline__ void ego_cam_start_screen_offset(EgoCam *cam, EgoFloat4 *offset, EgoFloat4 *rate, int mode)
{
    struct { EgoCam *cam; EgoFloat4 *offset, *rate; int mode; } args;
    args.cam = cam;
    args.offset = offset;
    args.rate = rate;
    args.mode = mode;
    EgoCam_start_screen_offset(&args);
}

static __inline__ void ego_chr_cloth_reset(EgoChr *chr)
{
    struct { EgoChr *chr; } args;
    args.chr = chr;
    EgoChr_cloth_reset(&args);
}

static __inline__ void ego_chr_play_motion(EgoChr *chr, int motion)
{
    struct { EgoChr *chr; int motion; } args;
    args.chr = chr;
    args.motion = motion;
    EgoChr_play_motion(&args);
}

static __inline__ void ego_chr_set_draw_en_effect(EgoChr *chr, int off)
{
    struct { EgoChr *chr; int off; } args;     /* the library passes off == 0 to Ch_DrawEnEffect */
    args.chr = chr;
    args.off = off;
    EgoChr_set_draw_en_effect(&args);
}

static __inline__ void ego_chr_set_pos(EgoChr *chr, EgoFloat4 *position)
{
    struct { EgoChr *chr; EgoFloat4 *position; } args;
    args.chr = chr;
    args.position = position;
    EgoChr_set_pos(&args);
}

static __inline__ void ego_chr_set_rot(EgoChr *chr, float yaw)
{
    struct { EgoChr *chr; float yaw; } args;
    args.chr = chr;
    args.yaw = yaw;
    EgoChr_set_rot(&args);
}

/* Updates the character now; objects that carry `mark` were visited already. */
static __inline__ void ego_chr_visit(EgoChr *chr, u8 mark)
{
    struct { EgoChr *chr; u8 done, mark; } args;
    args.chr = chr;
    args.mark = mark;
    EgoChr_visit(&args);
}

/* A position at the origin. */
static __inline__ void ego_vec_init_origin(EgoVec *position, EgoNode *parent)
{
    ego_vec_init(position, parent);
    position->v.x = 0.0f;
    position->v.y = 0.0f;
    position->v.z = 0.0f;
    position->v.w = 1.0f;
}

/* A rotation of zero. */
static __inline__ void ego_ivec_init_zero(EgoIVec *angles, EgoNode *parent)
{
    ego_ivec_init(angles, parent);
    angles->v.x = 0;
    angles->v.y = 0;
    angles->v.z = 0;
}

#endif
