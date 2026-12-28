/* Retain complete texture uploads across frames and changes of destination. */
#include "texture.h"
#include "mods.h"
#include "../platform/platform.h"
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

/* Atlases can contain several transfers and be wider than their
 * contents. Keep only the blocks that change separately from a whole image. */
typedef struct Patch {
    u32 words[64];
    FfxFileSource low, high;
} Patch;
typedef struct Tile {
    Texture image;
    u32 base;
    u64 revision;
} Tile;
enum { TILES = 1024 };
static Patch *s_Patches[GS_BLOCKS];
static Tile s_Tiles[TILES];
static u64 s_Revision[GS_PAGES], s_RevisionCount;
/* Bits with no upload backing, for instance the colour below an 8H image. */
static u32 s_Unavailable[GS_BLOCKS];
static unsigned long long s_TileCount;

static void attachModTexture(Texture *image)
{
    const FfxModTexture *mod = ffxModTextureFind(&image->source);

    if (mod) {
        image->hdWidth = mod->width;
        image->hdHeight = mod->height;
        image->hdPixels = mod->rgba;
    } else {
        image->hdWidth = 0;
        image->hdHeight = 0;
        image->hdPixels = NULL;
    }
}

static void pack(Texture *image);

const u8 *texturePacked(const Texture *image)
{
    if (!image || !image->packed) {
        return NULL;
    }
    if (!image->packedReady) {
        pack((Texture *)image);
        ((Texture *)image)->packedReady = 1;
    }
    return image->packed;
}

static const u32 *blockPixels(u32 block)
{
    const Texture *image = s_Blocks[block].image;

    if (s_Patches[block]) {
        return s_Patches[block]->words;
    }
    if (image && image->serial && s_Blocks[block].serial == image->serial) {
        return (const u32 *)(texturePacked(image) + (block - s_Blocks[block].base) * 256);
    }
    return NULL;
}

/* The palette can be part of a larger image, or a separately animated
 * strip. Only fall back to a readback for pixels with no current upload. */
int textureReadWord(u32 address, const u64 *targets, u32 *value)
{
    u32 block = address / 64, page = block / 32;
    const u32 *pixels;

    if (s_Unavailable[block] || (targets && (targets[page / 64] >> (page % 64) & 1))) {
        return 0;
    }
    pixels = blockPixels(block);
    if (!pixels) {
        return 0;
    }
    *value = pixels[address % 64];
    return 1;
}

static Patch *newPatch(u32 block)
{
    Patch *patch = calloc(1, sizeof(*patch));

    if (!patch) {
        ffxFatal("no memory for texture patch");
    }
    patch->low = patch->high = s_Blocks[block].source;
    s_Patches[block] = patch;
    return patch;
}

void texturePatch(u32 block, const u32 *words, const u32 *mask, FfxFileSource source)
{
    Patch *patch = s_Patches[block];
    u32 changed = 0, whole = ~0u;

    if (!patch) {
        const u32 *old = blockPixels(block);

        patch = newPatch(block);
        if (!old && s_Blocks[block].image) {
            s_Unavailable[block] = ~0u;
        }
        if (old && mask) {
            memcpy(patch->words, old, sizeof(patch->words));
        }
    }
    if (!mask) {
        memcpy(patch->words, words, sizeof(patch->words));
        changed = ~0u;
    } else {
        for (u32 j = 0; j < 64; j++) {
            patch->words[j] = (patch->words[j] & ~mask[j]) | (words[j] & mask[j]);
            whole &= mask[j];
            changed |= mask[j];
        }
    }
    if (changed & 0x00FFFFFFu) {
        patch->low = source;
    }
    if (changed & 0xFF000000u) {
        patch->high = source;
    }
    s_Unavailable[block] &= ~whole;
    textureOverwrite(block);
}

static void clearTiles(void)
{
    for (u32 i = 0; i < GS_BLOCKS; i++) {
        free(s_Patches[i]);
    }
    memset(s_Patches, 0, sizeof(s_Patches));
    for (u32 i = 0; i < TILES; i++) {
        free(s_Tiles[i].image.pixels);
    }
    memset(s_Tiles, 0, sizeof(s_Tiles));
    memset(s_Revision, 0, sizeof(s_Revision));
}

