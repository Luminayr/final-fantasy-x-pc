#ifndef FFX_OP_LIGHT_VU0_H
#define FFX_OP_LIGHT_VU0_H

/* Model lighting blocks of op_2D0AF0.c: the asm that matches the original and the same operation in C. */
#include "vu0.h"
#include "op_md_scratch.h"


/* ---- C versions ---- */

#include "ffx/particle_work_ext.h"

/* row[i][k] = component of the vector dir[k] along axis i, for four vectors. row[3] = 0. */
static inline void opMdLightRows(Vu0Vec *row, const Vu0Vec *dir, const Vu0Vec *axis)
{
    int i, k;

    for (i = 0; i < 3; i++) {
        for (k = 0; k < 4; k++) {
            row[i].f[k] = vu0m_dot3v(dir[k], axis[i]);
        }
    }
    row[3] = vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f);
}

/* the same for the light at pos[k].xyz with strength pos[k].w that falls on point p: direction / distance * strength */
static inline void opMdPointLightRows(Vu0Vec *row, const Vu0Vec *pos, const Vu0Vec *axis, Vu0Vec p)
{
    Vu0Vec dir[4];
    int k;

    for (k = 0; k < 4; k++) {
        dir[k] = vu0m_subv(pos[k], p, 3);
        dir[k] = vu0m_scalev(vu0m_scalev(dir[k], pos[k].f[3], 3), vu0m_div(1.0f, vu0m_dot3v(dir[k], dir[k])), 3);
    }
    opMdLightRows(row, dir, axis);
}

/* colour of the four lights in row on the normal n */
static inline Vu0Vec opMdShade(const Vu0Vec *color, const Vu0Vec *row, Vu0Vec n)
{
    Vu0Vec v = vu0m_clampv(vu0m_xform(row, n.f[0], n.f[1], n.f[2], 1.0f), 0.0f, VU0_FLT_MAX, 4);

    return vu0m_clampv(vu0m_xform(color, v.f[0], v.f[1], v.f[2], v.f[3]), 0.0f, VU0_FLT_MAX, 4);
}

static inline void opMdLoadAxes(Vu0Vec *axis, const void *matrix)
{
    int i;

    for (i = 0; i < 3; i++) {
        axis[i] = vu0m_normalizev(vu0m_load((const Vu0Vec *)matrix + i));
    }
}

static inline void opMdLight4Matrix(void *output, const void *input, const void *axes, float sign)
{
    Vu0Vec axis[3], row[4];
    int k;

    vu0m_load4(row, input);
    for (k = 0; k < 4; k++) {
        row[k] = vu0m_normalizev(vu0m_scalev(row[k], sign, 3));
        row[k] = vu0m_scalev(row[k], row[k].f[3], 3);
    }
    opMdLoadAxes(axis, axes);
    opMdLightRows(output, row, axis);
}
#define OP_MD_LIGHT4_MATRIX(output, input, axes) \
    do { Vu0Vec _m[4]; opMdLight4Matrix(_m, input, axes, -1.0f); __builtin_memcpy(output, _m, sizeof(_m)); } while (0)
#define OP_MD_LIGHT4_MATRIX_NONEG(output, input, axes) \
    do { Vu0Vec _m[4]; opMdLight4Matrix(_m, input, axes, 1.0f); __builtin_memcpy(output, _m, sizeof(_m)); } while (0)

static inline void OP_MD_LIGHT_NORMALS_FFX(const OmdH *omd, const OpMdDrawReq *req, const ModelRenderScratch *scratch, const u8 *w)
{
    Vu0Vec color[4], row[4], fxColor[4], fxRow[4];
    const Vu0Vec *in = (const Vu0Vec *)EE_GET(struct Vec4 *, req->geometry.vectors.normals);
    Vu0Vec *out = (Vu0Vec *)EE_GET(u8 *, scratch->normals);
    float level = req->baseLevel / 128.0f;
    int i;

    vu0m_load4(color, EE_GET(struct Vec4 *, req->lightColors));
    vu0m_load4(row, w + 0x40);
    vu0m_load4(fxColor, w + 0x80);
    vu0m_load4(fxRow, w + 0xC0);
    for (i = 0; i < (u16)omd->nc; i++) {
        Vu0Vec n = vu0m_scalev(vu0m_load(&in[i]), -1.0f, 3);
        Vu0Vec light = vu0m_scalev(opMdShade(color, row, n), level, 4);

        vu0m_store(&out[i], vu0m_addv(light, vu0m_scalev(opMdShade(fxColor, fxRow, n), level, 4), 4));
    }
}

