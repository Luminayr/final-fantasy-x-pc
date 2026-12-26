#include "death_scene.h"
#include "externs.h"

extern void ego_death_burst_start(DeathBurst *, float *, float);

void ego_death_burst_spawner_task(EgoTaskCall *call) {
    EgoFloat4 matrix[4]; /* DEBT(PADDING): nothing uses these 96 bytes; ego_death_burst_spawner_start has a matrix and an offset here */
    EgoFloat4 offset;
    EgoFloat4 unused;
    DeathBurstSpawner *spawner = call->context;

    switch (spawner->state) {
    case DEATH_SPAWNER_START:
        spawner->state = DEATH_SPAWNER_RUNS;
        spawner->timer = 40;
        break;
    case DEATH_SPAWNER_RUNS:
        if (spawner->timer <= 0) {
            int index = spawner->count % 2;
            if (spawner->bursts[index].state == DEATH_FINISHED) {
                ego_death_burst_start(&spawner->bursts[index], spawner->position, 1.0f);
                spawner->timer = 55;
                spawner->count++;
            }
        }
        break;
    case DEATH_SPAWNER_END:
        ego_task_unlink(call->task);
        ego_task_free(call->task);
        spawner->state = DEATH_FINISHED;
        break;
    }
    spawner->timer--;
}
