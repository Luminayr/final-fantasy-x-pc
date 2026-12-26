/* A texture and its selected palette have separate lifetimes. */
#include "gs.h"
#include "file_source.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>

FfxOptions ffxOptions;
unsigned int ffxVsyncCount;
void ffxFatal(const char *format, ...) { abort(); }

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "line %d: %s\n", __LINE__, #test); return 1; } } while (0)

int main(int argc, char **argv)
{
    static u8 file[8192 + 2048], saved[65536];
    GsState s = { .flags = GS_TEXTURE | GS_INDEXED, .tbp0 = 96, .tbw0 = 2, .tw = 7, .th = 6, .tpsm = PSMT8 };
    GsPrim p = { 0 };
    FILE *f;
    char line[256];

    CHECK(argc == 2);
    ffxOptions.textureList = argv[1];
    ffxOptions.textureAt = 10;
    materialBegin();
    ffxFileLoaded(file, sizeof(file), 29, 530);
    materialUpload(file, 8192, PSMT8, 96, 2, 0, 0, 128, 0, 8192);
    materialUpload(file + 8192, 1024, PSMCT32, 64, 1, 0, 0, 16, 0, 256);
    materialClut(0, PSMCT32, 64, 1, 0, 0);
    materialDraw(&s, &p, 0, 1);
    /* Changing the upload alone must not change the palette already loaded. */
    materialUpload(file + 9216, 1024, PSMCT32, 64, 1, 0, 0, 16, 0, 256);
    ffxVsyncCount = 10;
    materialDraw(&s, &p, 0, 1);
    materialStore(saved, 96);
    materialUpload(file + 8192, 1024, PSMCT32, 96, 1, 0, 0, 16, 0, 256);
    materialUpload(saved, sizeof(saved), PSMCT32, 96, 8, 0, 0, 512, 0, 16384);
    ffxVsyncCount++;
    materialDraw(&s, &p, 0, 1);
    materialClut(0, PSMCT32, 64, 1, 0, 0);
    materialDraw(&s, &p, 0, 1);
    saved[1]++;
    materialUpload(saved, sizeof(saved), PSMCT32, 96, 8, 0, 0, 512, 0, 16384);
    materialDraw(&s, &p, 0, 1);
    materialEnd();
    f = fopen(argv[1], "r");
    CHECK(f && fgets(line, sizeof(line), f));
    CHECK(fgets(line, sizeof(line), f) && !strcmp(line, "10\t128\t64\t19\t0\t29/530@0\t29/530@8192\t0\n"));
    CHECK(fgets(line, sizeof(line), f) && !strcmp(line, "11\t128\t64\t19\t0\t29/530@0\t29/530@9216\t0\n"));
    CHECK(fgets(line, sizeof(line), f) && !strcmp(line, "11\t128\t64\t19\t0\tunknown\t29/530@9216\t0\n"));
    CHECK(!fgets(line, sizeof(line), f) && feof(f));
    fclose(f);
    CHECK(!remove(argv[1]));
    return 0;
}
