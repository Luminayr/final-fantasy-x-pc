/* Complete page uploads can be shared. Smaller edits must reach the pixel writer. */
#include "texture.h"
#include <stdlib.h>
#include <string.h>

void ffxFatal(const char *format, ...) { abort(); }

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "line %d: %s\n", __LINE__, #test); return 1; } } while (0)

static int packedImage(u32 format, u32 w, u32 h)
{
    static u8 data[32768];
    const Texture *image;

    for (u32 i = 0; i < sizeof(data); i++) {
        data[i] = (u8)(i ^ (i >> 7));
    }
    image = textureImage(data, w, h, format, w / 64, sizeof(data));
    CHECK(image && image->bytes == sizeof(data));
    CHECK(textureImage(data, w, h, format, w / 64, sizeof(data)) == image);
    memcpy(gsMemory, texturePacked(image), image->bytes);
    for (u32 y = 0; y < h; y++) {
        for (u32 x = 0; x < w; x++) {
            u32 i = y * w + x, expected;

            if (format == PSMCT32) {
                memcpy(&expected, data + i * 4, 4);
            } else if (format == PSMCT16 || format == PSMCT16S) {
                expected = 0;
                memcpy(&expected, data + i * 2, 2);
            } else if (format == PSMT8) {
                expected = data[i];
            } else {
                expected = data[i / 2] >> ((i & 1) * 4) & 15;
            }
            CHECK(gsReadPixel(format, 0, w / 64, x, y) == expected);
        }
    }
    textureClear();
    return 0;
}

static int indexedViews(void)
{
    static u8 upload[16384], file[sizeof(upload) + 32];
    GsState s = { .tbp0 = 96, .tbw0 = 2, .tw = 7, .th = 6, .tpsm = PSMT8 };
    const Texture *first, *second;
    Texture *parent;

    ffxFileLoaded(file, sizeof(file), 19, 40);
    ffxFileStage(upload, file + 16, 8192);
    ffxFileStage(upload + 8192, file + 8224, 8192);
    parent = textureImage(upload, 64, 64, PSMCT32, 1, sizeof(upload));
    CHECK(parent);
    for (unsigned i = 0; i < sizeof(upload); i++) {
        parent->packed[i] = (u8)(i ^ (i >> 7));
    }
    parent->packedReady = 1;
    memcpy(gsMemory, parent->packed, sizeof(upload));
    textureBind(parent, 96, upload);
    first = textureView(&s);
    CHECK(first && first->source.file == 40 && first->source.offset == 16);
    CHECK(textureView(&s) == first);
    for (u32 y = 0; y < 64; y++) {
        for (u32 x = 0; x < 128; x++) {
            CHECK(first->pixels[y * 128 + x] == gsReadPixel(PSMT8, 0, 2, x, y));
        }
    }
    s.tpsm = PSMT4;
    s.th = 7;
    s.tbp0 = 128;
    second = textureView(&s);
    CHECK(second && second->source.offset == 8224 && second->serial != first->serial);
    for (u32 y = 0; y < 128; y++) {
        for (u32 x = 0; x < 128; x++) {
            CHECK((second->pixels[y * 64 + x / 2] >> ((x & 1) * 4) & 15) == gsReadPixel(PSMT4, 32, 2, x, y));
        }
    }
    textureOverwrite(159);
    CHECK(!textureView(&s));
    s.tbp0 = 96;
    CHECK(textureView(&s));
    textureClear();
    ffxFilesForget(file, sizeof(file));
    ffxFilesForget(upload, sizeof(upload));
    return 0;
}

