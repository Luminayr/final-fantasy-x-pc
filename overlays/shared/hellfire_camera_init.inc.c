/* Shared: the camera of the scene stands at its start and looks along its heading. The includer declares
 * ParticleMeshTransform, ParticleScene9607 and what else is used here. */
void hellfire_camera_init(void)
{
    ParticleScene9607 *scene = g_scene_work;
    ParticleMeshTransform *camera;

    effect_camera_init(0);
    camera = effect_camera_get_slot(0);
    camera->active = 1;
    sceVu0UnitMatrix(camera->matrix);
    sceVu0RotMatrixY(camera->matrix, camera->matrix, scene->heading);
    MMI_COPY_VEC_A3(camera->matrix[3], scene->start);
}
