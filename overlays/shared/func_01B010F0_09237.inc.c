/* Bad Breath: the particle on one target, followed until it ends. The includer declares RcefObj and W3Task. */
void bad_breath_target_hit_par_task(W3Task *t)
{
    RcefObj *o = (RcefObj *)t;

    rcefObjAttachChrOpt(o, g_RcefMainCtx.targets[t->frame[t->sp].count], 6);
    rcefObjSetMode(o, 0x10);
    o->scale[3] = 0;
    o->scale[0] = 0.15f;
    o->scale[1] = 0.15f;
    o->scale[2] = 0.15f;
    rcefMainKickPar(&g_RcefMainCtx, o, 0, 0);
    rcefTaskSetSeq(t, rcef_seq_task_finish);
    rcefTaskCallSeq(t, rcefTaskWaitParEndSeq);
}
