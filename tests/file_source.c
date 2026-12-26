#include "file_source.h"
#include <stdio.h>
#include <stdlib.h>

void ffxFatal(const char *format, ...) { abort(); }

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "line %d: %s\n", __LINE__, #test); return 1; } } while (0)

int main(void)
{
    unsigned char data[4096] = { 0 };
    FfxFileSource source;

    for (int i = 0; i < 256; i++) {
        ffxFileLoaded(data + 16 * i, 16, 29, i);
    }
    CHECK(ffxFileSource(data + 19, 13, &source));
    CHECK(source.group == 29 && source.file == 1 && source.offset == 3);
    CHECK(!ffxFileSource(data + 19, 14, &source));
    CHECK(!ffxFileSource(data, 0, &source));
    CHECK(!ffxFileSource(data + sizeof(data), 1, &source));

    ffxFilesMove(data + 8, data, 32);
    CHECK(!ffxFileSource(data, 1, &source));
    CHECK(ffxFileSource(data + 8, 16, &source) && source.file == 0);
    CHECK(ffxFileSource(data + 31, 9, &source) && source.file == 1 && source.offset == 7);
    CHECK(!ffxFileSource(data + 40, 1, &source));
    CHECK(ffxFileSource(data + 48, 1, &source) && source.file == 3);

    ffxFilesMove(data, data + 8, 32);
    ffxFileLoaded(data + 12, 12, 30, 2);
    CHECK(!ffxFileSource(data, 1, &source));
    CHECK(!ffxFileSource(data + 24, 1, &source));
    CHECK(ffxFileSource(data + 16, 8, &source) && source.group == 30 && source.file == 2 && source.offset == 4);
    ffxFilesForget(data + 20, 1);
    CHECK(!ffxFileSource(data + 16, 1, &source));
    ffxFilesForget(data, sizeof(data));
    CHECK(!ffxFileSource(data + 4095, 1, &source));
    ffxFileLoaded(data, 256, 19, 235);
    ffxFileStage(data + 512, data + 32, 128);
    ffxFileStage(data + 640, data + 160, 96);
    ffxFilesForget(data, 256);
    CHECK(ffxFileSource(data + 600, 1, &source) && source.group == 19 && source.file == 235 && source.offset == 32);
    CHECK(!ffxFileSource(data + 512, 224, &source));
    CHECK(ffxFileSource(data + 640, 96, &source) && source.offset == 160);
    ffxFileLoaded(data, 256, 19, 236);
    ffxFileStage(data + 544, data + 128, 32);
    CHECK(ffxFileSpan(data + 512, &source) == 32 && source.file == 235);
    CHECK(ffxFileSpan(data + 544, &source) == 32 && source.file == 236 && source.offset == 128);
    CHECK(ffxFileSpan(data + 576, &source) == 64 && source.file == 235 && source.offset == 32);
    CHECK(!ffxFileSource(data + 512, 128, &source));
    ffxFilesForget(data, 256);
    ffxFileStage(data + 640, data, 96);
    CHECK(!ffxFileSource(data + 640, 96, &source));
    ffxFilesForget(data, sizeof(data));
    ffxExecutableData(data + 32, 96, 1234);
    CHECK(ffxFileSource(data + 48, 80, &source) && source.group == FFX_FILE_EXECUTABLE && source.offset == 1250);
    CHECK(!ffxFileSource(data + 48, 81, &source));
    ffxPaletteGenerated(data + 128, 1024, data + 96);
    CHECK(ffxFileSource(data + 128, 1024, &source) && source.group == FFX_FILE_EXECUTABLE && source.offset == 1298);
    ffxFilesForget(data, sizeof(data));
    return 0;
}
