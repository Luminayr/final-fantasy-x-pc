#include "scene_objects.h"

void scene_actors_place_in_circle(SceneActor *a0, int a1, float *a2, u16 a3, u16 a4, float radius);

void scene_formation_place_circle(SceneActor *a0, int a1, float *a2, u16 a3, u16 a4, float radius)
{
    scene_actors_place_in_circle(a0, a1, a2, a3, a4, radius);
}
