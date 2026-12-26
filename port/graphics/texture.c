/* Retain complete texture uploads across frames and changes of destination. */
#include "texture.h"
#include <stdlib.h>
#include <string.h>

enum { CAPACITY = 256, BYTE_LIMIT = 32 * 1024 * 1024 };
static Texture s_Images[CAPACITY];
/* A map combines several indexed images in one 32-bit upload. Decode an
 * indexed view once for each layout actually requested by a material. */
enum { VIEWS = 64, MAX_VIEW_BYTES = 256 * 1024 };
typedef struct View {
    Texture image;
    u64 parent;
    u32 offset;
} View;
static View s_Views[VIEWS];
static u64 s_Serial, s_Decoded;
static unsigned s_NextView;
/* The packet interface still binds images by block. A block can be overwritten
 * independently, and cache slots can be recycled before the next binding. */
static struct {
    u64 serial;
    const Texture *image;
    u32 base;
    FfxFileSource source;
} s_Blocks[GS_BLOCKS];
static u32 s_First, s_Count, s_Bytes;
static unsigned long long s_Loaded, s_Reused, s_Saved;

/* A cached image owns the packed pixels until the CPU needs them. A later
 * complete upload may replace the page without touching the old pixels. */
static struct {
    const Texture *image;
    u32 offset;
} s_Pages[GS_PAGES];
static unsigned long long s_Deferred, s_Restored;

void textureDefer(const Texture *image, u32 page)
{
    for (u32 i = 0; i < image->bytes / 8192; i++) {
        s_Pages[page + i].image = image;
        s_Pages[page + i].offset = i * 8192;
        s_Deferred++;
    }
}

void textureRestorePage(u32 page)
{
    const Texture *image = s_Pages[page].image;

    if (image) {
        memcpy(gsMemory + page * 2048, image->packed + s_Pages[page].offset, 8192);
        s_Pages[page].image = NULL;
        s_Restored++;
    }
}

void textureRestore(const GsPages *pages)
{
    for (u32 i = 0; i < GS_PAGES / 64; i++) {
        u64 bits = pages ? pages->bits[i] : ~0ull;

        for (u32 page = i * 64; bits; bits >>= 1, page++) {
            if (bits & 1) {
                textureRestorePage(page);
            }
        }
    }
}

static void evict(void)
{
    Texture *old = &s_Images[s_First];

    for (u32 page = 0; page < GS_PAGES; page++) {
        if (s_Pages[page].image == old) {
            textureRestorePage(page);
        }
    }
    free(old->pixels);
    old->serial = 0;
    s_Bytes -= old->bytes * 2;
    s_First = (s_First + 1) % CAPACITY;
    s_Count--;
}

void textureClear(void)
{
    memset(s_Blocks, 0, sizeof(s_Blocks));
    for (unsigned i = 0; i < VIEWS; i++) {
        free(s_Views[i].image.pixels);
    }
    memset(s_Views, 0, sizeof(s_Views));
    while (s_Count) {
        evict();
    }
}

void textureReport(void)
{
    if (s_Deferred) {
        fprintf(stderr, "ffx: restored %llu of %llu deferred CPU pages\n", s_Restored, s_Deferred);
    }
    if (s_Decoded) {
        fprintf(stderr, "ffx: decoded %llu indexed views\n", (unsigned long long)s_Decoded);
    }
    fprintf(stderr, "ffx: loaded %llu texture images, reused %llu (%llu bytes)\n", s_Loaded, s_Reused, s_Saved);
}

/* Keep the compatibility layout in the image itself. The first upload need
 * not write the old destination at all if no one reads it in that layout. */
static void pack(Texture *image)
{
    u32 w = image->width, format = image->format;
    const u8 *src = image->pixels;
    u8 *dst = image->packed;

    if (format == PSMT4) {
        memset(dst, 0, image->bytes);
    }
    for (u32 y = 0; y < image->height; y++) {
        for (u32 x = 0; x < w; x++) {
            u32 a = gsPixelAddress(format, 0, w / 64, x, y), i = y * w + x;

            if (format == PSMCT32) {
                memcpy(dst + a / 2, src + i * 4, 4);
            } else if (format == PSMT8) {
                dst[a / 2] = src[i];
            } else {
                u8 index = src[i / 2] >> ((i & 1) * 4) & 15;

                dst[a / 2] |= index << ((a & 1) * 4);
            }
        }
    }
}

