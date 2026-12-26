/* Shared: waits for the breath to reach a target, then splash and damage. */
#include "rcef_overlay.h"
void rcefMainKickPar(RcefMainCtx *, RcefObj *, int, int);
extern int g_cast_done;
extern int g_target_hit_flags[];
void aqua_breath_target_splash_seq(RcefObj *);
void aqua_breath_target_hit_wait_seq(W3Task *);
void aqua_breath_task_end_seq(W3Task *);

void aqua_breath_target_hit_wait_seq(W3Task *t)
{
    int i = t->frame[t->sp].count;
    W3Task *r;
    if (g_target_hit_flags[i] != 0) {
        rcefSetDamage(g_RcefMainCtx.targets[i], 0);
        r = RcefStartTask(&g_RcefMainCtx, aqua_breath_target_splash_seq);
        r->frame[r->sp].count = i;
        t->flags |= 4;
    }
    if (g_cast_done != 0) {
        t->flags |= 4;
    }
}

void aqua_breath_target_splash_seq(RcefObj *o)
{
    int chr = g_RcefMainCtx.targets[o->task.frame[o->task.sp].count];
    rcefPlaySe(AQUA_BREATH_SE_SPLASH);
    rcefObjAttachChrOpt(o, chr, 6);
    rcefObjSetMode(o, 0x10);
    o->scale[0] = 0.18f;
    o->scale[1] = 0.18f;
    o->scale[2] = 0.18f;
    o->scale[3] = 0.0f;
    rcefMainKickPar(&g_RcefMainCtx, o, 0, AQUA_BREATH_PARTICLE_SPLASH);
    rcefTaskSetSeq(&o->task, aqua_breath_task_end_seq);
    rcefTaskCallSeq(&o->task, rcefTaskWaitParEndSeq);
}
