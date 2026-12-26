/* Complete page uploads can be shared. Smaller edits must reach the pixel writer. */
#include "texture.h"
#include <stdlib.h>
#include <string.h>

void ffxFatal(const char *format, ...) { abort(); }

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "line %d: %s\n", __LINE__, #test); return 1; } } while (0)

static int indexedViews(void)
{
    static u8 upload[16384], file[sizeof(upload) + 32];
    GsState s = { .tbp0 = 96, .tbw0 = 2, .tw = 7, .th = 6, .tpsm = PSMT8 };
    int reuse;
    const Texture *first, *second;
    Texture *parent;

    ffxFileLoaded(file, sizeof(file), 19, 40);
    ffxFileStage(upload, file + 16, 8192);
    ffxFileStage(upload + 8192, file + 8224, 8192);
    parent = textureImage(upload, 64, 64, PSMCT32, 1, sizeof(upload), &reuse);
    CHECK(parent && !reuse);
    for (unsigned i = 0; i < sizeof(upload); i++) {
        parent->packed[i] = (u8)(i ^ (i >> 7));
    }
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
    int reuse;
    GsPages read = { 0 };
    Texture *a = textureImage(data, 128, 128, PSMT8, 2, sizeof(data), &reuse);
    Texture *b = textureImage(data, 128, 64, PSMT8, 2, sizeof(data), &reuse);

    CHECK(a && b);
    memset(a->packed, 17, 8192);
    memset(a->packed + 8192, 34, 8192);
    memset(b->packed, 51, 8192);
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
    int reuse;
    Texture *a, *b;
    GsState state = { .tbp0 = 96, .tbw0 = 2, .tw = 7, .th = 6, .tpsm = PSMT8 };

    CHECK(!indexedViews());
    CHECK(!deferredPages());
    CHECK(!wrappedTransfers());
    ffxFileLoaded(data, sizeof(data), 28, 20);
    a = textureImage(pixels, 128, 64, PSMT8, 2, 8192, &reuse);
    CHECK(a && !reuse && a->bytes == 8192);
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
    ffxFilesMove(copy, data, sizeof(data));
    b = textureImage(copy + 16, 128, 64, PSMT8, 2, 8192, &reuse);
    CHECK(b == a && reuse && b->packed[8191] == 42);
    copy[8207] = 1;
    b = textureImage(copy + 16, 128, 64, PSMT8, 2, 8192, &reuse);
    CHECK(b && b != a && !reuse && a->pixels[8191] == 0 && b->pixels[8191] == 1);
    copy[8207] = 0;
    CHECK(textureImage(copy + 16, 128, 64, PSMT8, 2, 8192, &reuse) == a && reuse);
    ffxFileLoaded(copy, sizeof(copy), 29, 20);
    CHECK(textureImage(copy + 16, 128, 64, PSMT8, 2, 8192, &reuse) != a && !reuse);
    CHECK(!textureImage(pixels, 128, 64, PSMT8, 2, 8191, &reuse));
    CHECK(!textureImage(pixels, 128, 64, PSMT8, 4, 8192, &reuse));
    CHECK(!textureImage(pixels, 128, 32, PSMT8, 2, 8192, &reuse));
    CHECK(!textureImage(pixels, 128, 64, PSMT8H, 2, 8192, &reuse));
    CHECK(textureImage(pixels, 128, 128, PSMT4, 2, 8192, &reuse) && !reuse);
    CHECK(textureImage(pixels, 64, 32, PSMCT32, 1, 8192, &reuse) && !reuse);
    for (unsigned i = 0; i < 300; i++) {
        ffxFileLoaded(data, sizeof(data), 30, i);
        CHECK(textureImage(pixels, 128, 64, PSMT8, 2, 8192, &reuse) && !reuse);
    }
    CHECK(!textureBound(&state));
    textureClear();
    CHECK(textureImage(pixels, 128, 64, PSMT8, 2, 8192, &reuse) && !reuse);
    textureClear();
    return 0;
}
