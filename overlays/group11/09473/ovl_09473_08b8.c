/* Effect 09473 (Death): starts the particle on the target, at attach point 16 of its model and at least 9 units above
 * its root, and plays the 3D sound there. */
#include "particle_runtime.h"
#include "ffx/oef2_sound.h"
#include "particle_slot_pose.h"
extern Oef2SoundCue *g_sound_cue_0;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern struct Chr *g_target_chr;

extern int abs(int);
struct Chr;
extern void Ch_OptposGet(struct Chr *, int, void *);
extern void *Ch_GetRootGlobalMatrix(struct Chr *, void *);
extern void sceVu0CopyVector(float *, float *);

int instant_death_part3_start(Slot80 *part) {
    float rootMatrix[4][4];
    float rootPosition[4];
    Oef2SoundCue **cue;

    {
        HeapCfg *cfg = g_particle_cfg;
        StartParticlePart(part, &g_particle_heap_mgr, cfg, 3);
    }
    Ch_OptposGet(g_target_chr, 16, &part->pose.position.x);
    Ch_GetRootGlobalMatrix(g_target_chr, rootMatrix);
    sceVu0CopyVector(rootPosition, rootMatrix[3]);

    if ((double)abs((int)(part->pose.position.y - rootPosition[1])) < 8.996623) {
        part->pose.position.y = (float)((double)rootPosition[1] - 8.996623);
    }

    cue = &g_sound_cue_0;
    SetPartScale(part, 0.0728f);
    SetPartAngles(part, 0, 0, 0);
    op_oef2_se_3d_on(*cue, &part->pose.position.x, 0x100);
    return 1;
}
