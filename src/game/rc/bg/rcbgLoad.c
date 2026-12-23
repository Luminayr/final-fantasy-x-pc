/* tu_149 0x193c80-0x1944c0: medium; rcbgLoad (config/tu_map.tsv) */
#include "common.h"
#include "ffx/yi_map.h"
#include "ffx/field_particle.h"
#include "ffx/yi_image.h"
#include "ffx/yi_snd_req.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/battle_fx_ext.h"

u8 *rcbgLayerGetPalData(W3Voice *v) {
    if (v->palette.img != 0) {
        return rcbgTrxGetEntryData(v->palette.img, 0);
    }
    return 0;
}

int rcPad16(int n) {
    int r = n % 16;

    if (r != 0) {
        return 16 - r;
    }
    return 0;
}

void rcbgPreLoad(W3Reader *r) {
    W3Core *core;
    int i;

    core = 0;
    if (g_pMainWork != 0) {
        core = g_pMainWork->core;
    }
    rcdtParseGetBin(r, core, 4);
    core->pool = core->pools = _rcAlloc(core->npool * sizeof(W3Pool), g_RcbgLoadSrcFileName, 0x29);
    for (i = 0; i < core->npool; i++) {
        rcbgSceneInit(&core->pools[i]);
    }
}

void rcbgSceneLoad(W3Pool *p, W3Reader *r) {
    int i;

    rcdtParseGetBin(r, &p->count, 4);
    rcdtParseAdvance(r, 0xC);
    if (p->count > 0) {
        p->voices = _rcAlloc(p->count * sizeof(W3Voice), g_RcbgLoadSrcFileName, 0x42);
        for (i = 0; i < p->count; i++) {
            rcbgLayerLoad(&p->voices[i], r);
        }
    }
    rcdtParseGetBin(r, p->blk70, 0x10);
    rcdtParseGetBin(r, p->blk80, 0x10);
    rcdtParseGetBin(r, p->blk90, 0x10);
    rcdtParseGetBin(r, &p->iB0, 4);
    rcdtParseGetBin(r, &p->i64, 4);
    rcbgSceneChkLayer(p);
    rcbgSceneSetMatrix(p);
}

void rcbgSceneChkLayer(W3Pool *t) {
    int i;
    W3Voice *e = t->voices;

    for (i = 0; i < t->count; i++, e++) {
        if (e->i08 >= 0x1C0) {
            t->i100 = 1;
        }
        if (e->flags & 0x10) {
            t->i104 = 1;
        }
    }
    rcbgSceneChkSortLayer(t);
    if (t->i100) {
        rcPrint(g_RcbgPreBgHiResoMsg);
    }
}

void rcCalcTex0Prm(int w, int h, int *tw, int *th, int *tbw);

void rcbgSceneChkSortLayer(W3Pool *t) {
    int overflow = 0;
    int addr = 0;
    W3Voice *e = t->voices;
    int n = t->count;
    W3Voice *e0 = e;
    int i;

    for (i = 0; i < n; i++, e++) {
        if (e->flags & 0x10) {
            int w0 = e->i04;
            int neg1;
            int h;
            int tmp;
            int cond;
            neg1 = -1;
            h = e->i08;
            tmp = addr + 63;
            cond = (addr > neg1);
            w0 += 0x7F;
            h += 0x3F;
            if (cond) {
                tmp = addr;
            }
            w0 = (w0 & ~0x7F) * (h & ~0x3F);
            e->tbp0 = tmp >> 6;
            if (overflow != 0) {
                w0 >>= 2;
            }
            addr += w0;
            if (overflow == 0 && addr > 0x67FFF) {
                addr = 0xBC000;
                e->tbp0 = 0x2F00;
                overflow = 1;
            }
        }
    }
    if (overflow == 0) {
        addr = 0xBC000;
    }
    for (i = 0, e = e0; i < n; i++, e++) {
        if (e->flags & 0x10) {
            s32 prm;
            W3Img *pA0 = e->sub90.img;
            W3Img *pBC = e->palette.img;
            e->cbp = addr / 64;
            rcCalcTex0Prm(e->i04, e->i08, 0, 0, (u32 *)&prm);
            addr += 0x100;
            pA0->bitbltbuf = ((u64)e->tbp0 << 32) | ((u64)(s64)prm << 48) | 0x1B00000000000000ULL;
            pBC->bitbltbuf = ((u64)e->cbp << 32) | 0x0001000000000000ULL;
            rcbgTrxSetNo(pA0, 0);
            rcbgPalSetNo(&e->palette, 0);
            rcbgTrxDraw(&pA0->item);
            rcbgTrxDraw(&pBC->item);
        }
    }
}

