/* Effect 09574 (Blaster): starts the particle of the beam, with its sound at the place of the caster. */
#include "particle_runtime.h"
#include "externs.h"

extern float g_beam_scale;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;

struct Chr;
extern void *Ch_GetRootGlobalMatrix(struct Chr *chr, void *src);
struct PtrHolder8;
extern int op_oef2_se_3d_on(struct PtrHolder8 *ent, const float *a, int b);

static __inline__ void start_part(HeapMgr **active, Slot80 *part, HeapMgr *heap, int index)
{
    DISC_WORD(PppPdt) *parts = DISC_PTR(DISC_WORD(PppPdt), g_particle_cfg->parts);
    *active = heap;
    _pppStartPart(part, 0x1000, DISC_PTR(PppPdt, parts[index]), 1);
}

int blaster_beam_part_start(Slot80 *part)
{
    float casterMatrix[16];

    Ch_GetRootGlobalMatrix(g_caster_chr, casterMatrix);
    start_part(&g_PppCurrentHeapMgr, part, &g_particle_heap_mgr, 1);

    part->pose.position.x = 0.0f;
    {
        float scale = g_beam_scale;

        float one = 1.0f;
        part->pose.position.w = one;
        part->pose.angles[3] = 1;
        part->pose.position.y = 0.0f;
        part->pose.position.z = 0.0f;
        part->pose.angles[0] = 0;
        part->pose.angles[1] = 0;
        part->pose.angles[2] = 0;
        part->pose.scale[0] = scale;
        part->pose.scale[1] = scale;
        part->pose.scale[2] = scale;
        part->pose.scale[3] = one;
    }

    op_oef2_se_3d_on(g_beam_sound_cue, &casterMatrix[12], 0x100);
    return 1;
}
