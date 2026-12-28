#ifndef FFX_TEXTURE_H
#define FFX_TEXTURE_H

#include "file_source.h"
#include "gs.h"

/* One decoded image. The same image can be bound at several destinations. */
typedef struct Texture {
    FfxFileSource source;
    u32 width, height, format, bytes;
    u8 *pixels;
    /* Temporary layout for renderers which still read GS memory. */
    u8 *packed;
    u64 serial;
    /* Optional HD RGBA8888 replacement loaded from mods/textures/ at arbitrary resolution. */
    u32 hdWidth, hdHeight;
    const u8 *hdPixels;
    u64 quickHash;
    u8 packedReady;
} Texture;

const u8 *texturePacked(const Texture *image);
Texture *textureImage(const u8 *pixels, u32 width, u32 height, u32 format, u32 stride, u32 bytes);
void textureBind(const Texture *image, u32 base, const u8 *data);
void textureOverwrite(u32 block);
void texturePatch(u32 block, const u32 *words, const u32 *mask, FfxFileSource source);
int textureReadWord(u32 address, const u64 *targets, u32 *value);
const Texture *textureTile(u32 base, u32 format);
void textureDefer(const Texture *image, u32 page);
void textureRestorePage(u32 page);
void textureRestore(const GsPages *pages); /* NULL for all pages */
const Texture *textureBound(const GsState *state);
const Texture *textureView(const GsState *state);
void textureReport(void);
void textureSuspend(const GsPages *drawn, const GsPages *upper);
void textureClear(void);

#endif
