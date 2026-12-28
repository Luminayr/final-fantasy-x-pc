/* Decode the mesh records stored in a PAL map. The material and the compressed
 * attributes live together in the file, including the optional animation stream. */
#include "draw.h"
#include "map_geometry.h"
#include "interp.h"
#include "scene3d.h"
#include "../platform/platform.h"
#include <math.h>

/* Optional camera matrix smoother with automatic cut detection (disabled by default). */
static void smoothCameraMatrix(F4 out[4], const F4 in[4])
{
    static F4 prev[4];
    static int valid;
    static unsigned int lastFrame;

    if (!ffxOptions.cameraSmooth) {
        memcpy(out, in, sizeof(F4) * 4);
        valid = 0;
        return;
    }
    if (!valid) {
        memcpy(prev, in, sizeof(F4) * 4);
        memcpy(out, in, sizeof(F4) * 4);
        lastFrame = ffxFrameCount;
        valid = 1;
        return;
    }
    /* Detect camera cuts via rotation/translation delta so scene cuts snap immediately. */
    float rotDiff = 0.0f, transDiff = 0.0f;
    for (int col = 0; col < 3; col++) {
        for (int row = 0; row < 3; row++) {
            float d = in[col][row] - prev[col][row];
            rotDiff += d * d;
        }
    }
    for (int row = 0; row < 3; row++) {
        float d = in[3][row] - prev[3][row];
        transDiff += d * d;
    }
    if (rotDiff > 0.12f || transDiff > 1600.0f) {
        memcpy(prev, in, sizeof(F4) * 4);
        memcpy(out, in, sizeof(F4) * 4);
        lastFrame = ffxFrameCount;
        return;
    }
    /* Smooth only once per rendered frame so all map groups in a frame share the exact same camera. */
    const float alpha = 0.65f;
    if (ffxFrameCount != lastFrame) {
        for (int col = 0; col < 4; col++) {
            for (int row = 0; row < 4; row++) {
                prev[col][row] = prev[col][row] + (in[col][row] - prev[col][row]) * alpha;
            }
        }
        lastFrame = ffxFrameCount;
    }
    memcpy(out, prev, sizeof(F4) * 4);
}

enum { MAX_VERTICES = 3 * 28 };
typedef struct MapGroup {
    u32 header[10][4];
    F4 streams[4 * MAX_VERTICES];
} MapGroup;

static F4 vector(const void *data)
{
    F4 v;

    memcpy(&v, data, sizeof(v));
    return v;
}

static void submitGroup(const MapGroup *group, const MapMatrices *matrices, const MapPass *pass)
{
    const u32 (*h)[4] = group->header;
    u32 count = h[0][0] & 0xFFFF, animation = h[1][0] & 0xFFFF;
    u32 vertices = count * 3;
    MapVertex surface[MAX_VERTICES];
    MapMesh mesh = { count, animation, group->streams, group->streams + vertices, group->streams + 2 * vertices };

    if (!frontModule()) {
        return;
    }
    /* The first group can change the material. The following groups may reuse it. */
    static int s_LastAdditive;
    if (h[2][0] & 0x7FFF) {
        u32 nloop = h[2][0] & 0x7FFF;
        if (nloop > 4) nloop = 4;
        for (u32 ri = 0; ri < nloop; ri++) {
            u32 reg = h[3 + ri][2] & 0xFFu;
            if (reg == 0x42u || reg == 0x43u) {
                u32 alpha = h[3 + ri][0] & 0xFFu;
                /* PS2 additive blend: (Cs - 0) * C + Cd => a=0, b=2, d=1 */
                s_LastAdditive = ((alpha & 3u) == 0u && ((alpha >> 2) & 3u) == 2u && ((alpha >> 6) & 3u) == 1u);
            }
        }
        gifWrite(GIF_PATH2, h + 2, 5);
    }
    if (ffxOptions.raytracing) {
        u32 primBits = h[8][1] >> 15 & 0x7FF;
        int isTranslucent = (primBits & 0x40u) != 0u; /* PRIM.ABE */
        scene3dSetProjection((const float *)pass->projection);
        scene3dAddMapTriangles((const float *)mesh.position, (const float *)mesh.colour, count,
                               (const float *)matrices->view, pass->environment, isTranslucent,
                               isTranslucent && s_LastAdditive, mesh.animation);
    }
    mapProject(matrices, pass, &mesh, surface);
    gsDrawSurface(h[8][1] >> 15 & 0x7FF, surface, vertices, 1);
    geometryStats.triangles += count;
    if (((I4)pass->animation)[0] & 0xFFFF) {
        for (u32 first = 0; first < vertices; first += 3) {
            MapVertex polygon[MAP_POLYGON];
            int culled = 0;
            int n = mapClip(matrices, pass, &mesh, first, surface + first, polygon, &culled);

            if (n < 0) {
                ffxFatal("map polygon overflow");
            }
            if (n) {
                u32 primitive = h[9][1] >> 15 & 0x7FF;

                if (culled) {
                    gsWriteRegister(0, primitive);
                } else {
                    gsDrawSurface(primitive, polygon, n, 1);
                }
                geometryStats.clipped++;
            }
        }
    }
}

