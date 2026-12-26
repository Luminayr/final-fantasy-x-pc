/* Writes a picture as a PNG file, without compression. */
#include "gs.h"
#include <stdio.h>
#include <stdlib.h>

static u32 crc(u32 c, const u8 *p, size_t n)
{
    int k;

    for (; n; n--) {
        c ^= *p++;
        for (k = 0; k < 8; k++) {
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1)));
        }
    }
    return c;
}

static void big(u8 *p, u32 v)
{
    p[0] = (u8)(v >> 24), p[1] = (u8)(v >> 16), p[2] = (u8)(v >> 8), p[3] = (u8)v;
}

/* data has 8 bytes of room in front of it and 4 behind it */
static int chunk(FILE *f, const char *type, u8 *data, size_t size)
{
    int i;

    big(data - 8, (u32)size);
    for (i = 0; i < 4; i++) {
        data[i - 4] = (u8)type[i];
    }
    big(data + size, ~crc(~0u, data - 4, size + 4));
    return fwrite(data - 8, 1, size + 12, f) == size + 12;
}

int pngWritePixels(const char *path, const u32 *pixels, int width, int height, int stride)
{
    static const u8 signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
    size_t row = (size_t)width * 3 + 1, bytes = 2 + (row + 5) * height + 4, at = 0;
    u8 *raw, *data, head[8 + 13 + 4], end[12];
    u32 a = 1, b = 0;
    int x, y, ok;
    FILE *f;

    if (width <= 0 || height <= 0 || row > 0xFFFF || !(raw = malloc(bytes + 12))) {
        return -1;
    }
    data = raw + 8;
    data[at++] = 0x78;
    data[at++] = 0x01;
    for (y = 0; y < height; y++) {      /* one stored block per row */
        const u32 *from = pixels + (size_t)y * stride;
        size_t start;

        data[at++] = y == height - 1;
        data[at++] = (u8)row, data[at++] = (u8)(row >> 8), data[at++] = (u8)~row, data[at++] = (u8)(~row >> 8);
        start = at;
        data[at++] = 0;
        for (x = 0; x < width; x++) {
            data[at++] = (u8)from[x], data[at++] = (u8)(from[x] >> 8), data[at++] = (u8)(from[x] >> 16);
        }
        for (; start < at; start++) {
            a = (a + data[start]) % 65521;
            b = (b + a) % 65521;
        }
    }
    big(data + at, b << 16 | a);
    at += 4;
    big(head + 8, (u32)width);
    big(head + 12, (u32)height);
    head[16] = 8, head[17] = 2, head[18] = head[19] = head[20] = 0;
    f = fopen(path, "wb");
    ok = f && fwrite(signature, 1, 8, f) == 8 && chunk(f, "IHDR", head + 8, 13) && chunk(f, "IDAT", data, at) && chunk(f, "IEND", end + 8, 0);
    if (f && fclose(f) != 0) {
        ok = 0;
    }
    free(raw);
    return ok ? 0 : -1;
}

int pngWrite(const char *path, const FfxPicture *picture)
{
    return pngWritePixels(path, picture->pixels, picture->width, picture->height, FFX_PICTURE_WIDTH);
}
