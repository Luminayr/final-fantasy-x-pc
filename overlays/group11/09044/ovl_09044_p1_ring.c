#include "p1_overlay.h"
#include "vu0.h"

void opus_arc_emit(P1Ring *ring, P1Sub *src)
{
    P1RingEnt *e;

    e = ring->ent;
    e += ring->head % ring->count;
    e->y = src->rot[1];
    e->x = src->f40 * 0.00390625f;
    e->z = src->f48 * 0.00390625f;
    e->scale = src->f3C * 0.0625f;
    e->h14 = (s16)vu0m_ftoi(src->pos[2]);
    e->h10 = (s16)vu0m_ftoi(src->pos[0]);
    e->h12 = (s16)vu0m_ftoi(vu0m_ftoi(src->pos[1]) * 0.00390625f);
    if (e->h14 < 0.0f) {
        e->h14 = 0;
    }
    e->h16 = (int)src->f4C + 16;
    e->color = src->color;
    e->b1C = 8;
    ring->head++;
}