const Texture *textureTile(u32 base, u32 format)
{
    static const u32 zero[64];
    const u32 *blocks[32];
    int high = format == PSMT8H || format == PSMT4HL || format == PSMT4HH;
    u32 used = format == PSMT8H ? 0xFF000000u : format == PSMT4HL ? 0x0F000000u : format == PSMT4HH ? 0xF0000000u : ~0u;
    u32 w = format == PSMT8 || format == PSMT4 ? 128 : 64;
    u32 h = format == PSMT4 ? 128 : format == PSMT8 || (format & 7) == 2 ? 64 : 32;
    int bits = gsBitsPerPixel(format);
    Tile *tile = &s_Tiles[((base / 32) + format * 137 + (base % 32) * 43) % TILES];
    u64 revision = s_Revision[base / 32], last = s_Revision[((base + 31) % GS_BLOCKS) / 32];
    FfxFileSource source = s_Blocks[base].source;
    u8 *pixels = tile->image.pixels;
    int any = 0;

    if (bits != 4 && bits != 8 && format != PSMCT16 && format != PSMCT16S && format != PSMCT32) {
        return NULL;
    }
    revision = last > revision ? last : revision;
    if (pixels && tile->revision == revision && tile->base == base && tile->image.format == format) {
        return &tile->image;
    }
    for (u32 i = 0; i < 32; i++) {
        u32 block = (base + i) % GS_BLOCKS;

        if (s_Unavailable[block] & used) {
            return NULL;
        }
        blocks[i] = blockPixels(block);
        if (!blocks[i]) {
            if (s_Blocks[block].image) {
                return NULL;
            }
            blocks[i] = zero;
        } else {
            any = 1;
        }
    }
    if (!any) {
        return NULL;
    }
    if (s_Patches[base]) {
        source = high ? s_Patches[base]->high : s_Patches[base]->low;
    }
    /* A second upload may have changed a neighbour or restored the same
     * pixels. Compare the source blocks before unpacking them again. */
    if (pixels && tile->base == base && tile->image.format == format) {
        u32 i;

        for (i = 0; i < 32 && !memcmp(tile->image.packed + i * 256, blocks[i], 256); i++) {
        }
        if (i == 32) {
            tile->revision = revision;
            tile->image.source = source;
            attachModTexture(&tile->image);
            return &tile->image;
        }
    }
    if (!pixels) {
        pixels = malloc(16384);
        if (!pixels) {
            return NULL;
        }
    }
    for (u32 i = 0; i < 32; i++) {
        memcpy(pixels + 8192 + i * 256, blocks[i], 256);
    }
    for (u32 y = 0; y < h; y++) {
        for (u32 x = 0; x < w; x++) {
            u32 a = gsPixelAddress(format, 0, w / 64, x, y);
            u32 value = blocks[a / 512][(a / 8) % 64] >> ((a & 7) * 4);
            u32 i = y * w + x;

            if (bits == 4) {
                pixels[i / 2] = x & 1 ? pixels[i / 2] | value << 4 : value & 15;
            } else if (bits == 8) {
                pixels[i] = (u8)value;
            } else if (bits == 16) {
                memcpy(pixels + i * 2, &value, 2);
            } else {
                memcpy(pixels + i * 4, &value, 4);
            }
        }
    }
    tile->base = base;
    tile->revision = revision;
    tile->image = (Texture){ source, w, h, format, w * h * bits / 8, pixels, pixels + 8192, ++s_Serial, 0, 0, NULL };
    attachModTexture(&tile->image);
    s_TileCount++;
    return &tile->image;
}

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
        memcpy(gsMemory + page * 2048, texturePacked(image) + s_Pages[page].offset, 8192);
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
    /* A binding outlives the cache slot. Preserve just its surviving
     * blocks, including the high byte above a drawn 24-bit target. */
    for (u32 block = 0; block < GS_BLOCKS; block++) {
        if (s_Blocks[block].serial == old->serial) {
            const u32 *pixels = blockPixels(block);
            Patch *patch = newPatch(block);

            memcpy(patch->words, pixels, sizeof(patch->words));
            textureOverwrite(block);
        }
    }
    free(old->pixels);
    old->serial = 0;
    s_Bytes -= old->bytes * 2;
    s_First = (s_First + 1) % CAPACITY;
    s_Count--;
}

/* Sparse capture closes the renderer between pictures. Keep the sources
 * that survived drawing, including indices above 24-bit targets. */
void textureSuspend(const GsPages *drawn, const GsPages *upper)
{
    for (u32 page = 0; page < GS_PAGES; page++) {
        u64 bit = 1ull << (page % 64);

        if (drawn->bits[page / 64] & bit) {
            u32 mask = upper->bits[page / 64] & bit ? ~0u : 0x00FFFFFFu;

            s_Revision[page] = ++s_RevisionCount;
            for (u32 j = 0; j < 32; j++) {
                s_Unavailable[page * 32 + j] |= mask;
            }
        }
    }
}

