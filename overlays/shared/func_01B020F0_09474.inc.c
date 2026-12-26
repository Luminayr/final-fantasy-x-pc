/* The camera of the scene works in the space of Yuna: a matrix with her place and the yaw of the scene. Shared by the
 * long (09474) and the short (09644) Yojimbo summon. The includer declares EffectCamera, YojimboWork and what else is
 * used here. */
void yojimbo_summon_camera_init(void)
{
    YojimboWork *work = g_scene;
    EffectCamera *camera;

    effect_camera_init(0);
    camera = effect_camera_get_slot(0);
    camera->useTransform = 1;
    sceVu0UnitMatrix(camera);
    sceVu0RotMatrixY(camera, camera, work->yaw);
    copy_vec(&camera->transform.q[3], &work->yunaPosition);
}
