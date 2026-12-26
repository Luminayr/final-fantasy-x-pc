/* Shared: makes camera id the active one and returns the number of the one before. */
#include "scene_camera.h"

extern s32 g_active_camera_index;
extern SceneCamera g_scene_cameras[4];
extern char g_msg_illegal_camera_no[];
extern char g_kacam_file_name[];
extern int printf(char *, ...);
extern void effect_debug_error_screen(int, const char *, int);

static inline SceneCamera *get_slot(int i)
{
    return &g_scene_cameras[i];
}

int effect_camera_set_active(int id)
{
    int old;

    if (id >= 4) {
        printf(g_msg_illegal_camera_no, id);
        effect_debug_error_screen(15, g_kacam_file_name, 384);
    }
    old = g_active_camera_index;
    g_active_camera_index = id;
    get_slot(old)->active = 0;
    get_slot(id)->active = 1;
    return old;
}
