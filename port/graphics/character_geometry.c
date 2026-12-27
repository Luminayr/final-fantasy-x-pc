/* Character surfaces. Strips carry the length of each run in the first texture vector. */
#include "character_geometry.h"
#include "geometry.h"
#include "ffx_features.h"

static F4 light(const CharacterPass *pass, F4 normal)
{
    F4 strength = direction(pass->directions, normal);

    for (int i = 0; i < 3; i++) {
        strength[i] = fmaxf(0, strength[i]);
    }
    strength[3] = 1;
    F4 colour = finite4(transform(pass->colours, strength)) * finite4(pass->material);

    for (int i = 0; i < 3; i++) {
        colour[i] = fminf(255, fmaxf(0, colour[i]));
    }
    colour[3] = pass->material[3];
    return convertToInt(colour, 0);
}

static int clipped(CharacterHistory *history, F4 v)
{
    v = finite4(v);
    float w = fabsf(v[3]);
    u32 bits = (v[0] > w) | (v[0] < -w) << 1 | (v[1] > w) << 2 | (v[1] < -w) << 3 | (v[2] > w) << 4 | (v[2] < -w) << 5;

    history->clip = (history->clip << 6 | bits) & 0xFFFFFF;
    return (history->clip & 0x3FFFF) != 0;
}

static int backFacing(CharacterHistory *history, F4 v, int reverse)
{
    F4 a = finite4(history->second) - finite4(history->first);
    F4 b = finite4(v) - finite4(history->first);
    float area = b[0] * a[1] - a[0] * b[1];

    history->first = history->second;
    history->second = v;
    if (ffxFeatures.fixFpuClamp && isnan(area)) {
        return 0;
    }
    return !!signbit(area) != reverse;
}

static u32 runLength(const CharacterMesh *mesh, u32 start, CharacterHistory *history)
{
    if (mesh->list) {
        return mesh->count;
    }
    u32 count = ((I4)mesh->vertices[start * 3])[3] & 0xFFFF;

    if (!count || count > mesh->count - start) {
        ffxFatal("character strip of %u at %u exceeds %u vertices", count, start, mesh->count);
    }
    history->clip = 0xFFF;      /* the first two vertices cannot complete a triangle */
    return count;
}

void characterSurface(F4 *out, const CharacterMesh *mesh, const CharacterPass *pass, CharacterHistory *history)
{
    u64 mode = setMode();

    for (u32 start = 0; start < mesh->count;) {
        u32 count = runLength(mesh, start, history);

        for (u32 i = 0; i < count; i++) {
            const F4 *v = mesh->vertices + (start + i) * 3;
            F4 screen = transform(pass->screen, v[2]);
            F4 p = finite4(screen) * geometryQuotient(1, screen[3]);
            if (ffxFeatures.fixFpuClamp) {
                p = safeFinite4(p);
            }
            float fog = 255 + finite1(screen[3]) * pass->fog[0];
            int reject = clipped(history, transform(pass->clip, v[2]));

            p[3] = fmaxf(pass->fog[1], fminf(255, fog));
            if (pass->cull && backFacing(history, p, !mesh->list && !(i & 1))) {
                reject = 1;
            }
            out[0] = v[0];
            out[1] = light(pass, v[1]);
            out[2] = (F4)((I4)convertToInt(p, 4) | (I4){ 0, 0, 0, reject ? 0x8000 : 0 });
            out += 3;
        }
        start += count;
    }
    restoreMode(mode);
}

void characterShadow(F4 *out, const CharacterMesh *mesh, const F4 *screen, const F4 *clip, CharacterHistory *history)
{
    u64 mode = setMode();

    for (u32 start = 0; start < mesh->count;) {
        u32 count = runLength(mesh, start, history);

        for (u32 i = 0; i < count; i++) {
            const F4 *v = mesh->vertices + (start + i) * 3;
            F4 s = transform(screen, v[2]);
            F4 p = finite4(s) * geometryQuotient(1, s[3]);
            if (ffxFeatures.fixFpuClamp) {
                p = safeFinite4(p);
            }

            p[3] = 255;
            I4 position = (I4)convertToInt(p, 4);
            if (clipped(history, transform(clip, v[2]))) {
                position[3] = 0x8000;
            }
            out[0] = v[0];
            out[1] = (F4)position;
            out += 2;
        }
        start += count;
    }
    restoreMode(mode);
}

void characterSpecular(F4 *out, const CharacterMesh *mesh, const CharacterSpecular *pass, const F4 *surface, CharacterHistory *history)
{
    u64 mode = setMode();

    for (u32 i = 0; i < mesh->count; i++) {
        const F4 *v = mesh->vertices + i * 3;
        F4 n = finite4(v[1]), eye = finite4(v[2]) - finite4(pass->eye);
        F4 s = transform(pass->screen, v[2]);
        float q = geometryQuotient(1, s[3]);
        F4 product = n * finite4(pass->light);
        float weight = (product[0] + product[1] + product[2]) * pass->light[3];
        F4 d = finite4(eye);
        double x = d[0], y = d[1], z = d[2], length2 = x * x + y * y + z * z;
        float scale = length2 ? finite1((float)(1.0 / sqrt(length2))) : 3.40282347e+38f;
        F4 reflected = d * scale - n * weight;
        F4 uv = direction(pass->basis, reflected) * pass->eye[3] + SPLAT(0.5f);

        uv[2] = 1;
        uv[3] = 0;
        out[0] = uv * q;
        out[1] = pass->colour;
        out[2] = blend(convertToInt(finite4(s) * q, 4), surface[i * 3 + 2], W);
        out += 3;
        history->second = eye;
    }
    restoreMode(mode);
}
