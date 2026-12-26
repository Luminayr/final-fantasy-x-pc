/* Fire Breath: one frame of a particle of the stream. It starts a puff of smoke (SHARED_S1) and two embers
 * (SHARED_S2) at its place; when its time has run out, the particle of the hit on its target (SHARED_S3), and ends.
 * The includer defines SHARED_FN and SHARED_S1 to SHARED_S3 and declares the types and externs. */
void SHARED_FN(W3Task *task)
{
    W3Task *child;

    task->frame[task->sp].arg1--;
    if (task->frame[task->sp].arg1 > 0) {
        child = RcefStartTask(&g_RcefMainCtx, SHARED_S1);
        child->frame[child->sp].count = (sptr)task;
        child = RcefStartTask(&g_RcefMainCtx, SHARED_S2);
        child->frame[child->sp].count = (sptr)task;
        child = RcefStartTask(&g_RcefMainCtx, SHARED_S2);
        child->frame[child->sp].count = (sptr)task;
    } else {
        child = RcefStartTask(&g_RcefMainCtx, SHARED_S3);
        child->frame[child->sp].count = task->frame[task->sp].count;
        task->flags |= 4;
    }
}
