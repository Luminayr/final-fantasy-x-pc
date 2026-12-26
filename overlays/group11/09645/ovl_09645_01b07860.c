/* Group 11 effect 09645: start of a summoning of Anima. It is the first entry of the header of the overlay, but no
 * command uses this effect. */
#include "p8_particle_setup.h"
#include "particle_runtime.h"
#include "ego_objects.h"
#include "ego_trail.h"
#include "ffx/oef2.h"
#include "ego_targets_init.h"
#include "anima_summon.h"
#include "ovl_resident.h"

extern void *g_packet_buf_start;
extern PppPropOps g_particle_prop_ops;
extern struct Oef2Hdr *g_effect_oef2;
extern struct Oef2Hdr *g_sound_oef2;
extern int g_caster_id;         /* Anima */
extern u8 g_target_ids;         /* the summoner */
extern struct Chr *g_caster_chr;
extern struct Chr *g_target_chr;
extern EgoTaskTag g_precam_task_tag;
extern EgoTaskTag g_task_tag;
extern EgoNode g_scene_root;
extern EgoNode g_precam_scene_root;
extern EgoNode g_effect_root;
extern EgoNode g_precam_effect_root;
extern EgoVec g_ego_unit_scale;
extern EgoIVec g_root_rot;
extern EgoStdMat g_root_mat;
extern EgoFloat4 g_caster_btl_pos;
extern EgoVec g_above_caster_pos;
extern EgoVec g_scene_origin_pos;
extern EgoStdMat g_scene_origin_pos_mat;
extern EgoIVec g_scene_origin_rot;
extern EgoStdMat g_scene_origin_mat;
extern EgoSumVec g_anima_pos;
extern EgoVec g_anima_pos_offset;
extern EgoVec g_anima_scale;
extern EgoIVec g_anima_rot;
extern EgoStdMat g_anima_mat;
extern EgoVec g_caster_scale;
extern EgoVec g_caster_pos;
extern EgoIVec g_caster_rot;
extern EgoStdMat g_caster_mat;
extern EgoBonePos g_caster_bone_pos;
extern EgoVec g_target_scale;
extern EgoVec g_target_pos;
extern EgoIVec g_target_rot;
extern EgoStdMat g_target_mat;
extern EgoChr g_target_ego_chr;
extern AnimaCamera g_camera_task;
extern AnimaScene g_scene_work;
extern HeapMgr g_particle_heap_mgr;
extern HeapCfg *g_particle_cfg;
extern u8 g_work_mem[];
extern u8 g_packet_buf[];

void Sg_AccSetClear(s32, s32, s32, s32);
int MsGetChrScale(s32, EgoFloat4 *);
int MsGetChrDir(s32, float *);
void MsBattleSpecialCameraPause(s32);

void unused_anima_summon_camera_start(AnimaCamera *);
void unused_anima_summon_scene_start(AnimaScene *);

