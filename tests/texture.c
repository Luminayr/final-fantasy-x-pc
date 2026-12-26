/* Complete page uploads can be shared. Smaller edits must reach the pixel writer. */
#include "texture.h"
#include <stdlib.h>
#include <string.h>

void ffxFatal(const char *format, ...) { abort(); }

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "line %d: %s\n", __LINE__, #test); return 1; } } while (0)

int main(void)
{
    static u8 data[8208], copy[8208];
    u8 *pixels = data + 16;
    int reuse;
    Texture *a, *b;
    GsState state = { .tbp0 = 96, .tbw0 = 2, .tw = 7, .th = 6, .tpsm = PSMT8 };

    ffxFileLoaded(data, sizeof(data), 28, 20);
    a = textureImage(pixels, 128, 64, PSMT8, 2, 8192, &reuse);
    CHECK(a && !reuse && a->bytes == 8192);
    CHECK(a->source.group == 28 && a->source.file == 20 && a->source.offset == 16);
    textureBind(a, 96);
    CHECK(textureBound(&state) == a);
    textureOverwrite(127);
    CHECK(!textureBound(&state));
    textureBind(a, 96);
    textureBind(a, 97);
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
