/* Retain complete texture uploads across frames and changes of destination. */
#include "texture.h"
#include <stdlib.h>
#include <string.h>

enum { CAPACITY = 256, BYTE_LIMIT = 32 * 1024 * 1024 };
static Texture s_Images[CAPACITY];
static u32 s_First, s_Count, s_Bytes;
static unsigned long long s_Loaded, s_Reused, s_Saved;

static void evict(void)
{
    Texture *old = &s_Images[s_First];

    free(old->pixels);
    s_Bytes -= old->bytes * 2;
    s_First = (s_First + 1) % CAPACITY;
    s_Count--;
}

void textureClear(void)
{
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
    *image = (Texture){ source, width, height, format, length, storage, storage + length };
    s_Bytes += length * 2;
    s_Loaded++;
    *reuse = 0;
    return image;
}