#define OP_MD_KEEP_FOG(env, scratch) ((void)(env))
#define OP_MD_KEEP_FOG_FADE(env, scratch) ((void)(env))

/* Fog value of a vertex with depth w: w * curve.x + curve.w within curve.y..curve.w */
static inline float opMdFog(const float *curve, float w)
{
    float fog = w * curve[0] + curve[3];

    fog = fog < curve[3] ? fog : curve[3];
    return fog > curve[1] ? fog : curve[1];
}

static inline void OP_MD_POINT_LIGHT_FFX_FOG(const OmdH *omd, const OpMdDrawReq *req, const ModelRenderScratch *scratch, const u8 *w,
                                             const u8 *vna)
{
    const float *curve = (const float *)&g_OpFogParam + 4;
    const Vu0Vec *points = (const Vu0Vec *)EE_GET(struct Vec4 *, req->geometry.vectors.points), *normals = (const Vu0Vec *)EE_GET(struct Vec4 *, req->geometry.vectors.normals);
    struct { Vu0Vec pos; float unused[3]; s32 fog; } *vertex = (void *)EE_GET(u8 *, scratch->vertices);
    Vu0Vec *out = (Vu0Vec *)EE_GET(u8 *, scratch->normals);
    const u16 *list = (const u16 *)vna;
    Vu0Vec projection[4], color[4], light[4], local[4], fxColor[4], fxRow[4], axis[3];
    float baseLevel = req->baseLevel / 128.0f, lightLevel = req->lightLevel / 128.0f;
    int i, n;

    vu0m_load4(projection, EE_GET(void *, req->matrix));
    vu0m_load4(color, EE_GET(struct Vec4 *, req->lightColors));
    vu0m_load4(light, EE_GET(struct Vec4 *, req->lightPositions));
    vu0m_load4(local, EE_GET(void *, req->localMatrix));
    vu0m_load4(fxColor, w + 0x80);
    vu0m_load4(fxRow, w + 0xC0);
    opMdLoadAxes(axis, EE_GET(void *, req->localMatrix));
    for (i = 0; i < (u16)omd->vc; i++, vertex++) {
        Vu0Vec row[4], p;
        float q;

        vu0m_apply(&p, local, &points[i]);
        opMdPointLightRows(row, light, axis, p);
        row[3] = fxRow[3];  /* as in the original; it is zero */
        vu0m_apply(&p, projection, &points[i]);
        q = vu0m_div(1.0f, p.f[3]);
        vertex->fog = vu0m_ftoi((255.0f - (255.0f - opMdFog(curve, p.f[3])) * baseLevel) * 16.0f);
        p = vu0m_scalev(p, q, 3);
        p.f[3] = q;
        vertex->pos = p;
        for (n = *list++; n > 0; n--) {
            int index = *list++;
            Vu0Vec normal = vu0m_load(&normals[index]);
            Vu0Vec lit = vu0m_scalev(opMdShade(color, row, normal), lightLevel, 4);

            normal = vu0m_scalev(normal, -1.0f, 3);
            vu0m_store(&out[index], vu0m_addv(lit, vu0m_scalev(opMdShade(fxColor, fxRow, normal), baseLevel, 4), 4));
        }
    }
}

#define OP_MD_POINT_LIGHT_LOAD(req) \
    (vu0m_load4(&vu0_regs.vf[16], EE_GET(void *, (req)->matrix)), vu0m_load4(&vu0_regs.vf[20], EE_GET(struct Vec4 *, (req)->lightColors)), \
     vu0m_load4(&vu0_regs.vf[24], EE_GET(struct Vec4 *, (req)->lightPositions)), vu0m_load4(&vu0_regs.vf[28], EE_GET(void *, (req)->localMatrix)))

