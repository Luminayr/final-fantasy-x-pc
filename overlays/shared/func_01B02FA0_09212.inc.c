/* Summoning Bahamut: he comes down, lit, with trails behind the model, and two particles go with him. A task draws
 * him with a fade of 100 frames. Used by 09212 and 09643; the includer defines SHARED_FN and SHARED_S1 to
 * SHARED_S10, and declares FadeActor, FadeScene, ModelTrail, P8Task and what else is used here. */
#include "p8_math.h"

void SHARED_FN(void)
{
    FadeScene *scene = (FadeScene *)SHARED_S1;
    void *s4;
    ModelTrail *trail;
    FadeActor *first;
    FadeActor *second;
    P8Task *t;
    int i;

    s4 = *SHARED_S2(SHARED_S3, 8);
    trail = scene->set.trails;
    for (i = 0; i < 4; i++) {
        SHARED_S4(trail, s4);
        trail->steps = 150;
        trail->spacing = 2.0f;
        trail->startColor.rgba[3] = 0x18;
        trail++;
    }
    scene->set.enabled = 1;
    SHARED_S5(SHARED_S3, &scene->actors[1]);
    first = &scene->actors[6];
    SHARED_S6(SHARED_S3, first, 6, 0.3f, 0, 0, 0);
    MMI_COPY_VEC_A3(first->position, scene->origin);
    first->position[1] += -850.0f;
    first->rotation[1] = scene->set.yaw;
    first->scale[1] *= 1.5f;
    second = &scene->actors[7];
    SHARED_S6(SHARED_S3, second, 7, 0.075f, 0, 0, 0);
    MMI_COPY_VEC_A3(second->position, scene->origin);
    second->position[1] += -1070.0f;
    second->rotation[1] = scene->set.yaw;
    scene->position[1] = scene->origin[1] - 1100.0f;
    scene->angles[1] = wrapped_angle(scene->set.yaw + 2.8274333f); /* 162 degrees */
    SHARED_S7(-1, scene->model, scene->angles);
    INIT_TRAIL_LIGHTING(scene);
    scene->set.state = 1;
    scene->set.fadeFrames = 100;
    t = SHARED_S8(SHARED_S9);
    scene->set.drawTask = t;
    SHARED_S10(t);
}