static int patchedTiles(void)
{
    static u8 upload[8192];
    u32 data[64], mask[64];
    u32 formats[] = { PSMCT32, PSMCT16, PSMCT16S, PSMT4, PSMT8, PSMT8H, PSMT4HL, PSMT4HH };
    FfxFileSource upper = { 17, 15, 64 }, lower = { 19, 40, 128 };
    const Texture *tile, *parent;
    u64 serial;

    for (u32 i = 0; i < sizeof(upload); i++) {
        upload[i] = (u8)(i ^ (i >> 7));
    }
    parent = textureImage(upload, 64, 32, PSMCT32, 1, sizeof(upload));
    CHECK(parent);
    textureBind(parent, 5, upload);
    memcpy(gsMemory + 5 * 64, texturePacked(parent), sizeof(upload));
    tile = textureTile(5, PSMT8H);
    CHECK(tile);
    serial = tile->serial;
    for (u32 i = 0; i < 64; i++) {
        data[i] = (i & 15) << 28;
        mask[i] = 0xF0000000;
        gsMemory[5 * 64 + i] = (gsMemory[5 * 64 + i] & ~mask[i]) | data[i];
    }
    texturePatch(5, data, mask, upper);
    for (u32 i = 0; i < 64; i++) {
        data[i] = i * 0x10203;
        mask[i] = 0xFFFFFF;
        gsMemory[5 * 64 + i] = (gsMemory[5 * 64 + i] & ~mask[i]) | data[i];
    }
    texturePatch(5, data, mask, lower);
    texturePatch(36, data, NULL, lower);
    memcpy(gsMemory + 36 * 64, data, sizeof(data));
    for (u32 f = 0; f < sizeof(formats) / sizeof(formats[0]); f++) {
        tile = textureTile(5, formats[f]);
        CHECK(tile && tile->serial != serial && textureTile(5, formats[f]) == tile);
        CHECK(tile->source.file == (f < 5 ? lower.file : upper.file));
        for (u32 y = 0; y < tile->height; y++) {
            for (u32 x = 0; x < tile->width; x++) {
                u32 i = y * tile->width + x;
                u32 bits = gsBitsPerPixel(formats[f]), c = 0;

                if (bits == 4) {
                    c = tile->pixels[i / 2] >> ((i & 1) * 4) & 15;
                } else {
                    memcpy(&c, tile->pixels + i * (bits / 8), bits / 8);
                }
                CHECK(c == gsReadPixel(formats[f], 5, tile->width / 64, x, y));
            }
        }
    }
    serial = tile->serial;
    texturePatch(36, data, NULL, lower);
    tile = textureTile(5, PSMT4HH);
    CHECK(tile && tile->serial == serial);
    textureBind(parent, 5, upload);
    tile = textureTile(5, PSMT4HH);
    CHECK(tile && tile->serial != serial);
    textureClear();
    CHECK(!textureTile(5, PSMT8));
    return 0;
}

static int suspendedImages(void)
{
    static u8 data[8192];
    GsState s = { .tbp0 = 0, .tbw0 = 1, .tw = 6, .th = 5, .tpsm = PSMCT32 };
    GsPages drawn = { { 1 } }, upper = { 0 };
    u32 words[64], mask[64];
    const Texture *a = textureImage(data, 64, 32, PSMCT32, 1, sizeof(data));

    CHECK(a);
    textureBind(a, 0, data);
    textureBind(a, 32, data);
    CHECK(textureBound(&s) == a);
    CHECK(textureTile(0, PSMT8));
    u32 value;
    CHECK(textureReadWord(0, NULL, &value) && value == 0);
    CHECK(!textureReadWord(63, drawn.bits, &value));
    CHECK(textureReadWord(2048, drawn.bits, &value) && value == 0);
    textureSuspend(&drawn, &upper);
    CHECK(!textureBound(&s) && !textureTile(0, PSMT8));
    CHECK(textureTile(0, PSMT8H));
    s.tbp0 = 32;
    CHECK(textureBound(&s) == a);
    textureSuspend(&drawn, &drawn);
    CHECK(!textureTile(0, PSMT8H));
    for (u32 i = 0; i < 64; i++) {
        words[i] = 0xAB000000;
        mask[i] = 0xF0000000;
    }
    for (u32 i = 0; i < 32; i++) {
        texturePatch(i, words, mask, (FfxFileSource){ 17, 1, 0 });
    }
    CHECK(!textureTile(0, PSMT4HL) && !textureTile(0, PSMT8H));
    a = textureTile(0, PSMT4HH);
    CHECK(a && a->pixels[0] == 0xAA);
    CHECK(!textureReadWord(1, NULL, &value));
    texturePatch(0, words, NULL, (FfxFileSource){ 17, 1, 0 });
    CHECK(textureReadWord(1, NULL, &value) && value == 0xAB000000);
    textureClear();
    return 0;
}

static int wrappedTransfers(void)
{
    GsPages read = { 0 }, expected = { 0 };

    gsTransferPages(&read, PSMCT32, 32, 8, 2047, 2046, 3, 5);
    for (u32 y = 2046; y < 2051; y++) {
        for (u32 x = 2047; x < 2050; x++) {
            u32 page = gsPixelAddress(PSMCT32, 32, 8, x & 2047, y & 2047) / 16384;

            expected.bits[page / 64] |= 1ull << (page % 64);
        }
    }
    CHECK(!memcmp(&read, &expected, sizeof(read)));
    return 0;
}

