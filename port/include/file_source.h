#ifndef FFX_FILE_SOURCE_H
#define FFX_FILE_SOURCE_H

/* File numbers are relative to the disc group. Offsets refer to decoded bytes. */
typedef struct FfxFileSource {
    int group, file;
    unsigned offset;
} FfxFileSource;

void ffxFileLoaded(const void *data, unsigned size, int group, int file);
void ffxFilesForget(const void *data, unsigned size);
void ffxFilesMove(const void *to, const void *from, unsigned size);
int ffxFileSource(const void *data, unsigned size, FfxFileSource *source);

#endif
