/* Shared: the camera editor of the debug build, on the first two pads. */
#include "scene_camera.h"
#include "p8_math.h"
#include "ffx/op_pad.h"

#include "ovl_vec.h"
#include "ovl_resident.h"
extern int g_camera_marker_enabled;
extern char g_msg_field_len[];
extern char g_msg_camera_edit_head[];
extern char g_msg_camera_active[];
extern char g_msg_camera_move_eye[];
extern char g_msg_camera_move_ref[];
extern char g_msg_camera_log_frame[];
extern char g_msg_camera_log_angles[];
extern char g_msg_camera_log_eye[];
extern char g_msg_camera_log_ref[];
extern char g_msg_camera_log_dist[];
extern char g_msg_camera_angles[];
extern char g_msg_camera_eye[];
extern char g_msg_camera_ref[];
extern char g_msg_camera_dist[];
extern char g_msg_camera_key_eye[];
extern char g_msg_camera_key_ref[];
extern char g_msg_camera_edit_tail[];
extern int g_effect_camera_id;
extern Vec3 g_camera_edit_eyes[];
extern Vec3 g_camera_edit_refs[];
extern float g_camera_edit_rolls[];
extern float g_camera_edit_depths[];
extern int g_camera_edit_last_key;

u16 scene_pad_get_held(int);
u16 scene_pad_get_trigger(int);
int effect_camera_get_active_index(void);
int effect_camera_set_active(int);
SceneCamera *scene_camera_get_slot(int);
void vec3_dir_to_pitch_yaw(float *, float *, float *);
void effect_camera_track_set_table(SceneCamera *, int, Vec3 *, int, int);
void effect_camera_roll_set_table(SceneCamera *, float *, int, int);
void effect_camera_depth_set_table(SceneCamera *, float *, int, int);
void effect_get_map_center(float *);
float vec3_distance(float *, float *);

void op_num(const char *, ...);
void Cam_GetPos(u32, int, float *, float *, float *);