/* Complete rows of pages occupy consecutive blocks in every supported format.
 * An image can change in place. Check its contents even when the file and offset agree. */
Texture *textureImage(const u8 *pixels, u32 width, u32 height, u32 format, u32 stride, u32 bytes)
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
    *image = (Texture){ source, width, height, format, length, storage, storage + length, ++s_Serial };
    s_Loaded++;
    s_Bytes += length * 2;
    pack(image);
    return image;
}

void textureBind(const Texture *image, u32 base, const u8 *data)
{
    for (u32 i = 0; i < image->bytes / 256; i++) {
        s_Blocks[base + i].serial = image->serial;
        s_Blocks[base + i].image = image;
        s_Blocks[base + i].base = base;
        if (!(i % 32)) {
            FfxFileSource source = image->source;

            if (source.group == -1 && image->format == PSMCT32) {
                u32 page = i / 32, row = image->width / 64;
                u32 at = (page / row * row * 8192) + (page % row * 256);

                ffxFileSource(data + at, 1, &source);
            }
            s_Blocks[base + i].source = source;
        }
    }
}

void textureOverwrite(u32 block)
{
    s_Blocks[block].serial = 0;
}

const Texture *textureBound(const GsState *s)
{
    const Texture *image = s_Blocks[s->tbp0].image;

    if (!image || s_Blocks[s->tbp0].base != s->tbp0 || !image->serial || image->serial != s_Blocks[s->tbp0].serial ||
        image->format != s->tpsm || image->width != s->tbw0 * 64 ||
        image->width != (1u << s->tw) || image->height != (1u << s->th)) {
        return NULL;
    }
    for (u32 i = 1; i < image->bytes / 256; i++) {
        if (s_Blocks[s->tbp0 + i].serial != image->serial || s_Blocks[s->tbp0 + i].base != s->tbp0) {
            return NULL;
        }
    }
    return image;
}

const Texture *textureView(const GsState *s)
{
    const Texture *image = s_Blocks[s->tbp0].image;
    u32 base = s_Blocks[s->tbp0].base, start = s->tbp0 - base;
    u32 w = 1u << s->tw, h = 1u << s->th, bits, bytes;
    const u8 *packed;
    View *view;
    u8 *pixels;

    if (!image || !image->serial || image->format != PSMCT32 ||
        (s->tpsm != PSMT8 && s->tpsm != PSMT4) || start % 32 ||
        w != s->tbw0 * 64 || w % 128 || h % (s->tpsm == PSMT8 ? 64 : 128)) {
        return NULL;
    }
    bits = s->tpsm == PSMT8 ? 8 : 4;
    bytes = w * h * bits / 8;
    if (bytes > MAX_VIEW_BYTES || start * 256 + bytes > image->bytes) {
        return NULL;
    }
    for (u32 i = 0; i < bytes / 256; i++) {
        if (s_Blocks[s->tbp0 + i].serial != image->serial || s_Blocks[s->tbp0 + i].base != base) {
            return NULL;
        }
    }
    for (u32 i = 0; i < VIEWS; i++) {
        view = &s_Views[i];
        if (view->parent == image->serial && view->offset == start && view->image.format == s->tpsm &&
            view->image.width == w && view->image.height == h) {
            view->image.source = s_Blocks[s->tbp0].source;
            return &view->image;
        }
    }
    pixels = malloc(bytes);
    if (!pixels) {
        return NULL;
    }
    packed = image->packed + start * 256;
    for (u32 y = 0; y < h; y++) {
        for (u32 x = 0; x < w; x++) {
            u32 a = gsPixelAddress(s->tpsm, 0, s->tbw0, x, y);
            u8 c = packed[a / 2];

            if (bits == 8) {
                pixels[y * w + x] = c;
            } else {
                u32 i = (y * w + x) / 2;
                u8 nibble = c >> ((a & 1) * 4) & 15;

                pixels[i] = x & 1 ? pixels[i] | nibble << 4 : nibble;
            }
        }
    }
    view = &s_Views[s_NextView++ % VIEWS];
    free(view->image.pixels);
    view->parent = image->serial;
    view->offset = start;
    view->image = (Texture){ s_Blocks[s->tbp0].source, w, h, s->tpsm, bytes, pixels, NULL, ++s_Serial };
    s_Decoded++;
    return &view->image;
}
