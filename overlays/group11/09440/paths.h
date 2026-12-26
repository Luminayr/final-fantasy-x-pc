#ifndef FFX_09440_PATHS_H
#define FFX_09440_PATHS_H

#include "vu0.h"
#include "p8_types.h"
#include "p8_effects.h"
#include "animated_trail.h"
#include "color_track.h"
#include "p8_hit_effect.h"
#include "vu0_overlay.h"
#include "p8_api.h"

typedef float Vec[4];

/* INLINE_ASM: The EE copies one aligned XYZW point through a3 in both path builders.
 * DEBT(FAKE): Keep the handwritten lq/sq pair together. Separate loads and stores
 * change address scheduling at the control points. */
static __inline__ void copyPathPoint(Vec dst, const Vec src)
{
    MMI_COPY_VEC_A3(dst, src);
}

static __inline__ void vec_sub(float *out, float *a, float *b)
{
    OVL_SUB_XYZ(out, a, b);
}

static __inline__ void vec_scale(float *v, float scale)
{
    OVL_SCALE_XYZ_INPLACE(v, scale);
}

static __inline__ void vec_add(float *out, float *a, float *b)
{
    VU0_ADD_XYZ(out, a, b);
}

/* out = start + (end - start) * t. A macro, because an inline function would copy each address into
 * a variable of its own. The names of the four helpers are guessed. */
#define path_lerp(out, start, end, t) \
    { \
        vec_sub(out, end, start); \
        vec_scale(out, t); \
        vec_add(out, out, start); \
    }

typedef struct {
    Vec control[5];
    Vec endCopy[2];
    u8 pad70[0x20];
    int delay, frames, mode, center;
} PathSpline;

typedef struct {
    P8PObj moving, impact;
    AnimatedTrail trail;        /* 0x260 */
    Vec startCopy;
    PathSpline spline;
} CurvedPath;

typedef struct {
    P8PObj objects[10];
    Vec origin;
    u8 padBF0[0x10];
    ColorTrack flash;           /* 0xC00 */
    u8 padCA0[0x180];
    P8Fade tracks[3];
    u8 padEE0[0x60];
    P8HitSound sakeSound;
    CurvedPath paths[4];
    float angle;
    int characterKey;
    int ready;
} EffectWork;

extern EffectWork *g_scene_work;
extern P8PppMgr g_particle_mgr;
void banishing_blade_path_task(P8Task *);
extern void vec3_add_rotated_offset(void *, void *, void *), effect_target_get_pos(int, void *, int);

/* Numbers of the particles and of their objects (names by role) */
enum {
    PARTICLE_PATH = 0,          /* along a path; the two arcs with a good input have their own */
    PARTICLE_PATH_ARC_A = 1,
    PARTICLE_PATH_ARC_B = 2,
    PARTICLE_PATH_END_CENTER = 3,
    PARTICLE_PATH_END_A = 4,
    PARTICLE_PATH_END_B = 5,
    PARTICLE_SAKE_SPRAY = 6,
    PARTICLE_SWORD_GLOW = 7,
    PARTICLE_SWORD_GLOW_LIMIT = 8,
    PARTICLE_SLASH_WAVE = 9
};

enum { SPRITE_PATH_TRAIL = 3 };     /* in the particle file */

#endif
