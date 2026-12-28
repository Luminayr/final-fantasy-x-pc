/* True 3D View-Space geometry capture for maps and characters (bypassing PS2 GS projection). */
#include "scene3d.h"
#include "../platform/platform.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { SCENE3D_MAX_TRIS = 262144 };

static float *s_Pos;
static Scene3dVertAttr *s_Attrs;
static uint32_t s_TriCap;
static Scene3dFrame s_Frame;

static int invert4x4(float out[16], const float m[16])
{
    double inv[16], det;

    inv[0]  =  m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
    inv[4]  = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
    inv[8]  =  m[4]*m[9]*m[15]  - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
    inv[12] = -m[4]*m[9]*m[14]  + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];

    inv[1]  = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
    inv[5]  =  m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
    inv[9]  = -m[0]*m[9]*m[15]  + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
    inv[13] =  m[0]*m[9]*m[14]  - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];

    inv[2]  =  m[1]*m[6]*m[15]  - m[1]*m[7]*m[14]  - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7]  - m[13]*m[3]*m[6];
    inv[6]  = -m[0]*m[6]*m[15]  + m[0]*m[7]*m[14]  + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7]  + m[12]*m[3]*m[6];
    inv[10] =  m[0]*m[5]*m[15]  - m[0]*m[7]*m[13]  - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7]  - m[12]*m[3]*m[5];
    inv[14] = -m[0]*m[5]*m[14]  + m[0]*m[6]*m[13]  + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6]  + m[12]*m[2]*m[5];

    inv[3]  = -m[1]*m[6]*m[11]  + m[1]*m[7]*m[10]  + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7]   + m[9]*m[3]*m[6];
    inv[7]  =  m[0]*m[6]*m[11]  - m[0]*m[7]*m[10]  - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7]   - m[8]*m[3]*m[6];
    inv[11] = -m[0]*m[5]*m[11]  + m[0]*m[7]*m[9]   + m[4]*m[1]*m[11] - m[4]*m[3]*m[9]  - m[8]*m[1]*m[7]   + m[8]*m[3]*m[5];
    inv[15] =  m[0]*m[5]*m[10]  - m[0]*m[6]*m[9]   - m[4]*m[1]*m[10] + m[4]*m[2]*m[9]  + m[8]*m[1]*m[6]   - m[8]*m[2]*m[5];

    det = (double)m[0]*inv[0] + (double)m[1]*inv[4] + (double)m[2]*inv[8] + (double)m[3]*inv[12];
    if (fabs(det) < 1e-18) {
        return 0;
    }
    det = 1.0 / det;
    for (int i = 0; i < 16; i++) {
        out[i] = (float)(inv[i] * det);
    }
    return 1;
}

static void matMul4x4(float out[16], const float a[16], const float b[16])
{
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            out[c * 4 + r] = a[0 * 4 + r] * b[c * 4 + 0] +
                             a[1 * 4 + r] * b[c * 4 + 1] +
                             a[2 * 4 + r] * b[c * 4 + 2] +
                             a[3 * 4 + r] * b[c * 4 + 3];
        }
    }
}

static void transformPt(float out[3], const float m[16], const float p[3])
{
    out[0] = m[0] * p[0] + m[4] * p[1] + m[8]  * p[2] + m[12];
    out[1] = m[1] * p[0] + m[5] * p[1] + m[9]  * p[2] + m[13];
    out[2] = m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14];
}

static int ensureCap(uint32_t need)
{
    if (need > SCENE3D_MAX_TRIS) {
        return 0;
    }
    if (need <= s_TriCap) {
        return 1;
    }
    uint32_t cap = s_TriCap ? s_TriCap * 2 : 16384;
    while (cap < need) {
        cap *= 2;
    }
    if (cap > SCENE3D_MAX_TRIS) {
        cap = SCENE3D_MAX_TRIS;
    }
    float *np = realloc(s_Pos, (size_t)cap * 9 * sizeof(float));
    Scene3dVertAttr *na = realloc(s_Attrs, (size_t)cap * sizeof(*s_Attrs));
    if (!np || !na) {
        return 0;
    }
    s_Pos = np;
    s_Attrs = na;
    s_TriCap = cap;
    s_Frame.positions = s_Pos;
    s_Frame.attrs = s_Attrs;
    return 1;
}

