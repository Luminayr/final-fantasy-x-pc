/* One frame of the particles at the targets of the reaper, with sound and damage. */
#include "common.h"
#include "ffx/oef2_sound.h"
#include "types/Elem3900.h"

extern int g_effect_id;
extern Oef2SoundCue *g_hit_sound_cue;
extern int g_hits_done;
extern int g_hit_target_count;
extern int g_hit_started_count;

extern int death_fury_ppp_step_part(Slot80 *);
extern int MsSetDamage(int a, int v, int z);
extern int particle_free_pobject_done(Slot80 *);

int reaper_targets_update(Elem3900 *targets)
{
    Elem3900 *p = targets;
    int i;

    for (i = 0; i < g_hit_started_count; i++, p++) {
        if (p->framesLeft != 0) {
            if (p->framesLeft == 35) {
                op_oef2_se_3d_on(g_hit_sound_cue, &p->part.pose.position.x, 256);
            }
            death_fury_ppp_step_part(&p->part);
            if (--p->framesLeft == 20) {
                int a;
                if (++g_hit_started_count > g_hit_target_count) {
                    g_hit_started_count = g_hit_target_count;
                }
                a = g_effect_id;

                MsSetDamage(a, p->chrId, 0);
            }
            if (p->framesLeft == 0) {
                int dummy = g_hit_started_count;

                particle_free_pobject_done(&p->part);
            }
        }
    }
    p = targets;
    for (i = 0; i < g_hit_target_count; i++, p++) {
        if (p->framesLeft != 0) {
            return 1;
        }
    }
    g_hits_done = 1;
    return 0;
}
