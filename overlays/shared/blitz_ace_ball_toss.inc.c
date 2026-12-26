/* Blitz Ace, one frame of the tossed ball: it turns and moves in a straight line from pathStart to pathEnd in 45
 * frames. In the frames after that it is at pathStart again. Used by 09437 and 09494 (under water). The includer has
 * included scene.h. */
void blitz_ace_ball_toss_update(void)
{
    BlitzAceWork *work = g_scene_work;
    float t;

    if (work->pathFrames > 0) {
        work->pathFrames--;
        t = (float)work->pathFrames / 45.0f;
    } else {
        t = 1.0f;
    }
    lerp_vec(&work->ballPosition, work->pathStart.f, work->pathEnd.f, t);
    wrap_angle(&work->ballRotation.f[0], 0.9424779f);
    effect_target_make_scale_rot_mtx(1, &work->ballMatrix, &work->ballRotation);
}
