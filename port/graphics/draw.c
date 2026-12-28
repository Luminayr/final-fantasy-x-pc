/* Game meshes go straight to the geometry routines. Only the rasterizer still uses GS state. */
#include "draw.h"
#include "character_geometry.h"
#include "interp.h"
#include "scene3d.h"
#include "../platform/platform.h"

void drawMesh(const DrawMesh *mesh, const DrawMaterial *material, const DrawMatrices *matrices, const DrawLights *lights)
{
    static CharacterHistory history;
    const ChrTextureInfo *texture = material->texture;
    u32 kind = mesh->list ? 3 : 4;
    u32 primitive = kind | 0x248 | (material->textured ? 0x110 : 0) | (material->fog ? 0x20 : 0);

    if (texture && material->bind) {
        gsWriteRegister(0x3F, 0);
        gsWriteRegister(7, texture->tex0.value);
        gsWriteRegister(0x43, (u32)texture->alphaMode | (u64)(u32)texture->alphaFix << 32);
    }
    if (!frontModule()) {
        return;
    }
    if (mesh->count > 60) {
        ffxFatal("character mesh has %u vertices", mesh->count);
    }
    if (ffxOptions.interpolate && matrices && matrices->screen && matrices->clip) {
        uintptr_t key = (uintptr_t)mesh->vertices ^ ((uintptr_t)mesh->count << 3);
        ffxInterpRecordCharacter(key, (const float (*)[4])matrices->screen, (const float (*)[4])matrices->clip, ffxFrameCount);
    }
    if (ffxOptions.raytracing && matrices && matrices->screen) {
        scene3dAddCharacterMesh(mesh->vertices, mesh->count, mesh->list,
                                (const float *)matrices->screen, material->colour,
                                lights ? (const float *)lights->directions : NULL,
                                lights ? (const float *)lights->colours : NULL);
    }
    CharacterMesh part = { mesh->vertices, mesh->count, mesh->list };
    CharacterPass pass = {
        (const F4 *)matrices->screen, (const F4 *)matrices->clip, (const F4 *)lights->directions, (const F4 *)lights->colours,
        .fog = { lights->fogScale, lights->fogMin }, .cull = material->cull
    };
    F4 surface[3 * 60], extra[3 * 60];

    memcpy(&pass.material, material->colour, 16);
    characterSurface(surface, &part, &pass, &history);
    /* The two contexts share a palette. A highlight can replace the surface palette. */
    if (material->reloadPalette && (material->palette || material->specular) && texture) {
        gsWriteRegister(0x17, texture->tex0.value);
    }
    gsDrawSurface(primitive, surface, mesh->count, 0);
    geometryStats.characters += mesh->count;
    if (material->shadow) {
        u32 shadow = material->shadowTexture ? 0x350 : 0x200;

        characterShadow(extra, &part, (const F4 *)matrices->shadowScreen, (const F4 *)matrices->shadowClip, &history);
        gsDrawShadow(shadow | 8 | kind, extra, mesh->count, material->shadowColour, material->shadowSemi);
        geometryStats.shadows += mesh->count;
    }
    if (material->specular) {
        CharacterSpecular spec = { .screen = pass.screen, .basis = (const F4 *)lights->basis };

        memcpy(&spec.eye, lights->eye.f, 16);
        memcpy(&spec.light, lights->light.f, 16);
        memcpy(&spec.colour, lights->specularColour, 16);
        characterSpecular(extra, &part, &spec, surface, &history);
        if (material->reloadPalette) {
            gsWriteRegister(0x16, material->highlight->tex0.value);
        }
        gsDrawSurface(0x50 | kind, extra, mesh->count, 1);
        geometryStats.specular += mesh->count;
    }
}
