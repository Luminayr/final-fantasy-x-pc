#include "common.h"

/* One step of a camera sequence. curve is 0 for a linear move. */
typedef struct {
    float *eye;
    int eyeCount;
    float *ref;
    int refCount;
    float *curve;
    float depth[2];
    float roll[2];
    int unk24;
    int end;
} CameraKeyframe;

extern void scene_camera_set_eye_table_until(void *, int, int);
extern void scene_camera_set_ref_table_until(void *, int, int);
extern void scene_camera_set_depth_lerp_until(float, float, int);
extern void scene_camera_set_eye_table_eased_until(void *, void *, int, int);
extern void scene_camera_set_ref_table_eased_until(void *, void *, int, int);
extern void scene_camera_set_depth_table_eased_until(void *, void *, int, int);
extern void scene_camera_set_roll_lerp_until(float, float, int);

void scene_camera_apply_keyframe(CameraKeyframe *key)
{
    if (key->curve == 0) {
        scene_camera_set_eye_table_until(key->eye, key->eyeCount, key->end);
        scene_camera_set_ref_table_until(key->ref, key->refCount, key->end);
        scene_camera_set_depth_lerp_until(key->depth[0], key->depth[1], key->end);
    } else {
        scene_camera_set_eye_table_eased_until(key->eye, key->curve, key->eyeCount, key->end);
        scene_camera_set_ref_table_eased_until(key->ref, key->curve, key->refCount, key->end);
        scene_camera_set_depth_table_eased_until(key->depth, key->curve, 2, key->end);
    }
    scene_camera_set_roll_lerp_until(key->roll[0], key->roll[1], key->end);
}
