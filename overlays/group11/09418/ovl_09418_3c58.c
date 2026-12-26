/* Overlay 09418: collapse of the platform at Geosgano, the particles round the falling Tidus: first in the air, then
 * the splash when he reaches the surface of the water. */
#include "collapse_scene.h"

extern EgoNdPart g_tidus_fall_part;
extern EgoNdPart g_water_entry_parts[2];
extern EgoIVec g_water_surface_rot_vec_data;
extern EgoStdMat g_tidus_fall_mat;
extern EgoStdMat g_water_entry_mats[2];

extern void EgoChrPos2_init(void *);

static __inline__ void chr_follow_pos_init(EgoPosNode50 *position, EgoNode *parent, EgoChr *chr)
{
    struct { EgoPosNode50 *position; EgoNode *parent; EgoChr *chr; } args;
    args.position = position;
    args.parent = parent;
    args.chr = chr;
    EgoChrPos2_init(&args);
}

/* The states; 10000 as in the scenes with named steps. */
enum {
    TIDUS_FALL_START = 0,
    TIDUS_FALL_STARTED = 10,
    TIDUS_FALL_WAITS = 11,
    TIDUS_FALL_WAITS_WATER = 12,
    TIDUS_FALL_END = 10000
};

void geosgano_tidus_fall_task(EgoTaskCall *call)
{
    TidusFall *fall = call->context;
    int i;

    switch (fall->state) {
    case TIDUS_FALL_START:
        ego_chr_init(&fall->chr, &g_scene_root, 0, 1);
        chr_follow_pos_init(&fall->chrPos, &g_scene_root, &fall->chr);
        fall->chrPos.mode = 1;
        fall->state = TIDUS_FALL_STARTED;
        fall->frames = 0;
        break;
    case TIDUS_FALL_STARTED:
        if (fall->frames < 4) {
            break;
        }
        fall->state = TIDUS_FALL_WAITS;
    case TIDUS_FALL_WAITS:
        /* after 80 frames a particle 20 units above the water, under him */
        if (fall->frames < 80) {
            break;
        }
        ego_vec_init(&g_part_transform_vecs[1], &g_scene_root);
        g_part_transform_vecs[1].v.x = 1.0f;
        g_part_transform_vecs[1].v.y = 1.0f;
        g_part_transform_vecs[1].v.z = 1.0f;
        g_part_transform_vecs[1].v.w = 0.06000000238f;

        ego_vec_init(&g_part_transform_vecs[2], &g_scene_root);
        sceVu0CopyVector(&g_part_transform_vecs[2].v, &fall->chrPos.position.v);
        g_part_transform_vecs[2].v.y = Sg_GetSuimen() - 20.1f;
        ego_std_mat_init(&g_tidus_fall_mat, &g_scene_root, &g_root_mat, &g_part_transform_vecs[2], &g_root_rot, &g_part_transform_vecs[1]);
        ego_part_init(&g_tidus_fall_part, &g_effect_root, &g_tidus_fall_mat, g_particle_cfg, &g_particle_heap_mgr, 2);

        fall->state++;
        break;
    case TIDUS_FALL_WAITS_WATER:
        /* he is in the water: the particles so far end, two of the splash begin */
        if (fall->chrPos.position.v.y < Sg_GetSuimen()) {
            break;
        }
        ego_part_free(&g_tidus_fall_part);
        ego_part_stop(&g_tidus_fall_part);
        for (i = 0; i < 7; i++) {
            ego_part_free(&g_water_surface_parts[i]);
            ego_part_stop(&g_water_surface_parts[i]);
        }

        ego_vec_init(&g_part_transform_vecs[3], &g_scene_root);
        g_part_transform_vecs[3].v.x = 1.0f;
        g_part_transform_vecs[3].v.y = 1.0f;
        g_part_transform_vecs[3].v.z = 1.0f;
        g_part_transform_vecs[3].v.w = 0.1f;

        ego_vec_init(&g_part_transform_vecs[4], &g_scene_root);
        sceVu0CopyVector(&g_part_transform_vecs[4].v, &fall->chrPos.position.v);
        g_part_transform_vecs[4].v.y += g_part_transform_vecs[3].v.y * 30.0f;
        ego_std_mat_init(&g_water_entry_mats[0], &g_scene_root, &g_root_mat, &g_part_transform_vecs[4], &g_root_rot, &g_part_transform_vecs[3]);
        ego_part_init(&g_water_entry_parts[0], &g_effect_root, &g_water_entry_mats[0], g_particle_cfg, &g_particle_heap_mgr, 0);

        g_part_transform_vecs[5].v.x = -101.5192413f;
        g_part_transform_vecs[5].v.y = -140.0f;
        g_part_transform_vecs[5].v.z = 119.7922821f;
        g_water_surface_rot_vec_data.v.x = 0;
        g_water_surface_rot_vec_data.v.y = -33280;
        g_water_surface_rot_vec_data.v.z = 0;
        ego_part_init(&g_water_entry_parts[1], &g_effect_root, &g_water_entry_mats[1], g_particle_cfg, &g_particle_heap_mgr, 9);

        fall->state = TIDUS_FALL_END;
        break;
    case TIDUS_FALL_END:
        ego_task_unlink(call->task);
        break;
    }
    fall->frames++;
}
