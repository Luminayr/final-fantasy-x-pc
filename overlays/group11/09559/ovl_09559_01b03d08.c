/* The same in 5 overlays (units.json lists them), here for 09559 (Delta Attack): one step of a camera track along a
 * table of points, with the time taken from a curve. It ends at the last point. */
#include "camera_track_modes.h"
#include "scene_camera.h"
#include "p8_api.h"

void effect_camera_track_step_table_eased(CameraTrack *track, float *out) {
    CameraPoint *point = track->points;
    if (--track->remaining != 0) {
        float *curve;
        float t;
        track->phase += track->step;
        curve = track->curve;
        t = curve_blend_5pt(curve[0], curve[1], curve[2], curve[3], curve[4], track->phase);
        if (t >= (float)track->count) {
            t = (float)track->count - 1e-6;
        }
        out[0] = float_table_sample_smooth(t, &point->x, track->count, 3);
        out[1] = float_table_sample_smooth(t, &point->y, track->count, 3);
        out[2] = float_table_sample_smooth(t, &point->z, track->count, 3);
    } else {
        track->mode = CAMERA_TRACK_STILL;
        point += track->count - 1;
        out[0] = point->x;
        out[1] = point->y;
        out[2] = point->z;
    }
}