/* (v[0], v[1], v[2]) / 2^frac, w = 1 / 2^frac */
static inline Vu0Vec opMdPackedVector(const s16 *v, int frac)
{
    float unit = 1.0f / (float)(1 << frac);

    return vu0m_vec(v[0] * unit, v[1] * unit, v[2] * unit, unit);
}

static inline void opMdPointLight(const OmdH *omd, const OpMdDrawReq *req, const ModelRenderScratch *scratch, int packed)
{
    const Vu0Vec *projection = &vu0_regs.vf[16], *color = &vu0_regs.vf[20], *light = &vu0_regs.vf[24], *local = &vu0_regs.vf[28];
    const u8 *points = (const u8 *)EE_GET(struct T6_LtPt *, req->geometry.tables.points), *normals = EE_GET(void *, req->geometry.tables.normals);
    Vu0Vec *vertex = (Vu0Vec *)EE_GET(u8 *, scratch->vertices), *out = (Vu0Vec *)EE_GET(u8 *, scratch->normals);
    Vu0Vec axis[3];
    float baseLevel = req->baseLevel / 128.0f, lightLevel = req->lightLevel / 128.0f;
    int i, k;

    opMdLoadAxes(axis, local);
    for (i = 0; i < (u16)omd->vc; i++) {
        Vu0Vec row[4], point, p, n;
        float q;

        if (packed) {
            point = opMdPackedVector((const s16 *)points + i * 3, 0);
            n = opMdPackedVector((const s16 *)normals + i * 3, 12);
            /* the fourth row is zero, so the w of the normal does not matter */
        } else {
            point = vu0m_load((const Vu0Vec *)points + i);
            n = vu0m_load((const Vu0Vec *)normals + i);
        }
        vu0m_apply(&p, local, &point);
        opMdPointLightRows(row, light, axis, p);
        vu0m_apply(&p, projection, &point);
        q = vu0m_div(1.0f, p.f[3]);
        p = vu0m_scalev(p, q, 3);
        p.f[3] = q;
        vu0m_store(&vertex[i], p);
        n = vu0m_scalev(opMdShade(color, row, n), lightLevel, 4);
        for (k = 0; k < 4; k++) {
            n.f[k] += baseLevel;
        }
        vu0m_store(&out[i], n);
    }
}
#define OP_MD_POINT_LIGHT_S16(omd, req, scratch) opMdPointLight(omd, req, scratch, 1)
#define OP_MD_POINT_LIGHT_FLOAT(omd, req, scratch) opMdPointLight(omd, req, scratch, 0)

static inline void OP_MD_REFLECT_UV(const OmdH *omd, const OpMdDrawReq *req, void *uv, s32 w, s32 h)
{
    const Vu0Vec *points = (const Vu0Vec *)EE_GET(struct Vec4 *, req->geometry.vectors.points), *normals = (const Vu0Vec *)EE_GET(struct Vec4 *, req->geometry.vectors.normals);
    const u16 *list = omd->vna != 0 ? (const u16 *)((const u8 *)omd + omd->vna + 0x10) : 0;
    Vu0Vec *out = uv;
    Vu0Vec axis[4], shift[4];
    int i, n, next = 0;

    vu0m_load4(axis, uv);
    vu0m_load4(shift, out + 4);
    axis[3] = shift[3] = vu0m_vec(0.0f, 0.0f, 0.0f, 1.0f);
    for (i = 0; i < (u16)omd->vc; i++) {
        Vu0Vec p;
        s32 u, v;

        vu0m_apply(&p, shift, &points[i]);
        u = vu0m_ftoi(p.f[0]) % w * (0x1000 / w);
        v = vu0m_ftoi(p.f[1]) % h * (0x1000 / h);
        for (n = list != 0 ? *list++ : 1; n > 0; n--) {
            int index = list != 0 ? *list++ : next++;

            vu0m_apply_point(&p, axis, &normals[index]);
            p.f[0] = (p.f[0] + 3.0f) * 0.5f;
            p.f[1] = (p.f[1] + 3.0f) * 0.5f;
            p = vu0m_ftoiv(p, 12, 4);
            p.i[0] += u;
            p.i[1] += v;
            p.i[2] += u >> 31;  /* the original adds 64-bit values; only u and v are read later */
            p.i[3] += v >> 31;
            vu0m_store(&out[index], p);
        }
    }
}


#endif