static int deferredPages(void)
{
    static u8 data[16384];
    GsPages read = { 0 };
    Texture *a = textureImage(data, 128, 128, PSMT8, 2, sizeof(data));
    Texture *b = textureImage(data, 128, 64, PSMT8, 2, sizeof(data));

    CHECK(a && b);
    memset(a->packed, 17, 8192);
    memset(a->packed + 8192, 34, 8192);
    a->packedReady = 1;
    memset(b->packed, 51, 8192);
    b->packedReady = 1;
    memset(gsMemory, 0, 3 * 8192);
    textureDefer(a, 0);
    textureDefer(b, 0);
    read.bits[0] = 2;
    textureRestore(&read);
    CHECK(gsMemory[0] == 0 && gsMemory[2048] == 0x22222222);
    gsMemory[2048] = 1;
    textureRestore(NULL);
    CHECK(gsMemory[0] == 0x33333333 && gsMemory[2048] == 1);
    textureDefer(a, 1);
    textureClear();
    CHECK(gsMemory[2048] == 0x11111111 && gsMemory[4096] == 0x22222222);
    return 0;
}

int main(void)
{
    static u8 data[8208], copy[8208];
    u8 *pixels = data + 16;
    Texture *a, *b;
    u64 serial;
    GsState state = { .tbp0 = 96, .tbw0 = 2, .tw = 7, .th = 6, .tpsm = PSMT8 };

    CHECK(!textureTile(0, PSMCT32));
    CHECK(!packedImage(PSMCT32, 128, 64));
    CHECK(!packedImage(PSMCT16, 128, 128));
    CHECK(!packedImage(PSMCT16S, 128, 128));
    CHECK(!packedImage(PSMT8, 256, 128));
    CHECK(!packedImage(PSMT4, 256, 256));
    CHECK(!indexedViews());
    CHECK(!patchedTiles());
    CHECK(!suspendedImages());
    CHECK(!deferredPages());
    CHECK(!wrappedTransfers());
    ffxFileLoaded(data, sizeof(data), 28, 20);
    a = textureImage(pixels, 128, 64, PSMT8, 2, 8192);
    CHECK(a && a->bytes == 8192);
    CHECK(a->source.group == 28 && a->source.file == 20 && a->source.offset == 16);
    textureBind(a, 96, pixels);
    CHECK(textureBound(&state) == a);
    textureOverwrite(127);
    CHECK(!textureBound(&state));
    textureBind(a, 96, pixels);
    textureBind(a, 97, pixels);
    CHECK(!textureBound(&state));
    state.tbp0 = 97;
    CHECK(textureBound(&state) == a);
    state.tpsm = PSMT4;
    CHECK(!textureBound(&state));
    state.tpsm = PSMT8;
    memset(a->packed, 42, a->bytes);
    a->packedReady = 1;
    ffxFilesMove(copy, data, sizeof(data));
    b = textureImage(copy + 16, 128, 64, PSMT8, 2, 8192);
    CHECK(b == a && b->packed[8191] == 42);
    copy[8207] = 1;
    b = textureImage(copy + 16, 128, 64, PSMT8, 2, 8192);
    CHECK(b && b != a && a->pixels[8191] == 0 && b->pixels[8191] == 1);
    copy[8207] = 0;
    CHECK(textureImage(copy + 16, 128, 64, PSMT8, 2, 8192) == a);
    ffxFileLoaded(copy, sizeof(copy), 29, 20);
    b = textureImage(copy + 16, 128, 64, PSMT8, 2, 8192);
    CHECK(b && b != a && b->source.group == 29);
    serial = b->serial;
    CHECK(!textureImage(pixels, 128, 64, PSMT8, 2, 8191));
    CHECK(!textureImage(pixels, 128, 64, PSMT8, 4, 8192));
    CHECK(!textureImage(pixels, 128, 32, PSMT8, 2, 8192));
    CHECK(!textureImage(pixels, 128, 64, PSMT8H, 2, 8192));
    b = textureImage(pixels, 128, 128, PSMT4, 2, 8192);
    CHECK(b && b->serial > serial);
    serial = b->serial;
    b = textureImage(pixels, 64, 32, PSMCT32, 1, 8192);
    CHECK(b && b->serial > serial);
    for (unsigned i = 0; i < 300; i++) {
        ffxFileLoaded(data, sizeof(data), 30, i);
        serial = b->serial;
        b = textureImage(pixels, 128, 64, PSMT8, 2, 8192);
        CHECK(b && b->serial > serial && b->source.group == 30 && b->source.file == (int)i);
    }
    CHECK(!textureBound(&state));
    const Texture *tile = textureTile(97, PSMT8);
    CHECK(tile && tile->source.group == 28 && tile->source.file == 20 && tile->source.offset == 16);
    for (u32 i = 0; i < 8192; i++) {
        CHECK(tile->pixels[i] == 42);
    }
    serial = b->serial;
    textureClear();
    b = textureImage(pixels, 128, 64, PSMT8, 2, 8192);
    CHECK(b && b->serial > serial);
    textureClear();
    return 0;
}
