#include "aerospark_uw_work.h"
#include "aerospark_uw_steps.h"

void aerospark_uw_camera_start(CameraWork *work)
{
    EgoFloat4 matrix[4];        /* DEBT(PADDING): not used, as in aerospark_uw_camera_task */
    EgoFloat4 vectors[3];       /* DEBT(PADDING): not used */

    ego_task_init(&work->task, aerospark_uw_camera_task, work);
    ego_task_push_back(&g_precam_task_tag, &work->task);
    work->totalFrames = 0;
    work->state = AEROSPARK_CAMERA_FIRST_SHOT;
}
