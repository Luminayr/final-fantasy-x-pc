/* Identify the inputs of a draw, including the palette actually selected by CLD.
 * Only --list-textures keeps this history. A GS column is 64 bytes. The high
 * byte can contain a separate indexed picture above a 24-bit target. */
#include "gs.h"
#include "file_source.h"
#include "ffx/gs_env.h"
#include "../platform/platform.h"
#include <stdlib.h>
#include <string.h>

enum { UNKNOWN = -1, TARGET = -2, NONE = -3, FRAME_COPY = -5 };
typedef struct Column {
    FfxFileSource low, high;
} Column;

typedef struct Material {
    FfxFileSource image, palette;
    u32 w, h, psm, level, csa;
} Material;

/* The menu saves and restores thirteen strips of the texture area. */
enum { STRIP = 65536, STRIPS = 13 };
typedef struct Saved {
    const void *where;
    u8 data[STRIP];
    Column columns[STRIP / 64];
} Saved;
static Saved *s_Saved;
static u32 s_Next;
static Column s_Columns[GS_WORDS / 16];
static FfxFileSource s_Clut[512];
static Material *s_List;
static unsigned s_Count, s_Capacity;
static FILE *s_File;

static Column *column(u32 format, u32 bp, u32 bw, u32 x, u32 y)
{
    return &s_Columns[gsPixelAddress(format, bp, bw, x & 2047, y & 2047) / 128];
}

static int highByte(u32 format)
{
    return format == PSMT8H || format == PSMT4HL || format == PSMT4HH;
}

static FfxFileSource origin(u32 format, u32 bp, u32 bw, u32 x, u32 y)
{
    Column *c = column(format, bp, bw, x, y);

    return highByte(format) ? c->high : c->low;
}

void materialBegin(void)
{
    s_File = fopen(ffxOptions.textureList, "w");
    if (!s_File) {
        ffxFatal("cannot open texture list %s", ffxOptions.textureList);
    }
    memset(s_Columns, 0xFF, sizeof(s_Columns));
    memset(s_Clut, 0xFF, sizeof(s_Clut));
    fprintf(s_File, "vsync\twidth\theight\tpsm\tlevel\timage\tpalette\tcsa\n");
}

void materialEnd(void)
{
    if (s_File) {
        int error = ferror(s_File);

        if (fclose(s_File) || error) {
            fprintf(stderr, "ffx: error writing %s\n", ffxOptions.textureList);
        }
        s_File = NULL;
    }
    free(s_Saved);
    s_Saved = NULL;
    free(s_List);
    s_List = NULL;
    s_Count = s_Capacity = 0;
}

void materialStore(const void *data, u32 bp)
{
    Saved *slot = NULL;

    if (!s_Saved) {
        s_Saved = calloc(STRIPS, sizeof(Saved));
        if (!s_Saved) {
            ffxFatal("no memory for saved texture sources");
        }
    }
    for (u32 i = 0; i < STRIPS; i++) {
        if (s_Saved[i].where == data) {
            slot = &s_Saved[i];
            break;
        }
    }
    if (!slot) {
        slot = &s_Saved[s_Next++ % STRIPS];
    }
    slot->where = data;
    memcpy(slot->data, data, STRIP);
    memcpy(slot->columns, &s_Columns[bp * 4], sizeof(slot->columns));
}

/* Local copies, including the screen copy used by effects, read the old pixels. */
void materialCopy(u64 buf, u64 pos, u32 w, u32 h)
{
    Column *old = malloc(sizeof(s_Columns));

    if (!old) {
        ffxFatal("no memory for local texture copy");
    }
    memcpy(old, s_Columns, sizeof(s_Columns));
    for (u32 y = 0; y < h; y++) {
        for (u32 x = 0; x < w; x++) {
            Column *src = column(buf >> 24 & 63, buf & 0x3FFF, buf >> 16 & 63, (u32)pos + x, (u32)(pos >> 16) + y);
            Column *dst = column(buf >> 56 & 63, buf >> 32 & 0x3FFF, buf >> 48 & 63, (u32)(pos >> 32) + x, (u32)(pos >> 48) + y);

            *dst = old[src - s_Columns];
        }
    }
    free(old);
}

