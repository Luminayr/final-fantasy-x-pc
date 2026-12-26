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
    return 0;
}
