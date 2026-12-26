/* A texture points into a decoded file. Keep its identity when the game's heaps compact. */
#include "file_source.h"
#include "platform.h"
#include <stdint.h>
#include <stdlib.h>

typedef struct File {
    uintptr_t begin, end;
    int group, file;
} File;

static File *s_Files;
static unsigned s_Count, s_Capacity;

void ffxFilesForget(const void *data, unsigned size)
{
    uintptr_t first = (uintptr_t)data, end = first + size;

    if (end <= first) {
        return;
    }
    for (unsigned i = s_Count; i--;) {
        if (s_Files[i].begin < end && first < s_Files[i].end) {
            s_Files[i] = s_Files[--s_Count];
        }
    }
}

void ffxFileLoaded(const void *data, unsigned size, int group, int file)
{
    uintptr_t first = (uintptr_t)data;

    if (!data || !size || first + size < first) {
        return;
    }
    ffxFilesForget(data, size);
    if (s_Count == s_Capacity) {
        s_Capacity = s_Capacity ? 2 * s_Capacity : 128;
        s_Files = realloc(s_Files, s_Capacity * sizeof(File));
        if (!s_Files) {
            ffxFatal("no memory for file sources");
        }
    }
    s_Files[s_Count++] = (File){ first, first + size, group, file };
}

/* Source and destination can overlap. A partially overwritten file is no longer a reliable source. */
void ffxFilesMove(const void *to, const void *from, unsigned size)
{
    uintptr_t src = (uintptr_t)from, dst = (uintptr_t)to;

    if (src == dst || !size || src + size < src || dst + size < dst) {
        return;
    }
    for (unsigned i = s_Count; i--;) {
        File *f = &s_Files[i];

        if (src <= f->begin && f->end <= src + size) {
            f->begin = dst + (f->begin - src);
            f->end = dst + (f->end - src);
        } else if ((f->begin < dst + size && dst < f->end) || (f->begin < src + size && src < f->end)) {
            s_Files[i] = s_Files[--s_Count];
        }
    }
}

int ffxFileSource(const void *data, unsigned size, FfxFileSource *source)
{
    uintptr_t at = (uintptr_t)data;

    for (unsigned i = s_Count; i--;) {
        const File *f = &s_Files[i];

        if (at >= f->begin && at < f->end && size && size <= f->end - at) {
            *source = (FfxFileSource){ f->group, f->file, (unsigned)(at - f->begin) };
            return 1;
        }
    }
    return 0;
}
