/* Shared 09053-family helper (TU rank 40, 226 containers): init 256-node free ring. */
#include "p7_overlay.h"

#include "p8_types.h"

typedef P8Task P7Node;

extern P7Node D_01B05F10[256];
extern P7Node *D_01B07B10;
extern P7Node *D_01B07B14;
extern P7Node *D_01B07B18;
extern P7Node *D_01B07B1C;
extern u16 D_01B07B20;

void effect_task_pool_init(void)
{
    P7Node *q;
    P7Node *p;
    int i;
    int n;

    p = D_01B05F10;
    p->prev = p + 255;
    for (i = 0; i < 255; i++) {
        q = p + 1;
        q->prev = p;
        p->next = q;
        p = q;
    }
    n = 256;
    D_01B07B20 = n;
    q->next = D_01B05F10;
    D_01B07B18 = D_01B05F10;
    D_01B07B10 = 0;
    D_01B07B14 = 0;
    D_01B07B1C = 0;
}

u16 effect_task_pool_free_count(void)
{
    return D_01B07B20;
}
