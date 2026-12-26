#ifndef FFX_PARTICLE_DRAW_SETUP_H
#define FFX_PARTICLE_DRAW_SETUP_H

#include "model_particle_mesh.h"

typedef struct {
    float matrix[4][4];
    u8 pad40[0x106];
    u8 active;
} ParticleMeshTransform;

extern void *Sg_PacketGetPtr(void);
extern void sceVu0MulMatrix(void *, const void *, const void *);

static inline void InitParticleDraw(OverlayDraw *draw)
{
    draw->flags = 0x20C;
    draw->workBuffer = Sg_PacketGetPtr();
    draw->blend.alpha = 0;
    draw->blend.fix = 128;
    draw->x0A = 0;
    draw->textureOffsets.texture = 0;
    draw->textureOffsets.palette = 0;
    draw->u = 0;
    draw->v = 0;
    draw->red = 76;
    draw->green = 76;
    draw->blue = 76;
    draw->alpha = 128;
    draw->specular[0] = 0;
    draw->specular[1] = 0;
    draw->specular[2] = 0;
    draw->specular[3] = 0;
    draw->matrix = 0;
    draw->packet = 0;
    draw->points = 0;
    draw->normals = 0;
    draw->x40[0] = 0;
    draw->x40[1] = 0;
    draw->secondMatrix = 0;
    draw->x48 = 0;
}

#endif
