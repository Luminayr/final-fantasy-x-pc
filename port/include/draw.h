#ifndef FFX_DRAW_H
#define FFX_DRAW_H

#include "common.h"
#include "ffx/types.h"

/* Views of game data. drawMesh consumes them before returning. */
typedef struct DrawMesh {
    const void *vertices;      /* expanded UV, normal and position */
    u32 count;
    int list;
} DrawMesh;

typedef struct DrawMaterial {
    const ChrTextureInfo *texture, *highlight;
    float colour[4];
    u32 shadowColour[4];
    int bind, palette, reloadPalette, cull, textured, fog, shadow, shadowTexture, shadowSemi, specular;
} DrawMaterial;

typedef struct DrawMatrices {
    const V2Vec4 *screen, *clip, *shadowScreen, *shadowClip;
} DrawMatrices;

typedef struct DrawLights {
    const V2Vec4 *directions, *colours, *basis;
    V2Vec4 eye, light;
    u32 specularColour[4];
    float fogScale, fogMin;
} DrawLights;

int nativeGeometry(void);
void drawMesh(const DrawMesh *mesh, const DrawMaterial *material, const DrawMatrices *matrices, const DrawLights *lights);

#endif
