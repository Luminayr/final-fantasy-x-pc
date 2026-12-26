/* Effect 09558 (Passado): starts a volley of needles whenever the one before is over, until the scene tells it to
 * end; then it waits for the last one. */
#include "scene.h"
#include "passado_steps.h"

void passado_emitter_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */
    Emitter *emitter = call->context;
    int finished, i;

    switch (emitter->state) {
    case PASSADO_EMITTER_START:
        emitter->timer = 0;
        emitter->state++;
        emitter->count = 0;
        /* fallthrough */
    case PASSADO_EMITTER_RUNS:
        if (emitter->timer > 0) {
            break;
        }
        if (emitter->batch[0].state == PASSADO_DONE) {
            passado_volley_start(&emitter->batch[0], emitter->source, emitter->target, emitter->targetChr, emitter->rotation);
            emitter->timer = 10;
            emitter->count++;
        }
        break;
    case PASSADO_EMITTER_END:
        finished = PASSADO_DONE;
        for (i = 0; i < EMITTER_VOLLEYS; i++) {
            finished &= emitter->batch[i].state & PASSADO_DONE;
        }
        if (finished != 0) {
            ego_task_unlink(call->task);
            emitter->state = PASSADO_DONE;
        }
        break;
    }
    emitter->timer--;
}

void passado_emitter_start(Emitter *emitter, EgoStdMat *source, EgoStdMat *target, EgoChr *targetChr, EgoIVec *rotation)
{
    int i;

    ego_task_init(&emitter->task, passado_emitter_task, emitter);
    ego_task_push_back(&g_task_tag, &emitter->task);

    for (i = EMITTER_VOLLEYS - 1; i >= 0; i--) {
        emitter->batch[i].state = PASSADO_DONE;
    }
    emitter->rotation = rotation;
    emitter->targetChr = targetChr;
    emitter->target = target;
    emitter->source = source;
    emitter->state = PASSADO_EMITTER_START;
}
