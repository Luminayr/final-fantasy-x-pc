/* Effect 09525: the per-frame update of an event effect that no battle command uses. The event script picks the scene
 * with effect flags 0 to 7, 10 and 11; only one scene runs at a time, and flag 15 ends the effect. Flags 1 to 3 send
 * particle parts along spline paths, flags 6 and 7 also throw small shapes off the body of Tidus, and the others play
 * particle parts at fixed places. */
#include "particle_runtime.h"
#include "looping_particle.h"
#include "debris.h"
#include "vu0.h"
#include "externs.h"
#include "vu0_overlay.h"

extern void *g_pppPacketPtr;
extern PppPropOps g_particle_prop_ops[];
extern float g_flag3_path_points[];
extern float g_flag2_path_points[];
extern int g_flag2_next_part_index;
extern float g_flag1_path_points[];
extern float g_flag3_path_table[];
extern float g_flag2_path_table[];
extern float g_flag1_path_table[];
extern Slot80 g_flag0_part;
extern Slot80 g_flag1_path_part;
extern Slot80 g_flag2_trail_parts[8];
extern Slot80 g_flag3_path_part;
extern Slot80 g_flag4_part;
extern Slot80 g_flag5_part;
extern Slot80 g_flag6_fade_part;
extern Slot80 g_flag6_tidus_part;
extern Slot80 g_flag6_view_part8;
extern Slot80 g_flag6_view_part9;
extern Slot80 g_flag7_part10;
extern Slot80 g_flag7_part11;
extern Slot80 g_flag10_part;
extern Slot80 g_flag11_part;
extern HeapCfg g_particle_cfg_data;
extern u8 g_particle_heap_mem[];
extern u8 g_ppp_packet_mem[];

void yiRenderEnable(int flags);
void yiRenderDisable(int flags);
void op_spline_xyz_table(float *curve, float *points, int count);
void op_spline_xyz(float *dst, float t, float *pts, float *tbl, int n);
void particle_slot_start_transform(Slot80 *o, int id, float x, float y, float z, float rx, float ry, float rz,
                   float sx, float sy, float sz);
void particle_slot_update_active(Slot80 *o);
void salvage_sin_step_part_world(Slot80 *o);
void mtx_look_dir(float (*dst)[4], float *dir);

/* Tier 1.5: row.xyz *= s, one straight-line VU0 block (scales one matrix row in place). */
static inline void scale_row(float *row, float s)
{
    OVL_SCALE_ROW(row, s);
}

static inline void free_trail_parts(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        FreePart(&g_flag2_trail_parts[i]);
    }
}

/* The particle that flies along a path (flags 1 and 3). */
static inline void start_path_part(Slot80 *part)
{
    StartParticlePart(part, &g_particle_heap_mgr, &g_particle_cfg_data, 14);
    part->slotIndex = 1;
}

#define WORLD_MATRIX ((float (*)[4])g_pppWorldMatrix)

/* Turns the world matrix to `direction` with the scale of the particle; the caller sets the position. */
static inline void aim_world(float *direction, Slot80 *part)
{
    mtx_look_dir(WORLD_MATRIX, direction);
    scale_row(WORLD_MATRIX[0], part->pose.scale[0]);
    scale_row(WORLD_MATRIX[1], part->pose.scale[1]);
    scale_row(WORLD_MATRIX[2], part->pose.scale[2]);
}

