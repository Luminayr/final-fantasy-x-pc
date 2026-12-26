/* Shared: one frame of a camera: its tracks for eye, target, roll and depth, then the view. */
#include "scene_camera.h"
#include "vector_ops.h"

extern char g_msg_camera_bad_mode[];
extern char g_kacam_file_name[];
extern char g_msg_field_len[];
extern int g_effect_camera_id;

int Sg_GetCurExecFrames(void);
void effect_camera_track_step_checked(CameraTrack *, float *);
void effect_camera_roll_step_checked(CameraRoll *, float *);
void effect_camera_depth_step_checked(CameraDepth *, float *);
void effect_camera_shake_apply(SceneCamera *);
int printf(const char *, ...);
void effect_debug_error_screen(int, const char *, int);
void sceVu0ApplyMatrix(void *, void *, void *);
void MsCameraSetRect(int, int, void *);
void MsCameraSetRoll(int, float);
void MsCameraSetScrDpt(int, float);
void effect_get_map_center(void *);
void Cam_GetPos(u32, int, float *, float *, float *);
float vec3_distance(void *, void *);
void op_num(const char *, ...);

void scene_camera_update_slot(SceneCamera *s)
{
    float eye[4] __attribute__((aligned(16)));
    float ref[4] __attribute__((aligned(16)));
    int cam;

    if (Sg_GetCurExecFrames() != 0) {
        u8 mode;
        effect_camera_track_step_checked(&s->refTrack, s->ref);
        effect_camera_track_step_checked(&s->eyeTrack, s->eye);
        effect_camera_roll_step_checked(&s->rollTrack, &s->roll);
        effect_camera_depth_step_checked(&s->depthTrack, &s->screenDepth);
        mode = s->mode;
        if (mode != 0) {
            if (mode == 1) {
                effect_camera_shake_apply(s);
            } else {
                printf(g_msg_camera_bad_mode, mode);
                effect_debug_error_screen(14, g_kacam_file_name, 305);
            }
        }
    }
    if (s->active == 1) {
        if (s->useMatrix == 0) {
            copy_vec(eye, s->eye);
            copy_vec(ref, s->ref);
        } else {
            sceVu0ApplyMatrix(eye, s->transform, s->eye);
            sceVu0ApplyMatrix(ref, s->transform, s->ref);
        }
        cam = g_effect_camera_id;
        MsCameraSetRect(cam, 1, eye);
        MsCameraSetRect(cam, 0, ref);
        MsCameraSetRoll(cam, s->roll);
        MsCameraSetScrDpt(cam, s->screenDepth);
        ref[0] = 0.0f;
        ref[1] = 0.0f;
        ref[2] = 0.0f;
        ref[3] = 1.0f;
        effect_get_map_center(ref);
        Cam_GetPos(g_effect_camera_id, 1, &eye[0], &eye[1], &eye[2]);
        eye[3] = 1.0f;
        eye[1] = 0.0f;
        op_num(g_msg_field_len, vec3_distance(ref, eye));
    }
}
