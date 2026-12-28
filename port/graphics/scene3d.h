#ifndef FFX_SCENE3D_H
#define FFX_SCENE3D_H

#include <stdint.h>

/* True 3D World/View-Space geometry capture for modern GPU & Hardware Ray Tracing.
 * Captures 3D map and character triangles BEFORE PS2 GS screen-space projection,
 * along with automatic emissive point lights and scene directional lights. */

enum {
    SCENE3D_MAT_OPAQUE     = 0u,
    SCENE3D_MAT_CHARACTER  = 1u << 0,
    SCENE3D_MAT_REFLECTIVE = 1u << 1, /* water, ice, crystal, env-mapped */
    SCENE3D_MAT_EMISSIVE   = 1u << 2, /* additive torches, runes, crystals, spells */
    SCENE3D_MAT_NO_SHADOW  = 1u << 3,
    SCENE3D_MAT_FLOOR      = 1u << 4, /* horizontal/polished floor for Fresnel grazing reflections */
};

enum { SCENE3D_MAX_POINT_LIGHTS = 16 };

typedef struct Scene3dPointLight {
    float pos[3];
    float radius;
    float color[3];
    float intensity;
} Scene3dPointLight;

typedef struct Scene3dVertAttr {
    float normal[3];
    uint32_t matFlags;
    float color[4]; /* linear/sRGB [0..1] vertex/lit albedo */
} Scene3dVertAttr;

typedef struct Scene3dFrame {
    const float *positions;       /* 3 floats per vertex (3 * triCount vertices), in 3D View Space */
    const Scene3dVertAttr *attrs; /* 1 per triangle (flat/interpolated normal + color + material) */
    uint32_t triCount;
    uint32_t mapTriCount;
    uint32_t chrTriCount;
    float proj[16];               /* column-major 4x4: View Space -> PS2 GS Screen Space */
    float invProj[16];            /* column-major 4x4: PS2 GS Screen Space -> View Space */
    int hasProj;
    float lightDir[3];            /* normalized directional key light in View Space (toward light) */
    float lightColor[3];
    int hasLight;
    Scene3dPointLight pointLights[SCENE3D_MAX_POINT_LIGHTS];
    uint32_t pointLightCount;
} Scene3dFrame;

void scene3dBeginFrame(void);
void scene3dSetProjection(const float proj[16]);
void scene3dSetLight(const float dir[3], const float color[3]);
void scene3dAddPointLight(const float pos[3], const float color[3], float radius, float intensity);

/* Add 3D map triangles in View Space (viewMat is 4x4 column-major: local -> view). */
void scene3dAddMapTriangles(const float *localPos4, const float *rgba4, uint32_t triCount,
                            const float viewMat[16], int isEnvMapped, int isTranslucent,
                            int isAdditive, uint32_t animation);

/* Add 3D character triangles (mesh vertices: v[1]=normal, v[2]=pos, screenMat=proj*localView). */
void scene3dAddCharacterMesh(const void *expandedVerts, uint32_t count, int isList,
                             const float screenMat[16], const float matColor[4],
                             const float lightDirMat[16], const float lightColMat[16]);

const Scene3dFrame *scene3dGetFrame(void);

#endif
