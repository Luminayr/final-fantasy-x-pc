#ifndef FFX_CHARACTER_GEOMETRY_H
#define FFX_CHARACTER_GEOMETRY_H

#include "vu1.h"

typedef struct CharacterMesh {
    const F4 *vertices;      /* texture coordinates, normal and position */
    u32 count;
    int list;
} CharacterMesh;

typedef struct CharacterPass {
    const F4 *screen, *clip, *directions, *colours;
    F4 material, fog;
    int cull;
} CharacterPass;

typedef struct CharacterHistory {
    F4 first, second;
    u32 clip;
} CharacterHistory;

void characterSurface(F4 *out, const CharacterMesh *mesh, const CharacterPass *pass, CharacterHistory *history);
#endif
