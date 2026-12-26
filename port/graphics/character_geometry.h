#ifndef FFX_CHARACTER_GEOMETRY_H
#define FFX_CHARACTER_GEOMETRY_H

#include "geometry_math.h"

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

typedef struct CharacterSpecular {
    const F4 *screen, *basis;
    F4 eye, light, colour;
} CharacterSpecular;

void characterShadow(F4 *out, const CharacterMesh *mesh, const F4 *screen, const F4 *clip, CharacterHistory *history);
void characterSpecular(F4 *out, const CharacterMesh *mesh, const CharacterSpecular *pass, const F4 *surface, CharacterHistory *history);
#endif
