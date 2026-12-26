#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

struct Chr;
extern struct Chr *g_monster4_chr;
extern int g_effect_frame;
extern Slot80 g_sahagin_part;
extern Vec4 g_sahagin_part_pos;
extern char g_msg_sahagin_init[];

struct Chr;
struct Vec4;

int sahagin_eaten_sahagin_init(void)
{
    effect_debug_log(g_msg_sahagin_init, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppStartPart(&g_sahagin_part, 0x1000, PARTICLE_PART(g_particle_cfg->parts, SAHAGIN_EATEN_PARTICLE_SAHAGIN), 1);
    g_sahagin_part.pose.position.x = 0.0f;
    g_sahagin_part.pose.position.y = 0.0f;
    g_sahagin_part.pose.position.z = 0.0f;
    g_sahagin_part.pose.position.w = 1.0f;
    SetPartAngles(&g_sahagin_part, 0, 0, 0);
    SetPartScale(&g_sahagin_part, 0.125f);
    return 1;
}

int sahagin_eaten_sahagin_update(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(&g_pppScreenMatrix);
    MsCopyCameraMatrix(&g_pppCameraMatrix);
    Ch_ElemGetPos(g_monster4_chr, 0xB, 0, &g_sahagin_part_pos);
    g_sahagin_part.pose.position.x = g_sahagin_part_pos.x;
    g_sahagin_part.pose.position.y = g_sahagin_part_pos.y;
    g_sahagin_part.pose.position.z = g_sahagin_part_pos.z;
    return RunPart(&g_sahagin_part);
}