void scene3dBeginFrame(void)
{
    s_Frame.triCount = 0;
    s_Frame.mapTriCount = 0;
    s_Frame.chrTriCount = 0;
    s_Frame.hasProj = 0;
    s_Frame.hasLight = 0;
    s_Frame.pointLightCount = 0;
    s_Frame.lightDir[0] = 0.35f;
    s_Frame.lightDir[1] = -0.82f; /* FFX view space has Y pointing down in many cameras */
    s_Frame.lightDir[2] = -0.45f;
    s_Frame.lightColor[0] = 1.0f;
    s_Frame.lightColor[1] = 0.96f;
    s_Frame.lightColor[2] = 0.90f;
}

void scene3dAddPointLight(const float pos[3], const float color[3], float radius, float intensity)
{
    if (!pos || !color || intensity <= 0.05f || radius <= 1.0f) {
        return;
    }
    if (!isfinite(pos[0]) || !isfinite(pos[1]) || !isfinite(pos[2])) {
        return;
    }
    /* Cluster nearby emissive meshes into a single smooth point light */
    for (uint32_t i = 0; i < s_Frame.pointLightCount; i++) {
        Scene3dPointLight *pl = &s_Frame.pointLights[i];
        float dx = pl->pos[0] - pos[0];
        float dy = pl->pos[1] - pos[1];
        float dz = pl->pos[2] - pos[2];
        if (dx * dx + dy * dy + dz * dz < 55.0f * 55.0f) {
            float w = intensity / (pl->intensity + intensity);
            pl->pos[0] += (pos[0] - pl->pos[0]) * w;
            pl->pos[1] += (pos[1] - pl->pos[1]) * w;
            pl->pos[2] += (pos[2] - pl->pos[2]) * w;
            pl->color[0] = fmaxf(pl->color[0], color[0]);
            pl->color[1] = fmaxf(pl->color[1], color[1]);
            pl->color[2] = fmaxf(pl->color[2], color[2]);
            pl->intensity = fminf(2.4f, pl->intensity + intensity * 0.25f);
            if (radius > pl->radius) pl->radius = radius;
            return;
        }
    }
    if (s_Frame.pointLightCount < SCENE3D_MAX_POINT_LIGHTS) {
        Scene3dPointLight *pl = &s_Frame.pointLights[s_Frame.pointLightCount++];
        pl->pos[0] = pos[0]; pl->pos[1] = pos[1]; pl->pos[2] = pos[2];
        pl->color[0] = color[0]; pl->color[1] = color[1]; pl->color[2] = color[2];
        pl->radius = radius;
        pl->intensity = intensity;
    }
}

void scene3dSetProjection(const float proj[16])
{
    if (!proj) {
        return;
    }
    float inv[16];
    if (invert4x4(inv, proj)) {
        memcpy(s_Frame.proj, proj, sizeof(s_Frame.proj));
        memcpy(s_Frame.invProj, inv, sizeof(s_Frame.invProj));
        s_Frame.hasProj = 1;
    }
}

void scene3dSetLight(const float dir[3], const float color[3])
{
    static float s_SmoothDir[3] = { 0.35f, -0.82f, -0.45f };
    static float s_SmoothCol[3] = { 1.0f, 0.96f, 0.90f };
    static int s_HasSmooth;

    if (!dir || !color) {
        return;
    }
    float len = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    if (len > 1e-4f) {
        float nx = dir[0] / len, ny = dir[1] / len, nz = dir[2] / len;
        if (!s_HasSmooth) {
            s_SmoothDir[0] = nx; s_SmoothDir[1] = ny; s_SmoothDir[2] = nz;
            s_SmoothCol[0] = color[0]; s_SmoothCol[1] = color[1]; s_SmoothCol[2] = color[2];
            s_HasSmooth = 1;
        } else {
            /* Smooth light direction between frames so rotating characters never cause shadow flicker */
            float dot = nx * s_SmoothDir[0] + ny * s_SmoothDir[1] + nz * s_SmoothDir[2];
            float alpha = (dot < 0.3f) ? 1.0f : 0.08f; /* snap on camera cut, smooth otherwise */
            s_SmoothDir[0] += (nx - s_SmoothDir[0]) * alpha;
            s_SmoothDir[1] += (ny - s_SmoothDir[1]) * alpha;
            s_SmoothDir[2] += (nz - s_SmoothDir[2]) * alpha;
            float sl = sqrtf(s_SmoothDir[0]*s_SmoothDir[0] + s_SmoothDir[1]*s_SmoothDir[1] + s_SmoothDir[2]*s_SmoothDir[2]);
            if (sl > 1e-4f) { s_SmoothDir[0] /= sl; s_SmoothDir[1] /= sl; s_SmoothDir[2] /= sl; }
            s_SmoothCol[0] += (color[0] - s_SmoothCol[0]) * alpha;
            s_SmoothCol[1] += (color[1] - s_SmoothCol[1]) * alpha;
            s_SmoothCol[2] += (color[2] - s_SmoothCol[2]) * alpha;
        }
        s_Frame.lightDir[0] = s_SmoothDir[0];
        s_Frame.lightDir[1] = s_SmoothDir[1];
        s_Frame.lightDir[2] = s_SmoothDir[2];
        s_Frame.lightColor[0] = s_SmoothCol[0];
        s_Frame.lightColor[1] = s_SmoothCol[1];
        s_Frame.lightColor[2] = s_SmoothCol[2];
        s_Frame.hasLight = 1;
    }
}

