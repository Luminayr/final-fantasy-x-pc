/* Korean two-pass model effect. The second pass offsets the texture at each vertex
 * according to the direction of the fourth point light before attenuation. */
#ifdef FFX_TARGET_INTL
#include "common.h"
#include "vu0.h"
#include "ffx/platform_cd.h"
#include "ffx/op_trail.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_packed_resource.h"
#include "ffx/model_draw_types.h"
#include "op_md_scratch.h"
#include "op_light_vu0.h"

static inline float opOverlayOffset(float value, float radius)
{
    if (__builtin_fabsf(value) < radius) {
        return value / radius;
    }
    if (value < 0.0f) {
        return -(1.0f - vu0m_div(value - radius, -1.0f - radius));
    }
    return 1.0f - vu0m_div(value - radius, 1.0f - radius);
}

static inline void OP_OVERLAY_POINT_LIGHT(const OmdH *omd, const OpMdDrawReq *req, ModelRenderScratch *scratch,
                                          float strength, float radius)
{
    const Vu0Vec *light = &vu0_regs.vf[24];
    Vu0Vec *vertex = (Vu0Vec *)scratch->vertices;
    Vu0Vec *out = (Vu0Vec *)scratch->normals;
    Vu0Vec axis[3];
    int i;

    opMdLoadAxes(axis, &vu0_regs.vf[28]);
    for (i = 0; i < (u16)omd->vc; i++) {
        Vu0Vec point = opMdPackedVector((const s16 *)req->geometry.points + i * 3, 0);
        Vu0Vec normal = opMdPackedVector((const s16 *)req->geometry.normals + i * 3, 12);
        Vu0Vec world = opMdPointLightVertex(req, axis, point, normal, &vertex[i * 2], &out[i]);
        Vu0Vec direction = vu0m_normalizev(vu0m_subv(light[3], world, 3));

        vertex[i * 2 + 1].f[0] = opOverlayOffset(direction.f[0], radius) * strength;
        vertex[i * 2 + 1].f[1] = opOverlayOffset(direction.f[1], radius) * strength;
    }
}

void op_md_vertex_point4_overlay_s16(OmdH *omd, OpMdDrawReq *req, ModelRenderScratch *scratch,
                                     float strength, float radius)
{

    EE_ONLY((void)0;)
    if (radius < 1.0e-8f) {
        radius = 1.0e-8f;
    }
    if (radius > 1.0f) {
        radius = 1.0f;
    }
    OP_MD_POINT_LIGHT_LOAD(req);
    OP_OVERLAY_POINT_LIGHT(omd, req, scratch, strength, radius);
}
#endif