void scene_camera_debug_edit_update(void)
{
    float mtx[16];
    float vec[4];
    float ang[4];
    float camera_pos[4];
    float map_center[4];
    int pad0_held, pad0_trigger, pad1_held, pad1_trigger;
    int toggle_marker;
    SceneCamera *cam;
    float angle_step, move_step;
    int i;

    pad0_held = scene_pad_get_held(0);
    pad0_trigger = scene_pad_get_trigger(0);
    pad1_held = scene_pad_get_held(1);
    pad1_trigger = scene_pad_get_trigger(1);

    op_num(g_msg_camera_edit_head);
    op_num(g_msg_camera_active, effect_camera_get_active_index());

    if (pad1_trigger & OP_PAD_TRIANGLE) {
        if (effect_camera_get_active_index() == 0) {
            effect_camera_set_active(1);
        } else {
            effect_camera_set_active(0);
        }
    }

    toggle_marker = pad1_trigger & OP_PAD_R2;
    if (toggle_marker) {
        if (g_camera_marker_enabled == 1) {
            g_camera_marker_enabled = 0;
        } else {
            g_camera_marker_enabled = 1;
        }
    }

    cam = scene_camera_get_slot(-1);
    if (pad0_trigger & OP_PAD_TRIANGLE) {
        cam->targetSelect = (cam->targetSelect + 1) & 1;
    }
    if (cam->targetSelect == 0) {
        op_num(g_msg_camera_move_eye);
    } else {
        op_num(g_msg_camera_move_ref);
    }

    if (pad0_held & OP_PAD_CROSS) {
        angle_step = 0.034906585f;
        move_step = 4.0f;
    } else {
        angle_step = 0.00087266468f;
        move_step = 0.1f;
    }

    if (pad1_held & OP_PAD_RIGHT) {
        wrap_angle(&cam->roll, angle_step);
    } else if (pad1_held & OP_PAD_LEFT) {
        wrap_angle(&cam->roll, -angle_step);
    }
    if (pad1_trigger & OP_PAD_CROSS) {
        cam->roll = 0.0f;
    }

    vec[0] = 0.0f;
    vec[1] = 0.0f;
    vec[2] = 0.0f;
    vec[3] = 1.0f;

    if (!(pad0_held & OP_PAD_L1)) {
        if (!(pad0_held & OP_PAD_L2)) {
            float *dst = (cam->targetSelect == 0) ? cam->eye : cam->ref;
            if (pad0_held & OP_PAD_RIGHT) {
                vec[0] = -move_step;
            } else if (pad0_held & OP_PAD_LEFT) {
                vec[0] = move_step;
            }
            if (cam->targetSelect == 1) {
                vec[0] = -vec[0];
            }
            if (pad0_held & OP_PAD_R1) {
                vec[2] = move_step;
            } else if (pad0_held & OP_PAD_R2) {
                vec[2] = -move_step;
            }
            if (pad0_held & OP_PAD_UP) {
                dst[1] -= move_step;
            } else if (pad0_held & OP_PAD_DOWN) {
                dst[1] += move_step;
            }
            if (cam->targetSelect == 0) {
                sceVu0UnitMatrix(mtx);
                sceVu0RotMatrixY(mtx, mtx, cam->yaw);
                sceVu0ApplyMatrix(vec, mtx, vec);
            }
            dst[0] += vec[0];
            dst[1] += vec[1];
            dst[2] += vec[2];
            vec3_dir_to_pitch_yaw(ang, cam->eye, cam->ref);
            cam->pitch = ang[0];
            cam->yaw = ang[1];
        } else {
            if (pad0_held & OP_PAD_RIGHT) {
                wrap_angle(&cam->yaw, angle_step);
            } else if (pad0_held & OP_PAD_LEFT) {
                wrap_angle(&cam->yaw, -angle_step);
            }
            if (pad0_held & OP_PAD_UP) {
                wrap_angle(&cam->pitch, -angle_step);
            } else if (pad0_held & OP_PAD_DOWN) {
                wrap_angle(&cam->pitch, angle_step);
            }
            vec[2] = -cam->dist;
            if (pad0_held & OP_PAD_R1) {
                vec[2] += move_step;
            } else if (pad0_held & OP_PAD_R2) {
                vec[2] -= move_step;
            }
            sceVu0UnitMatrix(mtx);
            sceVu0RotMatrixX(mtx, mtx, cam->pitch);
            sceVu0RotMatrixY(mtx, mtx, cam->yaw);
            mtx[12] = cam->eye[0];
            mtx[13] = cam->eye[1];
            mtx[14] = cam->eye[2];
            sceVu0ApplyMatrix(cam->ref, mtx, vec);
        }
    }

    if (pad1_held & OP_PAD_UP) {
        cam->screenDepth += 10.0f;
    } else if (pad1_held & OP_PAD_DOWN) {
        cam->screenDepth -= 10.0f;
    }

    if (pad1_trigger & OP_PAD_SQUARE) {
        printf(g_msg_camera_log_frame, cam->frame);
        printf(g_msg_camera_log_angles, cam->pitch, cam->yaw, cam->roll);
        printf(g_msg_camera_log_eye, cam->eye[0], cam->eye[1], cam->eye[2]);
        printf(g_msg_camera_log_ref, cam->ref[0], cam->ref[1], cam->ref[2]);
        printf(g_msg_camera_log_dist, cam->dist, cam->screenDepth);
    } else if (pad1_trigger & OP_PAD_R1) {
        if (g_camera_edit_last_key >= 0) {
            g_camera_edit_last_key--;
        }
    } else if (!toggle_marker && (pad1_trigger & OP_PAD_L2)) {
        if (g_camera_edit_last_key >= 0) {
            effect_camera_track_set_table(cam, 0, g_camera_edit_eyes, g_camera_edit_last_key + 1, 32);
            effect_camera_track_set_table(cam, 1, g_camera_edit_refs, g_camera_edit_last_key + 1, 32);
            effect_camera_roll_set_table(cam, g_camera_edit_rolls, g_camera_edit_last_key + 1, 32);
            effect_camera_depth_set_table(cam, g_camera_edit_depths, g_camera_edit_last_key + 1, 32);
        }
    }

    sceVu0SubVector(vec, cam->ref, cam->eye);
    cam->dist = sqrt(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);

    op_num(g_msg_camera_angles, cam->pitch, cam->yaw, cam->roll);
    op_num(g_msg_camera_eye, cam->eye[0], cam->eye[1], cam->eye[2]);
    op_num(g_msg_camera_ref, cam->ref[0], cam->ref[1], cam->ref[2]);
    op_num(g_msg_camera_dist, cam->dist, cam->screenDepth);

    map_center[0] = 0.0f;
    map_center[1] = 0.0f;
    map_center[2] = 0.0f;
    map_center[3] = 1.0f;
    effect_get_map_center(map_center);
    Cam_GetPos(g_effect_camera_id, 1, &camera_pos[0], &camera_pos[1], &camera_pos[2]);
    camera_pos[3] = 1.0f;
    camera_pos[1] = 0.0f;
    op_num(g_msg_field_len, vec3_distance(map_center, camera_pos));

    for (i = 0; i <= g_camera_edit_last_key; i++) {
        Vec3 *p = &g_camera_edit_eyes[i];
        op_num(g_msg_camera_key_eye, p->x, p->y, p->z, g_camera_edit_rolls[i]);
        p = &g_camera_edit_refs[i];
        op_num(g_msg_camera_key_ref, p->x, p->y, p->z, g_camera_edit_depths[i]);
    }
    op_num(g_msg_camera_edit_tail);
}