static void pushTri(const float v0[3], const float v1[3], const float v2[3],
                    const float color[4], uint32_t matFlags)
{
    if (!ensureCap(s_Frame.triCount + 1)) {
        return;
    }
    /* Reject NaN/Inf or degenerate triangles */
    float e1[3] = { v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2] };
    float e2[3] = { v2[0] - v0[0], v2[1] - v0[1], v2[2] - v0[2] };
    float nx = e1[1] * e2[2] - e1[2] * e2[1];
    float ny = e1[2] * e2[0] - e1[0] * e2[2];
    float nz = e1[0] * e2[1] - e1[1] * e2[0];
    float len2 = nx * nx + ny * ny + nz * nz;
    if (!(len2 > 1e-10f) || !isfinite(len2)) {
        return;
    }
    float invLen = 1.0f / sqrtf(len2);
    uint32_t idx = s_Frame.triCount++;
    float *p = s_Pos + (size_t)idx * 9;
    p[0] = v0[0]; p[1] = v0[1]; p[2] = v0[2];
    p[3] = v1[0]; p[4] = v1[1]; p[5] = v1[2];
    p[6] = v2[0]; p[7] = v2[1]; p[8] = v2[2];

    Scene3dVertAttr *a = &s_Attrs[idx];
    a->normal[0] = nx * invLen;
    a->normal[1] = ny * invLen;
    a->normal[2] = nz * invLen;
    a->matFlags = matFlags;
    a->color[0] = color[0];
    a->color[1] = color[1];
    a->color[2] = color[2];
    a->color[3] = color[3];
}

