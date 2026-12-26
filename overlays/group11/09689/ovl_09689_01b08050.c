#include "death_scene.h"

#include "ovl_resident.h"
#include "externs.h"

void ego_death_cluster_task(EgoTaskCall *call) {
    DeathCluster *cluster = call->context;

    cluster->position.v.x = cluster->originX + (0.5f - (frnd() - 0.99f)) * 3.0f;
    cluster->position.v.z = cluster->originZ + (0.5f - (frnd() - 0.99f)) * 3.0f;

retry:
    switch (cluster->state) {
    case DEATH_FALL_SET_DELAY:
        cluster->timer = 30;
        cluster->state = DEATH_FALL_WAITS;
        break;
    case DEATH_FALL_WAITS:
        if (cluster->timer <= 0) {
            cluster->state = DEATH_FALL_START;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case DEATH_FALL_START:
        cluster->fallAcceleration = 0.005f;
        cluster->fallSpeed = 0.05f;
        cluster->timer = 180;
        cluster->state = DEATH_FALL_START_FADE;
        /* fallthrough */
    case DEATH_FALL_START_FADE:
        if (cluster->timer <= 0) {
            ego_chr_set_transparent(cluster->source, 0.0f, 64);
            cluster->sprites.fading = 1;
            cluster->timer = 64;
            cluster->state++;
        }
        /* fallthrough */
    case DEATH_FALL_FADES:
        cluster->fallSpeed += cluster->fallAcceleration;
        cluster->position.v.y += cluster->fallSpeed;
        cluster->rotation.v.z += 0x20;
        if (cluster->timer <= 0) {
            cluster->state = DEATH_FALL_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case DEATH_FALL_END:
        ego_task_unlink(call->task);
        ego_task_free(call->task);
        cluster->state = DEATH_FINISHED;
        break;
    }
    cluster->timer--;
}
