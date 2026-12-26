/* The PAL streams mix progressive pictures and pairs of fields, with no picture coding extension.
 * Detect combs in the original Y plane, before the GS adds subtitles. See docs/RENDERER.md. */
#include "gs.h"
#include "movie_display.h"
#include "../platform/platform.h"
#include <stdlib.h>

typedef struct MovieBuffer {
    u32 count;
    int width, height, interlaced, topFirst;
} MovieBuffer;

static MovieBuffer s_Buffers[GS_PAGES];

/* An isolated edge or thin line is not enough. Require alternating light/dark over five
 * lines, with more contrast between fields than variation within either field. */
static int combed(const u8 *block)
{
    int i, hits = 0;

    for (i = 32; i < 224; i++) {
        int v = block[i], a = block[i - 16], b = block[i + 16];
        int tolerance = 8 + abs(block[i - 32] - v) + abs(block[i + 32] - v) + abs(a - b);

        if ((v - a) * (v - b) > tolerance * tolerance && ++hits == 8) {
            return 1;
        }
    }
    return 0;
}

void ffxMovieUpload(const void *blocks, int columns, int rows, int y, int first)
{
    /* Retain every fourth column to compare the two possible field orders across pictures.
     * Previous even lines nearer current odd lines means bottom field first. */
    static u8 previous[FFX_PICTURE_WIDTH / 4 * FFX_PICTURE_HEIGHT];
    static int votes, topFirst, lastColumns, lastRows;
    static u32 lastCount;
    const u8 *p = blocks;
    int i, j, k, areas = 0, distance[2] = { 0, 0 };
    MovieBuffer *buffer;

    if (!frontModule() || columns <= 0 || columns > FFX_PICTURE_WIDTH / 16 ||
        rows <= 0 || rows > FFX_PICTURE_HEIGHT / 16 || (y != 0 && y != rows * 16)) {
        return;
    }
    if (first || columns != lastColumns || rows != lastRows || ffxVsyncCount - lastCount > 4) {
        votes = topFirst = 0;
        first = 1;
    }
    for (i = 0; i < columns * rows; i++, p += 384) {
        u8 *prev = previous + i * 64;

        if (areas < 2) {
            areas += combed(p);
        }
        for (j = 1; j < 15; j++) {
            for (k = 0; k < 4; k++) {
                int at = j * 16 + k * 4;
                int v = prev[j * 4 + k];

                distance[j & 1] += abs(v - p[at - 16]) + abs(v - p[at + 16]);
                prev[j * 4 + k] = p[at];
            }
        }
    }
    if (!first) {
        int margin = (distance[0] + distance[1]) / 40;

        if (distance[0] + margin < distance[1] && votes < 2) {
            votes++;
        } else if (distance[1] + margin < distance[0] && votes > -2) {
            votes--;
        }
        if (abs(votes) == 2) {
            topFirst = votes < 0;
        }
    }
    lastCount = ffxVsyncCount;
    lastRows = rows;
    lastColumns = columns;
    /* 32-bit storage, 8192 bytes per GS page. The other buffer can still be on screen. */
    buffer = &s_Buffers[y * columns * 16 / 2048];
    *buffer = (MovieBuffer){ lastCount, columns * 16, rows * 16, areas >= 2, topFirst };
}

int gsMovieField(const FfxDisplayState *d, unsigned int csr)
{
    const MovieBuffer *buffer = &s_Buffers[d->dispfb2 & 511];

    if ((d->smode2 & 3) != 1 || (d->pmode & 3) != 2 || !buffer->interlaced ||
        ffxVsyncCount - buffer->count > 4 || (d->dispfb2 >> 9 & 63) * 64 != buffer->width ||
        (d->display2 >> 44 & 2047) + 1 != buffer->height) {
        return 0;
    }
    /* The PAL swap makes the new buffer visible at CSR.FIELD=0. */
    return 1 + (((csr >> 13) & 1) == buffer->topFirst);
}