void textureClear(void)
{
    clearTiles();
    memset(s_Unavailable, 0xFF, sizeof(s_Unavailable));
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
    if (s_TileCount) {
        fprintf(stderr, "ffx: decoded %llu texture tiles\n", s_TileCount);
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
            } else if (format == PSMCT16 || format == PSMCT16S) {
                memcpy(dst + a / 2, src + i * 2, 2);
            } else if (format == PSMT8) {
                dst[a / 2] = src[i];
            } else {
                u8 index = src[i / 2] >> ((i & 1) * 4) & 15;

                dst[a / 2] |= index << ((a & 1) * 4);
            }
        }
    }
}

static u64 sampleHash(const u8 *pixels, u32 length)
{
    u64 h = 14695981039346656037ull ^ length;
    u32 words = length / 8;
    if (words >= 16) {
        u32 step = words / 16;
        for (u32 i = 0; i < 16; i++) {
            u64 w;
            memcpy(&w, pixels + (size_t)i * step * 8, 8);
            h ^= w;
            h *= 1099511628211ull;
        }
        u64 tail;
        memcpy(&tail, pixels + length - 8, 8);
        h ^= tail;
        h *= 1099511628211ull;
    } else {
        for (u32 i = 0; i < length; i++) {
            h ^= pixels[i];
            h *= 1099511628211ull;
        }
    }
    return h;
}

/* Complete rows of pages occupy consecutive blocks in every supported format.
 * An image can change in place. Check its contents even when the file and offset agree. */
Texture *textureImage(const u8 *pixels, u32 width, u32 height, u32 format, u32 stride, u32 bytes)
{
    FfxFileSource source = { -1, -1, 0 };
    u32 pageWidth, pageHeight, length;
    u64 qh;
    Texture *image;
    u8 *storage;

    if (!width || !height || width > 2048 || height > 2048 || width != stride * 64) {
        return NULL;
    }
    switch (format) {
    case PSMCT32: pageWidth = 64; pageHeight = 32; break;
    case PSMCT16:
    case PSMCT16S: pageWidth = 64; pageHeight = 64; break;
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
    qh = sampleHash(pixels, length);
    for (u32 i = s_Count; i--;) {
        image = &s_Images[(s_First + i) % CAPACITY];
        if (image->quickHash == qh && image->width == width && image->height == height && image->format == format &&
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
    *image = (Texture){ source, width, height, format, length, storage, storage + length, ++s_Serial, 0, 0, NULL, qh, 0 };
    attachModTexture(image);
    s_Loaded++;
    s_Bytes += length * 2;
    return image;
}

void textureBind(const Texture *image, u32 base, const u8 *data)
{
    for (u32 i = 0; i < image->bytes / 256; i++) {
        if (s_Patches[base + i]) {
            free(s_Patches[base + i]);
            s_Patches[base + i] = NULL;
        }
        if (!i || !((base + i) % 32)) {
            s_Revision[(base + i) / 32] = ++s_RevisionCount;
        }
        s_Unavailable[base + i] = 0;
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
        } else {
            s_Blocks[base + i].source = s_Blocks[base + i - i % 32].source;
        }
    }
}

void textureOverwrite(u32 block)
{
    s_Revision[block / 32] = ++s_RevisionCount;
    s_Blocks[block].serial = 0;
}

const Texture *textureBound(const GsState *s)
{
    const Texture *image = s_Blocks[s->tbp0].image;

    if (!image || s_Unavailable[s->tbp0] || s_Blocks[s->tbp0].base != s->tbp0 || !image->serial || image->serial != s_Blocks[s->tbp0].serial ||
        image->format != s->tpsm || image->width != s->tbw0 * 64 ||
        image->width != (1u << s->tw) || image->height != (1u << s->th)) {
        return NULL;
    }
    for (u32 i = 1; i < image->bytes / 256; i++) {
        if (s_Unavailable[s->tbp0 + i] || s_Blocks[s->tbp0 + i].serial != image->serial || s_Blocks[s->tbp0 + i].base != s->tbp0) {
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
        if (s_Unavailable[s->tbp0 + i] || s_Blocks[s->tbp0 + i].serial != image->serial || s_Blocks[s->tbp0 + i].base != base) {
            return NULL;
        }
    }
    for (u32 i = 0; i < VIEWS; i++) {
        view = &s_Views[i];
        if (view->parent == image->serial && view->offset == start && view->image.format == s->tpsm &&
            view->image.width == w && view->image.height == h) {
            view->image.source = s_Blocks[s->tbp0].source;
            attachModTexture(&view->image);
            return &view->image;
        }
    }
    pixels = malloc(bytes);
    if (!pixels) {
        return NULL;
    }
    packed = texturePacked(image) + start * 256;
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
    view->image = (Texture){ s_Blocks[s->tbp0].source, w, h, s->tpsm, bytes, pixels, NULL, ++s_Serial, 0, 0, NULL, 0, 0 };
    attachModTexture(&view->image);
    s_Decoded++;
    return &view->image;
}