void scene3dAddMapTriangles(const float *localPos4, const float *rgba4, uint32_t triCount,
                            const float viewMat[16], int isEnvMapped, int isTranslucent,
                            int isAdditive, uint32_t animation)
{
    static unsigned int s_LastFrame = ~0u;

    if (!ffxOptions.raytracing || !localPos4 || !viewMat || !triCount) {
        return;
    }
    if (ffxFrameCount != s_LastFrame) {
        scene3dBeginFrame();
        s_LastFrame = ffxFrameCount;
    }
    float emitPos[3] = { 0, 0, 0 };
    float emitCol[3] = { 0, 0, 0 };
    uint32_t emitCount = 0;

    for (uint32_t t = 0; t < triCount; t++) {
        uint32_t base = t * 3;
        float v0[3], v1[3], v2[3];
        transformPt(v0, viewMat, localPos4 + (base + 0) * 4);
        transformPt(v1, viewMat, localPos4 + (base + 1) * 4);
        transformPt(v2, viewMat, localPos4 + (base + 2) * 4);

        float col[4] = { 0.7f, 0.7f, 0.7f, 1.0f };
        if (rgba4) {
            const float *c0 = rgba4 + (base + 0) * 4;
            const float *c1 = rgba4 + (base + 1) * 4;
            const float *c2 = rgba4 + (base + 2) * 4;
            for (int k = 0; k < 4; k++) {
                float avg = (c0[k] + c1[k] + c2[k]) * (1.0f / 3.0f);
                col[k] = fminf(1.0f, fmaxf(0.0f, avg * (1.0f / 128.0f)));
            }
        }
        float e1[3] = { v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2] };
        float e2[3] = { v2[0] - v0[0], v2[1] - v0[1], v2[2] - v0[2] };
        float nx = e1[1] * e2[2] - e1[2] * e2[1];
        float ny = e1[2] * e2[0] - e1[0] * e2[2];
        float nz = e1[0] * e2[1] - e1[1] * e2[0];
        float len = sqrtf(nx * nx + ny * ny + nz * nz);
        float absNy = (len > 1e-5f) ? (fabsf(ny) / len) : 0.0f;

        float cx = (v0[0] + v1[0] + v2[0]) * (1.0f / 3.0f);
        float cy = (v0[1] + v1[1] + v2[1]) * (1.0f / 3.0f);
        float cz = (v0[2] + v1[2] + v2[2]) * (1.0f / 3.0f);
        float camDist2 = cx * cx + cy * cy + cz * cz;
        int isFarSky = (camDist2 > 1400.0f * 1400.0f);

        uint32_t flags = SCENE3D_MAT_OPAQUE;
        float maxC = fmaxf(col[0], fmaxf(col[1], col[2]));
        float minC = fminf(col[0], fminf(col[1], col[2]));
        float sat = maxC > 0.01f ? (maxC - minC) / maxC : 0.0f;

        if (isFarSky) {
            /* Skybox dome / distant backdrop: never treat as reflective floor or shadow receiver */
            flags |= SCENE3D_MAT_NO_SHADOW;
        } else if (isAdditive && maxC > 0.35f) {
            flags |= SCENE3D_MAT_EMISSIVE | SCENE3D_MAT_NO_SHADOW;
            emitPos[0] += cx;
            emitPos[1] += cy;
            emitPos[2] += cz;
            emitCol[0] += col[0];
            emitCol[1] += col[1];
            emitCol[2] += col[2];
            emitCount++;
        } else if (isEnvMapped || animation == 5u) {
            /* Env-mapped crystal/ice/metal OR UV-scrolling water surface */
            flags |= SCENE3D_MAT_REFLECTIVE;
        } else if (isTranslucent && absNy > 0.55f) {
            /* Translucent horizontal water / ice / polished planes */
            flags |= SCENE3D_MAT_REFLECTIVE;
        } else if (absNy > 0.94f && camDist2 < 520.0f * 520.0f) {
            /* Flat polished floor (temple marble, flat stone) — never dirt hills or sky domes */
            flags |= SCENE3D_MAT_FLOOR;
        }
        /* Also catch bright saturated glowing crystals/runes even if non-additive */
        if (!isAdditive && maxC > 0.85f && sat > 0.42f && triCount <= 24) {
            flags |= SCENE3D_MAT_EMISSIVE;
            emitPos[0] += (v0[0] + v1[0] + v2[0]) * (1.0f / 3.0f);
            emitPos[1] += (v0[1] + v1[1] + v2[1]) * (1.0f / 3.0f);
            emitPos[2] += (v0[2] + v1[2] + v2[2]) * (1.0f / 3.0f);
            emitCol[0] += col[0];
            emitCol[1] += col[1];
            emitCol[2] += col[2];
            emitCount++;
        }
        uint32_t before = s_Frame.triCount;
        pushTri(v0, v1, v2, col, flags);
        if (s_Frame.triCount > before) {
            s_Frame.mapTriCount++;
        }
    }
    if (emitCount > 0) {
        float inv = 1.0f / (float)emitCount;
        emitPos[0] *= inv; emitPos[1] *= inv; emitPos[2] *= inv;
        emitCol[0] *= inv; emitCol[1] *= inv; emitCol[2] *= inv;
        float strength = fmaxf(emitCol[0], fmaxf(emitCol[1], emitCol[2]));
        if (strength > 0.20f) {
            scene3dAddPointLight(emitPos, emitCol, 340.0f, fminf(2.6f, strength * 2.1f));
        }
    }
}

/* Matches SgExpandedVertex layout: 3 x float[4] = { uv, normal, position } (48 bytes) */
typedef struct Scene3dChrVert {
    float uv[4];
    float normal[4];
    float pos[4];
} Scene3dChrVert;

