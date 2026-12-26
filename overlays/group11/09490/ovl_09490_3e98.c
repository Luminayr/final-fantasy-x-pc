#include "trail_scene.h"

void seeded_trail_init(SeededTrail *trail, ShapeAnimation *data)
{
    shape_player_init(&trail->animation, data);
    ResetSeededTrail(trail);
}
