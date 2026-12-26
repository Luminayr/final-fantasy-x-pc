/* Retain complete texture uploads across frames and changes of destination. */
#include "texture.h"
#include <stdlib.h>
#include <string.h>

enum { CAPACITY = 256, BYTE_LIMIT = 32 * 1024 * 1024 };
static Texture s_Images[CAPACITY];
/* The packet interface still binds images by block. A block can be overwritten
 * independently, and cache slots can be recycled before the next binding. */
static struct {
    u64 serial;
    const Texture *image;
} s_Blocks[GS_BLOCKS];
static u32 s_First, s_Count, s_Bytes;
static unsigned long long s_Loaded, s_Reused, s_Saved;

static void evict(void)
{
    Texture *old = &s_Images[s_First];

    free(old->pixels);
    old->serial = 0;
    s_Bytes -= old->bytes * 2;
    s_First = (s_First + 1) % CAPACITY;
    s_Count--;
}

void textureClear(void)
{
    memset(s_Blocks, 0, sizeof(s_Blocks));
    while (s_Count) {
        evict();
    }
}

void textureReport(void)
{
    fprintf(stderr, "ffx: loaded %llu texture images, reused %llu (%llu bytes)\n", s_Loaded, s_Reused, s_Saved);
}

/* Complete rows of pages occupy consecutive blocks in every supported format.
 * An image can change in place. Check its contents even when the file and offset agree. */
Texture *textureImage(const u8 *pixels, u32 width, u32 height, u32 format, u32 stride, u32 bytes, int *reuse)
{
    FfxFileSource source = { -1, -1, 0 };
    u32 pageWidth, pageHeight, length;
    Texture *image;
    u8 *storage;

    if (!width || !height || width > 2048 || height > 2048 || width != stride * 64) {
        return NULL;
    }
    switch (format) {
    case PSMCT32: pageWidth = 64; pageHeight = 32; break;
    case PSMT8: pageWidth = 128; pageHeight = 64; break;
    case PSMT4: pageWidth = 128; pageHeight = 128; break;
    default: return NULL;
    }
    if (width % pageWidth || height % pageHeight) {
        return NULL;
    }
    length = width / pageWidth * (height / pageHeight) * 8192;
    if (length > bytes || length > GS_WORDS * sizeof(u32)) {
        return NULL;
    }
    ffxFileSource(pixels, length, &source);
    for (u32 i = s_Count; i--;) {
        image = &s_Images[(s_First + i) % CAPACITY];
        if (image->width == width && image->height == height && image->format == format &&
            image->source.group == source.group && image->source.file == source.file && image->source.offset == source.offset &&
            !memcmp(image->pixels, pixels, length)) {
            s_Reused++;
            s_Saved += length;
            *reuse = 1;
            return image;
        }
    }
    while (s_Count == CAPACITY || s_Bytes + length * 2 > BYTE_LIMIT) {
        evict();
    }
    storage = malloc(length * 2);
    if (!storage) {
        return NULL;
    }
    memcpy(storage, pixels, length);
    image = &s_Images[(s_First + s_Count++) % CAPACITY];
    *image = (Texture){ source, width, height, format, length, storage, storage + length, ++s_Loaded };
    s_Bytes += length * 2;
    *reuse = 0;
    return image;
}

void textureBind(const Texture *image, u32 base)
{
    for (u32 i = 0; i < image->bytes / 256; i++) {
        s_Blocks[base + i].serial = image->serial;
        s_Blocks[base + i].image = i ? NULL : image;
    }
}

void textureOverwrite(u32 block)
{
    s_Blocks[block].serial = 0;
}

const Texture *textureBound(const GsState *s)
{
    const Texture *image = s_Blocks[s->tbp0].image;

    if (!image || !image->serial || image->serial != s_Blocks[s->tbp0].serial ||
        image->format != s->tpsm || image->width != s->tbw0 * 64 ||
        image->width != (1u << s->tw) || image->height != (1u << s->th)) {
        return NULL;
    }
    for (u32 i = 1; i < image->bytes / 256; i++) {
        if (s_Blocks[s->tbp0 + i].serial != image->serial || s_Blocks[s->tbp0 + i].image) {
            return NULL;
        }
    }
    return image;
}
