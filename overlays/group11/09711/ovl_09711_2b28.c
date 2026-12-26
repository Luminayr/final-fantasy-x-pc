/* Overlay 09711: Delta Attack, the editor of the scene camera for debugging. The first pad moves and turns the eye or
 * the point it looks at, the second one sets roll and depth, prints the values and plays the keys g_camera_edit_*. */
#include "scene_camera.h"
#include "p8_math.h"
#include "ffx/op_pad.h"

#include "ovl_vec.h"
#include "ovl_resident.h"
#include "externs.h"
extern int g_camera_marker_enabled;
extern char g_msg_ka_camera_info[];
extern char g_msg_now_cam[];
extern char g_msg_mode_cam[];
extern char g_msg_mode_ref[];
extern char g_msg_tick[];
extern char g_msg_dump_ang[];
extern char g_msg_dump_pos[];
extern char g_msg_dump_lok[];
extern char g_msg_dump_len_projection[];
extern char g_msg_ang[];
extern char g_msg_pos[];
extern char g_msg_lok[];
extern char g_msg_len_projection[];
extern char g_msg_key_cam[];
extern char g_msg_key_lok[];
extern char g_msg_ka_camera_info_end[];
extern Vec3 g_camera_edit_eye_keys[];
extern Vec3 g_camera_edit_ref_keys[];
extern float g_camera_edit_roll_keys[];
extern float g_camera_edit_depth_keys[];
extern int g_camera_edit_last_key;

u16 scene_pad_get_held(int);
u16 scene_pad_get_trigger(int);
int effect_camera_get_active_index(void);
int effect_camera_set_active(int);
SceneCamera *scene_camera_get_slot(int);
void op_num(const char *, ...);
void vec3_dir_to_pitch_yaw(float *, float *, float *);
void effect_camera_track_set_table(SceneCamera *, int, Vec3 *, int, int);
void effect_camera_roll_set_table(SceneCamera *, float *, int, int);
void effect_camera_depth_set_table(SceneCamera *, float *, int, int);
void effect_get_map_center(float *);
void Cam_GetPos(u32, int, float *, float *, float *);
float vec3_distance(float *, float *);

