#include "common.h"

#include "ovl_resident.h"
#include "externs.h"
extern void seed_burst_seed_start(void *, void *, void *, s32);


typedef struct {
    u8 pad00[0x18];
    float unk18;
    float unk1C;
    u16 unk20;
    u8 pad22[0x0E];
    u8 arr30[8][0x100];
    u8 pad830[0x20];
    u8 unk850[0x40];
    u8 unk890[0x150];
    u8 unk9E0[0x10];
    u8 arr9F0[8][0x4A0];
} Sub4768;

typedef struct {
    void *unk00;
    Sub4768 *unk04;
} Arg4768;

typedef struct {
    void *a;
    void *b;
    void *c;
    void *d;
    void *e;
    s32 f;
} Args6_09223;

void seed_burst_volley_task(Arg4768 *a0) {
    float vec[4];
    Args6_09223 p;
    void *p2;
    Sub4768 *s0 = a0->unk04;

    s0->unk18 += 1.0f / 30.0f;
    if (s0->unk18 >= s0->unk1C) {
        u32 idx = s0->unk20;
        void *d = D_01B0D1F4;
        Args6_09223 *q = &p;
        void *c = s0->unk890;
        void *e = D_01B0D1C8;
        s32 f = 1;
        p.a = (void *)(((idx << 8) + (uptr)s0) + 0x30);
        q->b = D_01B008E8;
        p.c = c;
        p.d = d;
        q->e = e;
        q->f = f;
        func_01B0AE10(q);

        sceVu0CopyVector(vec, s0->unk9E0);
        vec[0] += (frnd() - 1.0f) * 4.0f - 2.0f;
        vec[1] += (frnd() - 1.0f) * 4.0f - 2.0f;
        vec[2] += (frnd() - 1.0f) * 4.0f - 2.0f;
        seed_burst_seed_start(s0->arr9F0[s0->unk20], s0->unk850, vec, s0->unk20 >= 7);
        if (++s0->unk20 >= 8) {
            p2 = a0->unk00;
            EgoListItm_unlink(&p2);
        }
        s0->unk1C += 0.2f;
    }
}