int salvage_sin_update(void)
{
    float position[4];
    float previous[4];
    float direction[4];
    float pos[4];
    float lastPos[4];
    float dir[4];
    int i;

    if (g_motion_ready == 0) {
        return 0;
    }
    if (g_effect_frame == 0) {
        _pppInitData(&g_particle_cfg_data, g_particle_prop_ops);
        pppInitEnv(&g_particle_heap_mgr, &g_particle_cfg_data, g_particle_heap_mem, PARTICLE_HEAP_SIZE);
    }
    if (Sg_GetCurExecFrames() == 0) {
        g_pppUpdatePaused = 1;
    } else {
        g_pppUpdatePaused = 0;
    }
    MsCopyScreenMatrix(g_pppScreenMatrix);
    EE_PROTO(int (*)(void *), MsCopyCameraMatrix)(g_pppCameraMatrix);
    g_pppPacketPtr = g_ppp_packet_mem;

    /* The flags are asked from the late scenes to the early ones, so that a new scene takes over although the flag of
     * the old one stays set. Most scenes end the particles of the one before when they begin. */
    if (AtelGetEffectFlag(10) != 0) {
        if (g_flag10_started == 0) {
            yiRenderDisable(0x400);
            FreePart(&g_flag11_part);
            particle_slot_start_transform(&g_flag10_part, 5, -163.646606f, 248.576172f, -70.399f, 0.0f, -16384.0f, 0.0f,
                          0.5f, 0.5f, 0.5f);
            g_flag10_started = 1;
        }
        /* appears after 90 frames */
        if (g_flag10_frame >= 90) {
            particle_slot_update_active(&g_flag10_part);
        }
        if (g_pppUpdatePaused == 0) {
            g_flag10_frame++;
        }
    } else if (AtelGetEffectFlag(11) != 0) {
        if (g_flag11_started == 0) {
            FreePart(&g_flag7_part10);
            FreePart(&g_flag7_part11);
            particle_slot_start_transform(&g_flag11_part, 12, -52.1817f, 1.5f, -10.386513f, 0.0f, -15872.0f, 0.0f,
                          0.024f, 0.024f, 0.024f);
            g_flag11_started = 1;
        }
        particle_slot_update_active(&g_flag11_part);
        if (g_pppUpdatePaused == 0) {
            g_flag11_frame++;
        }
    } else if (AtelGetEffectFlag(8) != 0) {
        /* flags 8 and 9 show nothing: 8 ends the scenes of flags 7 to 0, 9 only those of 4 to 0 */
    } else if (AtelGetEffectFlag(7) != 0) {
        if (g_flag7_started == 0) {
            FreePart(&g_flag6_fade_part);
            FreePart(&g_flag6_tidus_part);
            FreePart(&g_flag6_view_part8);
            FreePart(&g_flag6_view_part9);
            particle_slot_start_transform(&g_flag7_part10, 10, -13.91475f, -4.416324f, -72.74751f, 0.0f, -19456.0f, 0.0f,
                          0.159998f, 0.159998f, 0.159998f);
            particle_slot_start_transform(&g_flag7_part11, 11, -50.0f, -1.5f, -42.0f, 0.0f, -16384.0f, 0.0f,
                          0.03f, 0.03f, 0.03f);
            g_flag7_started = 1;
        }
        particle_slot_update_active(&g_flag7_part10);
        particle_slot_update_active(&g_flag7_part11);
        if (g_pppUpdatePaused == 0) {
            /* three small shapes a frame, from bones of Tidus drawn at random */
            salvage_sin_debris_emit(g_tidus_chr, 3, -0.5f, 2.0f);
        }
        salvage_sin_debris_update_draw();
        if (g_pppUpdatePaused == 0) {
            g_flag7_frame++;
        }
    } else if (AtelGetEffectFlag(6) != 0) {
        if (g_flag6_started == 0) {
            FreePart(&g_flag5_part);
            particle_slot_start_transform(&g_flag6_fade_part, 7, -37.0f, -0.5f, -70.0f, 0.0f, -16384.0f, 0.0f,
                          0.04f, 0.04f, 0.04f);
            particle_slot_start_transform(&g_flag6_view_part8, 8, 2.0f, 8.0f, 15.0f, 0.0f, -36352.0f, 0.0f, 0.1f, 0.1f, 0.1f);
            particle_slot_start_transform(&g_flag6_view_part9, 9, 2.400124f, -2.503863f, 24.782246f, 0.0f, -1536.0f, 0.0f,
                          0.1f, 0.1f, 0.1f);
            g_flag6_started = 1;
        }
        /* The first particle fades out in 34 frames, slowly at the beginning. g_flag6_tidus_part is put at Tidus with
         * the same level, but this effect never starts or draws it. */
        if (g_flag6_frame < 34) {
            Slot80 *flash = &g_flag6_fade_part;
            Slot80 *glow = &g_flag6_tidus_part;
            float level = g_flag6_frame / 34.0f;
            int fade;

            level = 1.0f - level * level;
            fade = level * 4096.0f;
            glow->scale[3] = fade;
            flash->scale[3] = fade;
            Ch_OptposGet(g_tidus_chr, 6, &glow->pose.position.x);
            glow->pose.position.y -= 0.5f;
            particle_slot_update_active(flash);
        }
        /* these two are fixed to the camera */
        salvage_sin_step_part_world(&g_flag6_view_part8);
        salvage_sin_step_part_world(&g_flag6_view_part9);
        if (g_pppUpdatePaused == 0) {
            /* eight small shapes a frame */
            salvage_sin_debris_emit(g_tidus_chr, 8, -1.5f, 10.0f);
        }
        salvage_sin_debris_update_draw();
        if (g_pppUpdatePaused == 0) {
            g_flag6_frame++;
        }
    } else if (AtelGetEffectFlag(5) != 0) {
        if (g_flag5_started == 0) {
            FreePart(&g_flag4_part);
            particle_slot_start_transform(&g_flag5_part, 2, 0.0f, 0.0f, 0.0f, 0.0f, -16384.0f, 0.0f, 0.5f, 0.5f, 0.5f);
            g_flag5_started = 1;
        }
        particle_slot_update_active(&g_flag5_part);
        if (g_pppUpdatePaused == 0) {
            g_flag5_frame++;
        }
    } else if (AtelGetEffectFlag(9) != 0) {
    } else if (AtelGetEffectFlag(4) != 0 && g_flag3_frame >= 48) {
        /* flag 4 waits until the flight of flag 3 is over (48 frames) */
        if (g_flag4_started == 0) {
            free_trail_parts();
            particle_slot_start_transform(&g_flag4_part, 6, -30.405022f, 18.072748f, -247.125885f, 0.0f, 0.0f, 0.0f,
                          1.5f, 1.5f, 1.5f);
            g_flag4_started = 1;
        }
        /* appears after 25 frames */
        if (g_flag4_frame >= 25) {
            particle_slot_update_active(&g_flag4_part);
        }
        if (g_pppUpdatePaused == 0) {
            g_flag4_frame++;
        }
    } else if (AtelGetEffectFlag(3) != 0) {
        Slot80 *part;

        if (g_flag3_started == 0) {
            free_trail_parts();
            op_spline_xyz_table(g_flag3_path_table, g_flag3_path_points, 4);
            start_path_part(&g_flag3_path_part);
            g_flag3_started = 1;
            g_flag3_path_part.pose.scale[2] = 0.36f;
            g_flag3_path_part.pose.scale[1] = 0.36f;
            g_flag3_path_part.pose.scale[0] = 0.36f;
        }
        part = &g_flag3_path_part;
        if (part->slotIndex != 0) {
            /* along the path in 48 frames, turned by the line to a point a little earlier on it */
            float t = g_flag3_frame / 48.0f;

            op_spline_xyz(position, t, g_flag3_path_points, g_flag3_path_table, 4);
            op_spline_xyz(previous, t - 0.02f, g_flag3_path_points, g_flag3_path_table, 4);
            sceVu0SubVector(direction, previous, position);
            aim_world(direction, part);
            WORLD_MATRIX[3][0] = position[0];
            WORLD_MATRIX[3][1] = position[1];
            WORLD_MATRIX[3][2] = position[2];
            if (!RunPartAtWorld(part)) {
                part->slotIndex = 0;
            }
        }
        if (g_pppUpdatePaused == 0) {
            g_flag3_frame++;
        }
    } else if (AtelGetEffectFlag(2) != 0 && g_flag2_ready != 0) {
        int frame;

        if (g_flag2_started == 0) {
            g_flag2_started = 1;
            op_spline_xyz_table(g_flag2_path_table, g_flag2_path_points, 4);
            FreePart(&g_flag1_path_part);
            {
                int k;

                for (k = 0; k < 8; k++) {
                    g_flag2_trail_parts[k].slotIndex = 0;
                }
            }
        }
        /* After 220 frames a trail: every 5 frames a new particle at a point that takes 50 frames for the path. The
         * oldest of the eight makes room for it. */
        frame = g_flag2_frame - 220;
        if (frame >= 0) {
            if (frame % 5 == 0) {
                float t = frame / 50.0f;
                Slot80 *trail = &g_flag2_trail_parts[g_flag2_next_part_index];

                if (trail->slotIndex != 0) {
                    FreePart(trail);
                }
                op_spline_xyz(pos, t, g_flag2_path_points, g_flag2_path_table, 4);
                particle_slot_start_transform(trail, 0, pos[0], pos[1], pos[2], 0.0f, 0.0f, 0.0f, 0.4f, 0.4f, 0.4f);
                if (++g_flag2_next_part_index >= 8) {
                    g_flag2_next_part_index = 0;
                }
            }
            for (i = 0; i < 8; i++) {
                if (g_flag2_trail_parts[i].slotIndex != 0) {
                    particle_slot_update_active(&g_flag2_trail_parts[i]);
                }
            }
        }
        if (g_pppUpdatePaused == 0) {
            g_flag2_frame++;
        }
    } else if (AtelGetEffectFlag(1) != 0) {
        Slot80 *part;

        if (g_flag1_started == 0) {
            yiRenderEnable(0x400);
            FreePart(&g_flag0_part);
            g_flag1_started = 1;
            op_spline_xyz_table(g_flag1_path_table, g_flag1_path_points, 4);
            start_path_part(&g_flag1_path_part);
            g_flag1_path_part.pose.scale[2] = 0.54f;
            g_flag1_path_part.pose.scale[1] = 0.54f;
            g_flag1_path_part.pose.scale[0] = 0.54f;
        }
        part = &g_flag1_path_part;
        if (part->slotIndex != 0) {
            /* along the path in 128 frames, turned as with flag 3 */
            float t = g_flag1_frame * 0.0078125f;

            op_spline_xyz(pos, t, g_flag1_path_points, g_flag1_path_table, 4);
            op_spline_xyz(lastPos, t - 0.0076923077f, g_flag1_path_points, g_flag1_path_table, 4);
            sceVu0SubVector(dir, lastPos, pos);
            aim_world(dir, part);
            WORLD_MATRIX[3][0] = pos[0];
            WORLD_MATRIX[3][1] = pos[1];
            WORLD_MATRIX[3][2] = pos[2];
            if (!RunPartAtWorld(part)) {
                part->slotIndex = 0;
            }
        }
        if (g_pppUpdatePaused == 0) {
            g_flag1_frame++;
            if (AtelGetEffectFlag(2) != 0) {
                /* the scene of flag 2 begins with the next frame */
                g_flag2_ready = 1;
            }
        }
    } else if (AtelGetEffectFlag(0) != 0) {
        if (g_flag0_started == 0) {
            particle_slot_start_transform(&g_flag0_part, 1, -1811.23193f, 44.92421f, -207.543579f, 0.0f, 0.0f, 0.0f,
                          0.9f, 0.9f, 0.9f);
            g_flag0_started = 1;
        }
        /* appears after 170 frames */
        if (g_flag0_frame >= 170) {
            particle_slot_update_active(&g_flag0_part);
        }
        if (g_pppUpdatePaused == 0) {
            g_flag0_frame++;
        }
    }
    if (AtelGetEffectFlag(15) != 0) {
        MsEffectTerminate(g_effect_id);
    }
    g_effect_frame++;
    return 0;
}
