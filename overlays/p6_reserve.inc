#include "p6_ring.h"

static inline void ReserveRing(EgoReservation *a)
{
    EgoRing *o = a->ring;
    u16 n = a->count;
    u16 widx;
    u16 end;

#ifdef P6_FULL_WRAP
    u32 capacity = o->capacity;
#define P6_CAPACITY ((u16)capacity)
#else
#define P6_CAPACITY (o->capacity)
#endif

    if (n > P6_CAPACITY) {
        a->lengths[0] = 0;
        return;
    }

    widx = o->writeIndex;

    {
        u32 st = o->stride;

        u8 *bs = o->storage;
        a->segments[0] = bs + widx * st;
    }
    end = widx + n;

    if (end <= P6_CAPACITY) {
        a->lengths[0] = n;
        a->lengths[1] = 0;
        if (end == o->capacity) {
            o->writeIndex = 0;
        } else {
            o->writeIndex = end;
        }
    } else {
#ifdef P6_FULL_WRAP
        /* These versions expose the full head span on wrap, even for
         * a request shorter than the ring capacity. */
        u32 tail = capacity - widx;
        u8 *storage = o->storage;
        a->lengths[0] = tail;
        a->segments[1] = storage;
        a->lengths[1] = o->capacity - tail;
#else
        u16 tail = o->capacity - widx;
        u16 head = n - (o->capacity - widx);
        a->lengths[0] = tail;
        a->lengths[1] = head;
        a->segments[1] = o->storage;
#endif
        o->writeIndex = end - o->capacity;
    }

    if (o->usedCount < o->capacity) {
        o->usedCount += a->count;
        if (o->usedCount > o->capacity) {
            o->usedCount = o->capacity;
        }
    } else {
        o->readIndex = o->writeIndex;
    }

    {
        u32 r0 = o->readIndex;
        u32 stride2 = o->stride;
        u8 *base2 = o->storage;

        u32 sum16;

        int cmp;

        u16 tmp;
        o->segments[0] = base2 + r0 * stride2;
        tmp = o->readIndex + o->usedCount;
        sum16 = tmp;
        cmp = ((u16)sum16 > o->capacity);
        if (cmp) {
            o->lengths[0] = o->capacity - o->readIndex;
            o->lengths[1] = o->usedCount - (o->capacity - o->readIndex);
            o->segments[1] = base2;
        } else {
            o->lengths[0] = o->usedCount;
            o->lengths[1] = 0;
            o->segments[1] = o->usedCount * stride2 + base2;
        }
    }
}

#undef P6_CAPACITY