void scene3dAddCharacterMesh(const void *expandedVerts, uint32_t count, int isList,
                             const float screenMat[16], const float matColor[4],
                             const float lightDirMat[16], const float lightColMat[16])
{
    if (!ffxOptions.raytracing || !expandedVerts || !screenMat || count < 3 || !s_Frame.hasProj) {
        return;
    }
    /* Recover local -> View Space matrix directly via invProj * screenMat */
    float localToView[16];
    matMul4x4(localToView, s_Frame.invProj, screenMat);

    /* Extract the strongest directional scene light from FFX's DrawLights into View Space */
    if (!s_Frame.hasLight && lightDirMat && lightColMat) {
        int best = -1;
        float bestLum = 0.05f;
        for (int li = 0; li < 3; li++) {
            float r = lightColMat[li * 4 + 0];
            float g = lightColMat[li * 4 + 1];
            float b = lightColMat[li * 4 + 2];
            float lum = r * 0.3f + g * 0.59f + b * 0.11f;
            if (lum > bestLum) {
                bestLum = lum;
                best = li;
            }
        }
        if (best >= 0) {
            /* lightDirMat rows 0..2 store the 3 local light directions */
            float lx = lightDirMat[0 * 4 + best];
            float ly = lightDirMat[1 * 4 + best];
            float lz = lightDirMat[2 * 4 + best];
            /* Transform direction by upper 3x3 of localToView */
            float vx = localToView[0] * lx + localToView[4] * ly + localToView[8]  * lz;
            float vy = localToView[1] * lx + localToView[5] * ly + localToView[9]  * lz;
            float vz = localToView[2] * lx + localToView[6] * ly + localToView[10] * lz;
            float vdir[3] = { vx, vy, vz };
            float vcol[3] = {
                fminf(1.2f, fmaxf(0.2f, lightColMat[best * 4 + 0])),
                fminf(1.2f, fmaxf(0.2f, lightColMat[best * 4 + 1])),
                fminf(1.2f, fmaxf(0.2f, lightColMat[best * 4 + 2])),
            };
            scene3dSetLight(vdir, vcol);
        }
    }

    const Scene3dChrVert *verts = (const Scene3dChrVert *)expandedVerts;
    float col[4] = {
        matColor ? fminf(1.0f, fmaxf(0.0f, matColor[0] * (1.0f / 128.0f))) : 0.8f,
        matColor ? fminf(1.0f, fmaxf(0.0f, matColor[1] * (1.0f / 128.0f))) : 0.8f,
        matColor ? fminf(1.0f, fmaxf(0.0f, matColor[2] * (1.0f / 128.0f))) : 0.8f,
        1.0f,
    };

    if (isList) {
        for (uint32_t i = 0; i + 2 < count; i += 3) {
            float v0[3], v1[3], v2[3];
            transformPt(v0, localToView, verts[i + 0].pos);
            transformPt(v1, localToView, verts[i + 1].pos);
            transformPt(v2, localToView, verts[i + 2].pos);
            uint32_t before = s_Frame.triCount;
            pushTri(v0, v1, v2, col, SCENE3D_MAT_CHARACTER);
            if (s_Frame.triCount > before) s_Frame.chrTriCount++;
        }
    } else {
        /* Triangle strip with strip lengths stored in uv[3] (as uint32_t count) */
        uint32_t i = 0;
        while (i < count) {
            uint32_t stripLen = 0;
            memcpy(&stripLen, &verts[i].uv[3], sizeof(stripLen));
            if (stripLen < 3 || i + stripLen > count) {
                /* Fallback: treat remaining as one strip */
                stripLen = count - i;
                if (stripLen < 3) break;
            }
            for (uint32_t j = 0; j + 2 < stripLen; j++) {
                uint32_t i0 = i + j;
                uint32_t i1 = (j & 1) ? (i + j + 2) : (i + j + 1);
                uint32_t i2 = (j & 1) ? (i + j + 1) : (i + j + 2);
                float v0[3], v1[3], v2[3];
                transformPt(v0, localToView, verts[i0].pos);
                transformPt(v1, localToView, verts[i1].pos);
                transformPt(v2, localToView, verts[i2].pos);
                uint32_t before = s_Frame.triCount;
                pushTri(v0, v1, v2, col, SCENE3D_MAT_CHARACTER);
                if (s_Frame.triCount > before) s_Frame.chrTriCount++;
            }
            i += stripLen;
        }
    }
}

const Scene3dFrame *scene3dGetFrame(void)
{
    return &s_Frame;
}
