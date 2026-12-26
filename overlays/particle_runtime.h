#ifndef FFX_PARTICLE_RUNTIME_H
#define FFX_PARTICLE_RUNTIME_H

#include "ffx/types.h"

/* Switching a particle set preserves both allocation lists. */
static inline void BindParticleResources(HeapMgr *heap, HeapCfg *config)
{
    heap->res = DISC_PTR(struct T6_LtRes, config->res);
    heap->tbl = DISC_PTR(DISC_WORD(ShapeAnimation), config->tbl);
    heap->grp = DISC_PTR(struct T6_LtGrp, config->grp);
}

extern HeapMgr *g_PppCurrentHeapMgr;

static inline void SelectParticleHeap(HeapMgr *heap)
{
    HeapMgr **active = &g_PppCurrentHeapMgr;
    *active = heap;
}

/* The colour channels use 4.12 fixed point. Fades test the signed
 * result so that a step past zero also ends the effect. */
static inline s16 FadeParticleAlpha(Slot80 *slot, int step)
{
    *(s16 *)&slot->scale[3] -= step;
    return (s16)slot->scale[3];
}

void pppInitEnv(HeapMgr *m, HeapCfg *cfg, void *buf, int size);
#define PARTICLE_HEAP_SIZE 0x80000   /* in the scenes of particle_scene_setup.h and some others; many scenes have 0x40000 */
void _pppAllFreePObject(Slot80 *s);
void _pppStartPart(Slot80 *s, int a, PppPdt *part, int c);
void _pppInitData(HeapCfg *cfg, PppPropOps *ops);
int _pppRunPart(Slot80 *slot, int flags);

/* Selects the heap and starts part `part` of the particle file in the slot. It returns the slot, as particle_mgr_start
 * does: gcc 2.9 does not expand an inline function whose last statement is a call. */
static inline Slot80 *StartParticlePart(Slot80 *slot, HeapMgr *heap, HeapCfg *config, int part)
{
    DISC_WORD(PppPdt) *parts = DISC_PTR(DISC_WORD(PppPdt), config->parts);

    SelectParticleHeap(heap);
    _pppStartPart(slot, 0x1000, DISC_PTR(PppPdt, parts[part]), 1);
    return slot;
}

void pppSetMatrix(Slot80 *slot);

/* Some overlay symbol tables still use the address names for
 * _pppStartPart, _pppInitData and pppInitEnv respectively. */
void _pppStartPart(Slot80 *slot, int mode, PppPdt *part, int flags);
void _pppInitData(HeapCfg *cfg, PppPropOps *ops);
void pppInitEnv(HeapMgr *heap, HeapCfg *cfg, void *base, int size);

#endif
