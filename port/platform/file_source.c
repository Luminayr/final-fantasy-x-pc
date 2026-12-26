/* A texture points into a decoded file. Keep its identity when the game's heaps compact. */
#include "file_source.h"
#include "platform.h"
#include <stdint.h>
#include <stdlib.h>

typedef struct File {
    uintptr_t begin, end;
    FfxFileSource source;
    int staged;
} File;

static File *s_Files;
static unsigned s_Count, s_Capacity;

static void addFile(File file)
{
    if (s_Count == s_Capacity) {
        s_Capacity = s_Capacity ? 2 * s_Capacity : 128;
        s_Files = realloc(s_Files, s_Capacity * sizeof(File));
        if (!s_Files) {
            ffxFatal("no memory for file sources");
        }
    }
    s_Files[s_Count++] = file;
}

void ffxFilesForget(const void *data, unsigned size)
{
    uintptr_t first = (uintptr_t)data, end = first + size;

    if (end <= first) {
        return;
    }
    for (unsigned i = s_Count; i--;) {
        File old = s_Files[i];

        if (old.begin < end && first < old.end) {
            s_Files[i] = s_Files[--s_Count];
            /* Animated palettes can replace just two strips of a staged row. */
            if (old.staged && old.begin < first) {
                addFile((File){ old.begin, first, old.source, 1 });
            }
            if (old.staged && end < old.end) {
                addFile((File){ end, old.end, old.source, 1 });
            }
        }
    }
}

static void remember(const void *data, unsigned size, FfxFileSource source, int staged)
{
    uintptr_t first = (uintptr_t)data;

    if (!data || !size || first + size < first) {
        return;
    }
    ffxFilesForget(data, size);
    if (staged && source.group < 0 && source.group != FFX_FILE_EXECUTABLE) {
        return;
    }
    addFile((File){ first, first + size, source, staged });
}

void ffxExecutableData(const void *data, unsigned size, unsigned offset)
{
    remember(data, size, (FfxFileSource){ FFX_FILE_EXECUTABLE, 0, offset }, 0);
}

void ffxFileLoaded(const void *data, unsigned size, int group, int file)
{
    remember(data, size, (FfxFileSource){ group, file, 0 }, 0);
}

void ffxFileStage(const void *to, const void *from, unsigned size)
{
    FfxFileSource source = { -1, -1, 0 };

    ffxFileSource(from, size, &source);
    remember(to, size, source, 1);
}

void ffxPaletteGenerated(const void *colors, unsigned size, const void *key)
{
    FfxFileSource source = { -1, -1, 0 };

    ffxFileSpan(key, &source);
    remember(colors, size, source, 1);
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

unsigned ffxFileSpan(const void *data, FfxFileSource *source)
{
    uintptr_t at = (uintptr_t)data;

    for (unsigned i = s_Count; i--;) {
        const File *f = &s_Files[i];

        if (at >= f->begin && at < f->end) {
            *source = f->source;
            if (!f->staged) {
                source->offset += (unsigned)(at - f->begin);
            }
            return (unsigned)(f->end - at);
        }
    }
    return 0;
}

int ffxFileSource(const void *data, unsigned size, FfxFileSource *source)
{
    FfxFileSource part;

    if (!size || ffxFileSpan(data, &part) < size) {
        return 0;
    }
    *source = part;
    return 1;
}
