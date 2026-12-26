#include "common.h"

typedef struct {
    u8 pad00[0x18];
    u32 state;          /* 0x018 */
    s32 timer;          /* 0x01C */
    u8 sub20[0x1E0];    /* 0x020 */
    u8 sub200[0xE8];    /* 0x200 */
    u32 flags;          /* 0x2E8 */
} Obj4D68;

typedef struct {
    void *p00;          /* 0x00 */
    Obj4D68 *obj;       /* 0x04 */
} Arg4D68;

extern void *g_ptr_1cdc;

extern void func_01B0F910(void *msg);
extern void EgoListItm_unlink(void *msg);

void razzia_slash_ring_task(Arg4D68 *arg)
{
    Obj4D68 *o = arg->obj;
    u8 pad0[0x10];      /* sp+0x00 */
    void *m0[6];        /* sp+0x10 */
    void *m1[1];        /* sp+0x30 */

    (void)pad0;
retry:
    switch (o->state) {
    case 0:
        o->timer = 8;
        o->state++;
        /* fallthrough */
    case 1:
        if (o->timer <= 0) {
            void *ptr = g_ptr_1cdc;
            void *sub200 = o->sub200;
            u8 *s0908;
            void **p0;
            void *sub20;
            u8 *s1cb0;
            void *c5;
            void **a0r;
            s0908 = (u8 *)EE_ADDR(0x01B00000);
            p0 = m0;
            m0[0] = sub200;
            s0908 += 0x908;
            sub20 = o->sub20;
            p0[1] = s0908;
            s1cb0 = (u8 *)EE_ADDR(0x01B10000);
            *(void * volatile *)&m0[2] = sub20;
            s1cb0 += 0x1CB0;
            *(void * volatile *)&m0[3] = ptr;
            c5 = (void *)5;
            a0r = p0;
            p0[5] = c5;
            p0[4] = s1cb0;
            func_01B0F910(a0r);
            o->state++;
        }
        break;
    case 2:
        if (o->flags & 4) {
            o->state = 10000;
            goto retry; /* DEBT(GOTO): state-machine redispatch; structured loop or fallthrough likely original */
        }
        break;
    case 10000:
        m1[0] = arg->p00;
        EgoListItm_unlink(m1);
        o->state = 20000;
        break;
    }

    o->timer--;
}