void rcbgSceneModelLoad(W3Pool *owner, W3Reader *r) {
    void *o = rcbgModelNew();

    rcbgModelLoad(o, r);
    rcbgSceneAddObject(owner, o);
}

void rcbgSceneTrxLoad(W3Pool *owner, W3Reader *r) {
    W3Img *o = rcbgTrxNew();

    rcbgTrxLoad(o, r);
    rcbgSceneAddObject(owner, &o->item);
}

void rcbgLayerLoad(W3Voice *v, W3Reader *r) {
    R2Anim *anim = &v->sub90;
    RcPaletteAnimation *tex = &v->palette;
    int n;

    rcbgLayerInit(v);
    rcdtParseGetBin(r, v, 0x90);
    rcdtParseGetBin(r, &n, 4);
    rcdtParseAdvance(r, 0xC);
    if (n > 0) {
        rcbgAnimeSetDataCnt(anim, n);
        rcdtParseGetBin(r, anim->frames, anim->n * 4);
        if ((anim->n * 4) & 0xF) {
            rcdtParseAdvance(r, 0x10 - ((anim->n * 4) & 0xF));
        }
        anim->img = rcbgTrxNew();
        rcbgTrxLoad(anim->img, r);
    }
    rcdtParseGetBin(r, &tex->mode, 1);
    rcdtParseGetBin(r, &tex->delay, 1);
    rcdtParseAdvance(r, 0xE);
    tex->img = rcbgTrxNew();
    rcbgTrxLoad(tex->img, r);
    rcbgLayerLoadCalcCenter(v);
}

void rcbgLayerLoadCalcCenter(W3Voice *v) {
    float hw = v->i04 * 0.5f;
    float hh = v->i08 * 0.5f;

    v->f68 = hw;
    v->f64 = hw;
    v->f70 = hh;
    v->f6C = hh;
    v->f4C = hw;
    v->f50 = hh;
}

/* The file holds the draw request as it lay in the memory of the PS2. */
static void rcbgModelSetRequest(OpMdDrawReq *request, const u32 *words)
{
    func_002EF0D0(request, 0, sizeof(*request));
    request->flags = words[0];
    request->workBuffer = EE_PUT(DISC_PTR(void, words[1]));
    request->drawId = words[2];
    request->x0A = words[2] >> 16;
    request->textureOffsets.packed = words[3];
    request->uv.packed = words[4] | (u64)words[5] << 32;
    request->color.packed = words[6];
    request->specular = words[7];
    request->matrix = EE_PUT(DISC_PTR(void, words[8]));
    request->lightColors = EE_PUT(DISC_PTR(struct Vec4, words[9]));
    request->lightPositions = EE_PUT(DISC_PTR(struct Vec4, words[10]));
    request->localMatrix = EE_PUT(DISC_PTR(void, words[11]));
    request->viewMatrix = EE_PUT(DISC_PTR(void, words[12]));
    request->packet = EE_PUT(DISC_PTR(u8, words[13]));
    request->geometry.tables.points = EE_PUT(DISC_PTR(struct T6_LtPt, words[14]));
    request->geometry.tables.normals = EE_PUT(DISC_PTR(void, words[15]));
    request->x40 = words[16];
    request->secondMatrix = EE_PUT(DISC_PTR(void, words[17]));
    request->x48 = words[18];
    request->baseLevel = words[19];
    request->lightLevel = words[19] >> 8;
    request->left = words[20];
    request->right = words[20] >> 16;
    request->top = words[21];
    request->bottom = words[21] >> 16;
}

void rcbgModelLoad(S2Vt *o, W3Reader *r) {
    int n;
    u32 words[0x70 / 4];

    rcdtParseGetBin(r, &o->flags, 4);
    rcdtParseGetBin(r, &n, 4);
    o->data = _rcAlloc(n, g_RcbgLoadSrcFileName, 0x12B);
    rcdtParseGetBin(r, o->data, n);
    rcdtParseGetBin(r, words, sizeof(words));
    rcbgModelSetRequest(&o->drawState.request, words);
    rcdtParseGetBin(r, &o->v90, 0x20);
    rcdtParseGetBin(r, &o->fB0, 0x10);
    rcdtParseGetBin(r, o->matC0, 0x40);
    rcdtParseGetBin(r, o->mat100, 0x40);
}

void rcbgTrxLoad(W3Img *o, W3Reader *r) {
    rcdtParseGetBin(r, &o->bitbltbuf, 8);
    rcdtParseGetBin(r, &o->trxpos, 8);
    rcdtParseGetBin(r, &o->trxreg, 8);
    rcdtParseGetBin(r, &o->frameCount, 4);
    rcdtParseGetBin(r, &o->stride, 4);
    o->buf = r->cur;
    rcdtParseAdvance(r, o->frameCount * o->stride);
    rcbgTrxInitImageTags(o);
}
