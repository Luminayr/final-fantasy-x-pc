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
} Texture;

Texture *textureImage(const u8 *pixels, u32 width, u32 height, u32 format, u32 stride, u32 bytes, int *reuse);
void textureReport(void);
void textureClear(void);

#endif