void materialUpload(const u8 *data, u32 length, u32 format, u32 bp, u32 bw, u32 x, u32 y, u32 w, u32 start, u32 pixels)
{
    u32 bits = gsBitsPerPixel(format);
    FfxFileSource source;
    u32 end = 0;

    if (s_Saved && format == PSMCT32 && bw == 8 && w == 512 && !x && !y && !start &&
        pixels == STRIP / 4 && bp <= GS_BLOCKS - STRIP / 256) {
        for (u32 i = 0; i < STRIPS; i++) {
            const Saved *slot = &s_Saved[i];

            if (slot->where == data && !memcmp(data, slot->data, STRIP)) {
                memcpy(&s_Columns[bp * 4], slot->columns, sizeof(slot->columns));
                return;
            }
        }
    }
    for (u32 i = 0; i < pixels;) {
        u32 at = i * bits / 8, u = (start + i) % w, v = (start + i) / w;
        Column *c = column(format, bp, bw, x + u, y + v);

        if (at >= end) {
            u32 span = ffxFileSpan(data + at, &source);

            if (!span) {
                source = (FfxFileSource){ UNKNOWN, 0, 0 };
                span = length - at;
            }
            end = at + span;
        }
        if (!highByte(format)) {
            c->low = source;
        }
        if (bits != 24) {
            c->high = source;
        }
        /* Eight aligned pixels stay in the same column for every input format. */
        i += w - u >= 8 && (x + u) % 8 == 0 && (end - at) * 8 >= bits * 8 ? 8 : 1;
    }
}

void materialClut(u32 index, u32 format, u32 bp, u32 bw, u32 x, u32 y)
{
    s_Clut[index] = origin(format, bp, bw, x, y);
    if (format < 2) {
        s_Clut[index + 256] = s_Clut[index];
    }
}

static void name(FfxFileSource source)
{
    if (source.group == FFX_FILE_EXECUTABLE) {
        fprintf(s_File, "SCES_504.90@%u", source.offset);
    } else if (source.group == FRAME_COPY) {
        fputs("frame-copy-unwritten", s_File);
    } else if (source.group >= 0) {
        fprintf(s_File, "%d/%d@%u", source.group, source.file, source.offset);
    } else {
        fputs(source.group == TARGET ? "target" : source.group == NONE ? "-" : "unknown", s_File);
    }
}

static void list(Material m)
{
    for (unsigned i = s_Count; i--;) {
        if (!memcmp(&s_List[i], &m, sizeof(m))) {
            return;
        }
    }
    if (s_Count == s_Capacity) {
        s_Capacity = s_Capacity ? 2 * s_Capacity : 128;
        s_List = realloc(s_List, s_Capacity * sizeof(Material));
        if (!s_List) {
            ffxFatal("no memory for texture list");
        }
    }
    s_List[s_Count++] = m;
    fprintf(s_File, "%u\t%u\t%u\t%u\t%u\t", ffxVsyncCount, m.w, m.h, m.psm, m.level);
    name(m.image);
    fputc('\t', s_File);
    name(m.palette);
    fprintf(s_File, "\t%u\n", m.csa);
}

static void target(const GsPrim *p, u32 format, u32 bp, u32 bw, u32 mask)
{
    FfxFileSource source = { TARGET, 0, 0 };

    if (format == PSMCT24 || format == PSMZ24) {
        mask |= 0xFF000000;
    }
    for (int y = p->y0 / gsScale; y * gsScale < p->y1; y++) {
        for (int x = p->x0 / gsScale; x * gsScale < p->x1; x = (x | 7) + 1) {
            Column *c = column(format, bp, bw, x, y);

            if (~mask & 0xFFFFFF) {
                c->low = source;
            }
            if (~mask & 0xFF000000) {
                c->high = source;
            }
        }
    }
}

void materialDraw(const GsState *s, const GsPrim *p, u32 key, int first)
{
    if (first && (s->flags & GS_TEXTURE) && ffxVsyncCount >= ffxOptions.textureAt) {
        Material m = { .psm = s->tpsm, .palette = { NONE, 0, 0 } };

        if (s->flags & GS_INDEXED) {
            m.csa = (key >> 13) & ((key >> 8 & 15) < 2 ? 15 : 31);
            m.palette = s_Clut[m.csa * 16];
        }
        for (u32 i = 0; i <= (s->mmin >= 2 ? s->mxl : 0); i++) {
            m.level = i;
            m.w = 1u << (s->tw > i ? s->tw - i : 0);
            m.h = 1u << (s->th > i ? s->th - i : 0);
            m.image = origin(m.psm, (&s->tbp0)[i], (&s->tbw0)[i], 0, 0);
            /* op_oef2_tex0_get can request the frame copy even before the
             * first draw to it. Keep this distinct from an observed write. */
            if (m.image.group == UNKNOWN && !i && s->tbp0 == OP_FRAME_COPY_BASE &&
                m.psm == PSMCT16S && m.w == OP_FRAME_WIDTH && m.h == 512 && s->tbw0 == 8) {
                m.image = (FfxFileSource){ FRAME_COPY, 0, 0 };
            }
            list(m);
        }
    }
    target(p, s->fpsm, s->fbp, s->fbw, s->fbmsk);
    if (s->flags & GS_Z_WRITE) {
        target(p, s->zpsm, s->zbp, s->fbw, 0);
    }
}