static const u32 *take(const u32 **cursor, const u32 *end, u32 words)
{
    const u32 *p = *cursor;

    if (end - p < words) {
        ffxFatal("truncated map node, expected %u more words", words);
    }
    *cursor += words;
    return p;
}

void drawMapMesh(const void *data, u32 bytes, const DrawMap *map)
{
    const u32 *p = data, *end = p + bytes / 4;
    MapGroup group;
    MapMatrices matrices;
    MapPass pass = {
        .centre = vector(map->centre), .scale = vector(map->scale), .fog = vector(map->fog),
        .animation = vector(map->animation), .tint = vector(map->tint), .bias = vector(map->bias),
        .bounds = vector(map->bounds), .projection = (const F4 *)map->screen, .cull = 0xA000
    };
    I4 row = { -1, -1, 0x1000, 0x3F800000 };
    u32 vertices = 0, attributes = 0, mask = 0;
    int ready = 0;

    while (p < end) {
        u32 code = *p++, kind = code >> 24 & 0x7F;
        u32 n = code >> 16 & 255, offset = code & 0x3FF;

        switch (kind) {
        case 0x00: case 0x01: case 0x05: case 0x10: case 0x11:
            break;
        case 0x14: {
            F4 cam[4];

            if (offset != 0 && offset != 2) {
                ffxFatal("map transform %u", offset);
            }
            pass.environment = offset == 2;
            pass.adjustColour = !pass.environment && (map->animation[1] & 0xFFFF);
            if (ffxOptions.interpolate) {
                ffxInterpRecordCamera(map->camera, ffxFrameCount);
            }
            smoothCameraMatrix(cam, (const F4 *)map->camera);
            mapMatrices(&matrices, pass.projection, cam, (const F4 *)map->local,
                        map->model, pass.environment ? (const F4 *)map->texture : NULL);
            ready = 1;
            break;
        }
        case 0x17:
            if (!ready || !vertices) {
                ffxFatal("map group without transform or header");
            }
            u32 animation = group.header[1][0] & 0xFFFF;
            u32 expected = animation == 1 || animation == 3 || animation == 4 ? 15 : 7;

            if ((attributes & expected) != expected) {
                ffxFatal("incomplete map group, animation %u, streams %X", animation, attributes);
            }
            submitGroup(&group, &matrices, &pass);
            vertices = attributes = 0;
            break;
        case 0x20:
            mask = *take(&p, end, 1);
            break;
        case 0x30:
            row = (I4)vector(take(&p, end, 4));
            break;
        case 0x50: case 0x51: {
            u32 size = code & 0xFFFF;

            gifWrite(GIF_PATH2, take(&p, end, size * 4), size);
            break;
        }
        case 0x70:
            if (n != 1 || offset != 4) {
                ffxFatal("unknown map culling field %08X", code);
            }
            pass.cull = *take(&p, end, 1) & 0xFFFF;
            break;
        case 0x6C:
            if (n != 10 || offset) {
                ffxFatal("unknown map header %08X", code);
            }
            memcpy(group.header, take(&p, end, 40), sizeof(group.header));
            vertices = (group.header[0][0] & 0xFFFF) * 3;
            if (!vertices || vertices > MAX_VERTICES || group.header[0][1] != 10) {
                ffxFatal("map group of %u vertices, offset %u", vertices, group.header[0][1]);
            }
            break;
        default: {
            if (!vertices || n != vertices || offset < 10 || (offset - 10) % n || offset - 10 >= 4 * n) {
                ffxFatal("map attribute range %08X", code);
            }
            attributes |= 1u << ((offset - 10) / n);
            F4 *out = group.streams + (offset - 10);

            if (kind == 0x6E) {
                const u8 *colour = (const u8 *)take(&p, end, n);

                for (u32 i = 0; i < n; i++, colour += 4) {
                    out[i] = (F4)(I4){ colour[0], colour[1], colour[2], colour[3] };
                }
            } else if (kind == 0x75 && mask == 0x50) {
                const s16 *st = (const s16 *)take(&p, end, n);

                for (u32 i = 0; i < n; i++, st += 2) {
                    out[i] = (F4)(I4){ st[0], st[1], row[2], row[3] };
                }
            } else if (kind == 0x78 && mask == 0x40) {
                const s32 *xyz = (const s32 *)take(&p, end, n * 3);

                for (u32 i = 0; i < n; i++, xyz += 3) {
                    out[i] = (F4)(I4){ xyz[0], xyz[1], xyz[2], row[3] };
                }
            } else {
                ffxFatal("unknown map attribute %08X mask %08X", code, mask);
            }
        }
        }
    }
}
