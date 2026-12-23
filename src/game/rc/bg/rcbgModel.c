/* tu_151 0x194f80-0x195378: high; rcbgModel (config/tu_map.tsv) */
#include "common.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_snd_req.h"
#include "ffx/yi_image.h"
#include "ffx/battle_fx_ext.h"

void *rcbgModelNew(void) {
    void *p = _rcAlloc(sizeof(S2Vt), g_RcbgModelSrcFileName, 0x1C);

    rcbgModelInit(p);
    return p;
}

void rcbgModelDelete(void *p) {
    rcbgModelFini(p);
    _rcFree(p);
}

void rcbgModelInit(void *p) {
    S2Vt *o = p;

    o->id = 0x20001;
    o->destroy = rcbgModelDelete;
    o->update = rcbgModelProcStub;
    o->draw = rcbgModelDraw;
    o->flags = 0;
    o->data = 0;
    func_002EF0D0(&o->drawState, 0, sizeof(o->drawState));
    rcBBoxInit(&o->v90);
    o->fB0 = o->fB4 = o->fB8 = o->fBC = 0.0f;
    sceVu0UnitMatrix(o->matC0);
    sceVu0UnitMatrix(o->mat100);
}

void rcbgModelFini(void *p) {
    S2Vt *o = p;

    if (o->data != 0) {
        _rcFree(o->data);
        o->data = 0;
    }
}

void rcbgModelCreate(S2Vt *o, RcModelDesc *desc) {
    s32 i;
    s32 total_prims = 0;
    s32 prim_size = 0;
    s32 vtx_size;
    s32 nrm_size;
    s32 total_size;
    RcModelHdr *hdr;
    u8 *ptr;
    OpMdDrawReq *sub;
    uptr v0_tmp;

    for (i = 0; i < desc->num_parts; i++) {
        s32 off;
        u8 *tbl;
        uptr a0_tmp;
        s32 type;
        v0_tmp = sizeof(RcModelPartDesc);
        off = i * (s32)v0_tmp;
        tbl = g_rcbgPrimSizeTable;
        a0_tmp = (uptr)off + (uptr)desc->parts;
        type = ((RcModelPartDesc *)a0_tmp)->type;
        a0_tmp = ((RcModelPartDesc *)a0_tmp)->count;
        prim_size += *(u8 *)((uptr)type + (uptr)tbl) * (s32)a0_tmp + 0x10;
        total_prims += (s32)a0_tmp;
    }
    prim_size += 0x10;
    if (prim_size & 0xF) {
        prim_size = (prim_size & ~0xF) + 0x10;
    }
    vtx_size = desc->num_vtx * 6;
    if (vtx_size & 0xF) {
        vtx_size = (vtx_size & ~0xF) + 0x10;
    }
    nrm_size = desc->num_nrm * 6;
    if (nrm_size & 0xF) {
        nrm_size = (nrm_size & ~0xF) + 0x10;
    }
    {
        s32 v = vtx_size + 0x20;
        total_size = prim_size + nrm_size + v;
    }
    ptr = _rcAlloc(total_size, g_RcbgModelSrcFileName, 0x63);
    func_002EF0D0(ptr, 0, total_size);

    hdr = (RcModelHdr *)ptr;
    {
        s32 ofs = prim_size + 0x20;
        hdr->w00 = 0;
        hdr->partsOffset = 0x20;
        hdr->verticesOffset = ofs;
        hdr->normalsOffset = ofs + vtx_size;
    }
    hdr->primitiveCount = total_prims;
    hdr->vertexCount = desc->num_vtx;
    hdr->normalCount = desc->num_nrm;
    hdr->b16 = 0x44;
    hdr->b17 = 0;
    hdr->h18 = 0;
    hdr->h1A = 0;
    hdr->w1C = 0;

    ptr += 0x20;
    {
        RcModelPartHdr *ph;
        for (i = 0; i < desc->num_parts; i++) {
            RcModelPartDesc *p = &desc->parts[i];
            ph = (RcModelPartHdr *)ptr;
            ph->b00 = 0;
            ph->type = p->type;
            ph->count = p->count;
            ph->flags = p->flags;
            ph->b05 = 0;
            ph->b06 = 0;
            ph->b07 = 0;
            ph->d08 = 0;
            ptr = (u8 *)ph + (g_rcbgPrimSizeTable[p->type] * p->count + 0x10);
        }
        ph = (RcModelPartHdr *)ptr;
        {
            s8 neg1 = -1;
            s32 c1c;
            void *p30;
            void *p20;
            void *p04;
            u8 c44;
            u8 c80;
            ph->b00 = neg1;
            c1c = 0x1C;
            ph->type = neg1;
            sub = &o->drawState.request;
            sub->flags = c1c;
            p20 = g_RcbgScreenWorldMatrix;
            p04 = EE_GET(void *, g_SgPacketPtr);
            p30 = g_RcbgViewWorldMatrix;
            c44 = 0x44;
            o->data = hdr;
            c80 = 0x80;
            sub->viewMatrix = EE_PUT(p30);
            sub->workBuffer = EE_PUT(p04);
            sub->drawId = c44;
            sub->x0A = 0;
            sub->textureOffsets.packed = 0;
            sub->uv.packed = 0;
            sub->color.channel[0] = sub->color.channel[1] = sub->color.channel[2] = sub->color.channel[3] = c80;
            sub->matrix = EE_PUT(p20);
        }
    }
    sub->specular = 0;
    sub->secondMatrix = 0;
}