s32 unused_anima_summon_init(int effect_id)
{
    float direction;

    ego_targets_init_battle(effect_id);
    g_packet_buf_start = g_packet_buf;
    op_oef2_set2(g_effect_oef2);
    op_oef2_set2(g_sound_oef2);
    g_particle_cfg = P8ParticleConfig(g_effect_oef2, 0);
    _pppInitData(g_particle_cfg, &g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_work_mem, 0x100000);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 0xB, OEF2_USER_EGO);
    op_oef2_sound_cue_multi(g_sound_oef2, 0, 0x3E8, OEF2_USER_EGO);
    op_oef2_stream_cue(op_oef2_a_get(g_sound_oef2, OEF2_TABLE_SOUNDS, 1), 0, OEF2_USER_EGO);
    op_oef2_stream_cue(op_oef2_a_get(g_sound_oef2, OEF2_TABLE_SOUNDS, 2), 1, OEF2_USER_EGO);

    ego_task_tag_init(&g_precam_task_tag);
    ego_task_tag_init(&g_task_tag);

    ego_ctrl_init(&g_scene_root, 0);
    g_scene_root.b1B = 1;
    ego_ctrl_init(&g_precam_scene_root, 0);
    g_precam_scene_root.b1B = 1;
    ego_ctrl_init(&g_effect_root, 0);
    ego_ctrl_init(&g_precam_effect_root, 0);

    /* the place of Anima, and a point 600 units above it */
    MsGetChrBtlPos(g_caster_id, &g_caster_btl_pos.x);
    g_caster_btl_pos.w = 1.0f;

    ego_vec_init(&g_above_caster_pos, &g_scene_root);
    sceVu0CopyVector(&g_above_caster_pos.v, &g_caster_btl_pos);
    g_above_caster_pos.v.y -= 600.0f;

    ego_vec_init(&g_scene_origin_pos, &g_scene_root);
    sceVu0CopyVector(&g_scene_origin_pos.v, &g_caster_btl_pos);

    ego_std_mat_init(&g_scene_origin_pos_mat, &g_scene_root, &g_root_mat, &g_scene_origin_pos, &g_root_rot, &g_ego_unit_scale);

    /* Anima: place, size, angles and the matrix made of them */
    g_caster_chr = MsGetChrHandle(g_caster_id);

    ego_vec_init(&g_caster_pos, &g_scene_root);
    *(u_long128 *)&g_caster_pos.v = *(u_long128 *)&g_caster_btl_pos;

    ego_vec_init(&g_caster_scale, &g_scene_root);
    MsGetChrScale(g_caster_id, &g_caster_scale.v);
    g_caster_scale.v.w = 0.001f;

    ego_ivec_init(&g_caster_rot, &g_scene_root);
    g_caster_rot.v.x = 0;
    MsGetChrDir(g_caster_id, &direction);
    g_caster_rot.v.z = 0;
    g_caster_rot.v.y = (s32)((4.712389f - direction) * 32768.0f / 3.1415927f);

    ego_std_mat_init(&g_caster_mat, &g_scene_root, &g_root_mat, &g_caster_pos, &g_caster_rot, &g_caster_scale);
    g_caster_mat.order = 1;

    ego_bone_pos_init(&g_caster_bone_pos, &g_scene_root, g_caster_chr, 0x6B);

    /* the scene has its origin at Anima and is turned like her */
    ego_ivec_init(&g_scene_origin_rot, &g_scene_root);
    g_scene_origin_rot.v.x = g_caster_rot.v.x;
    g_scene_origin_rot.v.y = g_caster_rot.v.y;
    g_scene_origin_rot.v.z = g_caster_rot.v.z;
    ego_std_mat_init(&g_scene_origin_mat, &g_scene_root, &g_root_mat, &g_scene_origin_pos, &g_scene_origin_rot, &g_ego_unit_scale);

    /* the summoner at the origin of the scene */
    g_target_chr = MsGetChrHandle(g_target_ids);
    ego_vec_init(&g_target_pos, &g_scene_root);
    g_target_pos.v.w = 1.0f;
    g_target_pos.v.x = 0.0f;
    g_target_pos.v.y = 0.0f;
    g_target_pos.v.z = 0.0f;

    ego_vec_init(&g_target_scale, &g_scene_root);
    MsGetChrScale(g_target_ids, &g_target_scale.v);
    g_target_scale.v.w = 0.001f;

    ego_ivec_init(&g_target_rot, &g_scene_root);
    g_target_rot.v.x = 0;
    g_target_rot.v.y = 0;
    g_target_rot.v.z = 0;

    ego_std_mat_init(&g_target_mat, &g_scene_root, &g_scene_origin_mat, &g_target_pos, &g_target_rot, &g_target_scale);
    g_target_mat.order = 1;

    /* the extra model: four times the size of Anima, high above her */
    ChN_ReadSystemMGRPstart(0x300F, 1);
    Ch_DataRead(0x300F);

    ego_ivec_init(&g_anima_rot, &g_scene_root);
    g_anima_rot.v.x = 0;
    g_anima_rot.v.y = 0;
    g_anima_rot.v.z = 0;

    ego_vec_init(&g_anima_scale, &g_scene_root);
    sceVu0CopyVector(&g_anima_scale.v, &g_caster_scale.v);
    g_anima_scale.v.w *= 4.0f;

    ego_vec_init(&g_anima_pos_offset, &g_scene_root);
    g_anima_pos_offset.v.x = 0.0f;
    g_anima_pos_offset.v.z = 0.0f;
    g_anima_pos_offset.v.y = g_caster_scale.v.y * -350.0f;
    g_anima_pos_offset.v.w = 0.0f;

    ego_sum_vec_init(&g_anima_pos, &g_scene_root, &g_anima_pos_offset, &g_above_caster_pos);

    ego_std_mat_init(&g_anima_mat, &g_scene_root, &g_root_mat, &g_anima_pos.base, &g_anima_rot, &g_anima_scale);
    g_anima_mat.order = 1;

    /* from here on the tasks of scene and camera do the rest */
    MsBattleSpecialCameraPause(1);
    Sg_AccSetClear(1, 0, 0, 0);
    ego_chr_init(&g_target_ego_chr, &g_scene_root, g_target_ids, 0);
    unused_anima_summon_scene_start(&g_scene_work);
    unused_anima_summon_camera_start(&g_camera_task);
    return 0;
}
