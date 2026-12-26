/* Moves Yojimbo's place (casterPosition) 20 to the left and 10 forward, turned by the yaw of the scene. Shared by the
 * long (09474) and the short (09644) Yojimbo summon. The includer declares YojimboWork, g_scene and
 * vec3_add_rotated_offset. */
void yojimbo_summon_offset_yojimbo(void)
{
    float rotation[4];
    float offset[4];
    YojimboWork *work = g_scene;

    rotation[0] = 0.0f;
    rotation[1] = work->yaw;
    offset[0] = -20.0f;
    offset[2] = -10.0f;
    offset[3] = 1.0f;
    rotation[2] = 0.0f;
    rotation[3] = 0.0f;
    offset[1] = 0.0f;
    vec3_add_rotated_offset(rotation, work->casterPosition, offset);
}
