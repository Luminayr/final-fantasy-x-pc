/* The same in 5 overlays (units.json lists them), here for 09559 (Delta Attack): one step of the roll of a camera in
 * the way its mode says. */
#include "scene_camera.h"
#include "camera_track_modes.h"

extern char g_kacam_file_name[];
extern char g_msg_illegal_rot_camera_sts[];

void effect_camera_roll_step_lerp(CameraRoll *, float *);
void effect_camera_roll_step_table(CameraRoll *, float *);
int printf(const char *, ...);
void effect_debug_error_screen(int, const char *, int);

void effect_camera_roll_step_checked(CameraRoll *roll, float *out) {
    switch (roll->mode) {
        case CAMERA_ROLL_STILL:
            break;
        case CAMERA_ROLL_LERP:
            effect_camera_roll_step_lerp(roll, out);
            break;
        case CAMERA_ROLL_TABLE:
            effect_camera_roll_step_table(roll, out);
            break;
        default:
            printf(g_msg_illegal_rot_camera_sts, roll->mode);
            effect_debug_error_screen(14, g_kacam_file_name, 0x6BA);
            break;
    }
}
