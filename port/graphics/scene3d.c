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
    s_Frame.lightDir[0] = 0.35f;
    s_Frame.lightDir[1] = -0.82f; /* FFX view space has Y pointing down in many cameras */
    s_Frame.lightDir[2] = -0.45f;
    s_Frame.lightColor[0] = 1.0f;
    s_Frame.lightColor[1] = 0.96f;
    s_Frame.lightColor[2] = 0.90f;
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
    if (!dir || !color) {
        return;
    }
    float len = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    if (len > 1e-4f) {
        s_Frame.lightDir[0] = dir[0] / len;
        s_Frame.lightDir[1] = dir[1] / len;
        s_Frame.lightDir[2] = dir[2] / len;
        s_Frame.lightColor[0] = color[0];
        s_Frame.lightColor[1] = color[1];
        s_Frame.lightColor[2] = color[2];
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
                            const float viewMat[16], int isEnvMapped, int isTranslucent, uint32_t animation)
{
    static unsigned int s_LastFrame = ~0u;

    if (!ffxOptions.raytracing || !localPos4 || !viewMat || !triCount) {
        return;
    }
    if (ffxFrameCount != s_LastFrame) {
        scene3dBeginFrame();
        s_LastFrame = ffxFrameCount;
    }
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
                /* Map vertex colours are 0..128 (or 0..255); normalize cleanly */
                col[k] = fminf(1.0f, fmaxf(0.0f, avg * (1.0f / 128.0f)));
            }
        }
        uint32_t flags = SCENE3D_MAT_OPAQUE;
        if (isEnvMapped || animation == 5u) {
            /* Env-mapped crystal/ice/metal OR UV-scrolling water surface */
            flags |= SCENE3D_MAT_REFLECTIVE;
        } else if (isTranslucent) {
            /* Translucent horizontal water / ice / polished planes */
            float e1[3] = { v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2] };
            float e2[3] = { v2[0] - v0[0], v2[1] - v0[1], v2[2] - v0[2] };
            float nx = e1[1] * e2[2] - e1[2] * e2[1];
            float ny = e1[2] * e2[0] - e1[0] * e2[2];
            float nz = e1[0] * e2[1] - e1[1] * e2[0];
            float len = sqrtf(nx * nx + ny * ny + nz * nz);
            if (len > 1e-5f && fabsf(ny) / len > 0.55f) {
                flags |= SCENE3D_MAT_REFLECTIVE;
            }
        }
        uint32_t before = s_Frame.triCount;
        pushTri(v0, v1, v2, col, flags);
        if (s_Frame.triCount > before) {
            s_Frame.mapTriCount++;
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
