#ifndef FFX_FILE_SOURCE_H
#define FFX_FILE_SOURCE_H

/* File numbers are relative to the disc group. Offsets refer to decoded bytes. */
typedef struct FfxFileSource {
    int group, file;
    unsigned offset;
} FfxFileSource;

enum { FFX_FILE_EXECUTABLE = -4 };
void ffxExecutableData(const void *data, unsigned size, unsigned offset);
void ffxFileLoaded(const void *data, unsigned size, int group, int file);
/* A staged image may have been reordered. Any part names the start of the source image. */
void ffxFileStage(const void *to, const void *from, unsigned size);
/* The resource describes a gradient. Its key is smaller than the generated palette. */
void ffxPaletteGenerated(const void *colors, unsigned size, const void *key);
void ffxFilesForget(const void *data, unsigned size);
void ffxFilesMove(const void *to, const void *from, unsigned size);
unsigned ffxFileSpan(const void *data, FfxFileSource *source);
int ffxFileSource(const void *data, unsigned size, FfxFileSource *source);

#endif
