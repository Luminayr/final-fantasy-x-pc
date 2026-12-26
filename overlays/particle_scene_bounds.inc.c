/* Cuts the piece of ground that Hellfire lifts (09607, 09656) out of the map, as a mesh in BOUNDS_BUFFER, and keeps
 * its bounds. The includer defines BUILD_BOUNDS, the function, and EFFECT, BOUNDS_BUFFER and OFFSET_POINT. */
#include "model_particle_scene.h"
#include "p8_math.h"
#include "vu0.h"
#include "vu0_overlay.h"

extern ParticleScene9607 *EFFECT;
extern struct YiMesh1854D8 *BOUNDS_BUFFER;
extern void OFFSET_POINT(float *, float *, float *);
extern void sceVu0UnitMatrix(float *);
extern void sceVu0RotMatrix(float *, float *, float *);
extern void sceVu0InversMatrix(float *, float *);
extern int yiRectToOMD(void *buf, int size, void *aux, int flags, void *matrix, float *min, float *max, int debug);

void BUILD_BOUNDS(void)
{
    float world[4][4];
    float inverse[4][4];
    float center[4];
    float rot[4];
    float offset[4];
    float low[4];
    float high[4];
    ParticleScene9607 *scene;
    s32 bits;

    offset[0] = 31.433401107788086f;
    offset[1] = 0.0f;
    offset[2] = 0.4188059866428375f;
    offset[3] = 1.0f;
    scene = EFFECT;

    rot[0] = 0.0f;
    rot[1] = wrapped_angle(scene->facing[1] - 1.2217306f);
    rot[2] = 0.0f;
    rot[3] = 0.0f;

    MMI_COPY_VEC_A3(center, scene->source);
    OFFSET_POINT(rot, center, offset);

    rot[1] = wrapped_angle(scene->facing[1] - 1.7453293f);

    sceVu0UnitMatrix(&world[0][0]);
    sceVu0RotMatrix(&world[0][0], &world[0][0], rot);

    OVL_SCALE_XYZ_F(world[3], center, 0.1f, bits);

    sceVu0InversMatrix(&inverse[0][0], &world[0][0]);

    low[0] = -4.9000001f;
    low[1] = 0.0f;
    low[2] = -4.9000001f;
    low[3] = 1.0f;
    high[0] = 4.80000019f;
    high[1] = 0.0f;
    high[2] = 4.80000019f;
    high[3] = 1.0f;
    yiRectToOMD(BOUNDS_BUFFER, 0x80000, 0, 0, &inverse[0][0], low, high, 1);

    MMI_COPY_VEC_A3(scene->bounds.min, low);
    MMI_COPY_VEC_A3(scene->bounds.max, high);
}