void scene_camera_debug_print_edit(void)
{
    float rotation[16];
    float move[4];
    float angles[4];
    float camPos[4];
    float mapCenter[4];
    int held0;
    int trigger0;
    int held1;
    int trigger1;
    int markerButton;
    SceneCamera *camera;
    float turnStep;
    float moveStep;
    int i;

    held0 = scene_pad_get_held(0);
    trigger0 = scene_pad_get_trigger(0);
    held1 = scene_pad_get_held(1);
    trigger1 = scene_pad_get_trigger(1);

    op_num(g_msg_ka_camera_info);
    op_num(g_msg_now_cam, effect_camera_get_active_index());

    /* second pad: triangle changes between cameras 0 and 1, R2 switches the marker on and off */
    if (trigger1 & OP_PAD_TRIANGLE) {
        if (effect_camera_get_active_index() == 0) {
            effect_camera_set_active(1);
        } else {
            effect_camera_set_active(0);
        }
    }
    markerButton = trigger1 & OP_PAD_R2;
    if (markerButton) {
        if (g_camera_marker_enabled == 1) {
            g_camera_marker_enabled = 0;
        } else {
            g_camera_marker_enabled = 1;
        }
    }
    camera = scene_camera_get_slot(-1);
    /* first pad: triangle changes between the eye and the point it looks at */
    if (trigger0 & OP_PAD_TRIANGLE) {
        camera->targetSelect = (camera->targetSelect + 1) & 1;
    }
    if (camera->targetSelect == 0) {
        op_num(g_msg_mode_cam);
    } else {
        op_num(g_msg_mode_ref);
    }
    /* cross on the first pad: 40 times faster, 2 degrees and 4 units a frame */
    if (held0 & OP_PAD_CROSS) {
        turnStep = 0.034906585f;
        moveStep = 4.0f;
    } else {
        turnStep = 0.00087266468f;
        moveStep = 0.1f;
    }
    /* second pad: left and right turn the roll, cross sets it to 0 */
    if (held1 & OP_PAD_RIGHT) {
        wrap_angle(&camera->roll, turnStep);
    } else if (held1 & OP_PAD_LEFT) {
        wrap_angle(&camera->roll, -turnStep);
    }
    if (trigger1 & OP_PAD_CROSS) {
        camera->roll = 0.0f;
    }
    move[0] = 0.0f;
    move[3] = 1.0f;
    move[1] = 0.0f;
    move[2] = 0.0f;
    /* while L1 is held on the first pad, eye and point stay; the second pad still works */
    if (!(held0 & OP_PAD_L1)) {
        if (!(held0 & OP_PAD_L2)) {
            /* Without L2 the chosen point moves: the eye turned by the yaw, the other one along the axes of the
             * world. */
            float *point = (camera->targetSelect == 0) ? camera->eye : camera->ref;
            if (held0 & OP_PAD_RIGHT) {
                move[0] = -moveStep;
            } else if (held0 & OP_PAD_LEFT) {
                move[0] = moveStep;
            }
            if (camera->targetSelect == 1) {
                move[0] = -move[0];
            }
            if (held0 & OP_PAD_R1) {
                move[2] = moveStep;
            } else if (held0 & OP_PAD_R2) {
                move[2] = -moveStep;
            }
            if (held0 & OP_PAD_UP) {
                point[1] -= moveStep;
            } else if (held0 & OP_PAD_DOWN) {
                point[1] += moveStep;
            }
            if (camera->targetSelect == 0) {
                sceVu0UnitMatrix(rotation);
                sceVu0RotMatrixY(rotation, rotation, camera->yaw);
                sceVu0ApplyMatrix(move, rotation, move);
            }
            point[0] += move[0];
            point[1] += move[1];
            point[2] += move[2];
            vec3_dir_to_pitch_yaw(angles, camera->eye, camera->ref);
            camera->pitch = angles[0];
            camera->yaw = angles[1];
        } else {
            /* with L2 the view turns, the eye stays; R1 and R2 change the distance of the point it looks at */
            if (held0 & OP_PAD_RIGHT) {
                wrap_angle(&camera->yaw, turnStep);
            } else if (held0 & OP_PAD_LEFT) {
                wrap_angle(&camera->yaw, -turnStep);
            }
            if (held0 & OP_PAD_UP) {
                wrap_angle(&camera->pitch, -turnStep);
            } else if (held0 & OP_PAD_DOWN) {
                wrap_angle(&camera->pitch, turnStep);
            }
            move[2] = -camera->dist;
            if (held0 & OP_PAD_R1) {
                move[2] += moveStep;
            } else if (held0 & OP_PAD_R2) {
                move[2] -= moveStep;
            }
            sceVu0UnitMatrix(rotation);
            sceVu0RotMatrixX(rotation, rotation, camera->pitch);
            sceVu0RotMatrixY(rotation, rotation, camera->yaw);
            rotation[12] = camera->eye[0];
            rotation[13] = camera->eye[1];
            rotation[14] = camera->eye[2];
            sceVu0ApplyMatrix(camera->ref, rotation, move);
        }
    }
    /* second pad: up and down change the depth, square prints the values, R1 takes the last key away, L2 plays the
     * keys */
    if (held1 & OP_PAD_UP) {
        camera->screenDepth += 10.0f;
    } else if (held1 & OP_PAD_DOWN) {
        camera->screenDepth -= 10.0f;
    }
    if (trigger1 & OP_PAD_SQUARE) {
        printf(g_msg_tick, camera->frame);
        printf(g_msg_dump_ang, (double)camera->pitch, (double)camera->yaw, (double)camera->roll);
        printf(g_msg_dump_pos, (double)camera->eye[0], (double)camera->eye[1], (double)camera->eye[2]);
        printf(g_msg_dump_lok, (double)camera->ref[0], (double)camera->ref[1], (double)camera->ref[2]);
        printf(g_msg_dump_len_projection, (double)camera->dist, (double)camera->screenDepth);
    } else if (trigger1 & OP_PAD_R1) {
        if (g_camera_edit_last_key >= 0) {
            g_camera_edit_last_key--;
        }
    } else if (!markerButton && (trigger1 & OP_PAD_L2)) {
        if (g_camera_edit_last_key >= 0) {
            effect_camera_track_set_table(camera, 0, g_camera_edit_eye_keys, g_camera_edit_last_key + 1, 32);
            effect_camera_track_set_table(camera, 1, g_camera_edit_ref_keys, g_camera_edit_last_key + 1, 32);
            effect_camera_roll_set_table(camera, g_camera_edit_roll_keys, g_camera_edit_last_key + 1, 32);
            effect_camera_depth_set_table(camera, g_camera_edit_depth_keys, g_camera_edit_last_key + 1, 32);
        }
    }
    /* `move` is now the line from the eye to the point it looks at */
    sceVu0SubVector(move, camera->ref, camera->eye);
    camera->dist = (float)sqrt((double)(move[0] * move[0] + move[1] * move[1] + move[2] * move[2]));
    op_num(g_msg_ang, (double)camera->pitch, (double)camera->yaw, (double)camera->roll);
    op_num(g_msg_pos, (double)camera->eye[0], (double)camera->eye[1], (double)camera->eye[2]);
    op_num(g_msg_lok, (double)camera->ref[0], (double)camera->ref[1], (double)camera->ref[2]);
    op_num(g_msg_len_projection, (double)camera->dist, (double)camera->screenDepth);
    mapCenter[0] = 0.0f;
    mapCenter[1] = 0.0f;
    mapCenter[2] = 0.0f;
    mapCenter[3] = 1.0f;
    effect_get_map_center(mapCenter);
    Cam_GetPos(g_effect_camera_id, 1, &camPos[0], &camPos[1], &camPos[2]);
    camPos[3] = 1.0f;
    camPos[1] = 0.0f;
    op_num(g_msg_field_len, (double)vec3_distance(mapCenter, camPos));
    for (i = 0; i <= g_camera_edit_last_key; i++) {
        Vec3 *key = &g_camera_edit_eye_keys[i];
        op_num(g_msg_key_cam, (double)key->x, (double)key->y, (double)key->z, (double)g_camera_edit_roll_keys[i]);
        key = &g_camera_edit_ref_keys[i];
        op_num(g_msg_key_lok, (double)key->x, (double)key->y, (double)key->z, (double)g_camera_edit_depth_keys[i]);
    }
    op_num(g_msg_ka_camera_info_end);
}
