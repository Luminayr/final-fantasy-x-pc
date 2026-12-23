#include "common.h"
#include "vu0.h"
#include "ovl_resident.h"
#include "externs.h"

typedef struct {
    u8 pad0[0x720];
    float v720[4];
    float v730[4];
    u8 pad740[0x10];
    float v750[4];
    float v760[4];
    u8 pad770[0x30];
    float v7A0[4];
    u8 pad7B0[0x1A0];
    float f950;
    s32 w950;
    s32 w954;
    s32 w958;
    u8 pad95C[0x10];
    s32 w96C;
    s32 w970;
    s32 w974;
    u8 pad978[0x8];
    u8 b980[1];
} State9435_1790;

#define COPY_VEC4(dst, src) do { \
    MMI_COPY_VEC_A3(dst, src); \
} while (0)

#define COPY_VEC4_B(dst, src) do { \
    MMI_COPY_VEC_A3(dst, src); \
} while (0)


#define ADD7(x) ({ float _r = (x); float _s = 7.0f;  _r = _r + _s; _r; })
/* DEBT(FAKE): reads sp+off directly to prevent CSE reusing s4/s5 saved pointers */
/* the vectors lie one behind the other at sp */
#define SP_OFF(off) ({ u8 *_sp; HOST_ONLY(float *_v[] = { vec0, vec1, vec2, vec3, vec4, vec5, vec6, vec7, vec8 }; _sp = (u8 *)_v[(off) / 16] - (off);) (float *)(_sp + (off)); })

extern void slice_dice_intersect_arena_circle(float *, float *, float *, float);
extern void slice_dice_select_preset_waypoint(State9435_1790 *);
extern void effect_target_get_pos(int, float *, int);
extern float effect_target_get_width(int);
extern void effect_get_map_center(float *);
extern void vec3_add_rotated_offset(float *, float *, float *);
extern float vec3_distance_xz(float *, float *);

void slice_dice_compute_dash_path(State9435_1790 *s1)
{
    float vec0[4];
    float vec1[4];
    float vec2[4];
    float vec3[4];
    float vec4[4];
    float vec5[4];
    float vec6[4];
    float vec7[4];
    float vec8[4];
    int s2;
    int flag;
    float *pvec1;
    float *pvec4;

    if (s1->w96C != -1) {
        slice_dice_select_preset_waypoint(s1);
        return;
    }

    if (s1->w954 >= s1->w958) {
        s2 = s1->b980[s1->w954 - 1];
    } else {
        s2 = s1->b980[s1->w954];
    }

    COPY_VEC4(vec0, s1->v7A0);
    pvec1 = vec1;
    effect_target_get_pos(s2, pvec1, 0);
    pvec4 = vec4;
    vec3_dir_to_pitch_yaw(pvec4, vec0, pvec1);
    vec4[0] = 0.0f;
    vec4[2] = 0.0f;

    if (s1->w954 + 1 < s1->w958) {
        int next = s1->b980[s1->w954 + 1];
        if (s2 != next) {
            double diff;
            effect_target_get_pos(next, vec3, 0);
            vec3_dir_to_pitch_yaw(vec5, vec0, vec3);
            vec5[1] = angle_unwrap_signed(vec4[1], vec5[1]);
            diff = (double)(vec5[1] - vec4[1]);
            if (diff < 0.0) {
                diff = -diff;
            }
            if (diff < 0.3490658700466156) {
                if (vec4[1] <= vec5[1]) {
                    s1->w950 = 0;
                } else {
                    s1->w950 = 1;
                }
            } else {
                if (vec4[1] <= vec5[1]) {
                    s1->w950 = 1;
                } else {
                    s1->w950 = 0;
                }
            }
        } else if (s1->w954 == 0) {
            int r = MsRnd() & 1;
            if (r == 0) {
                s1->w950 = 1;
            } else {
                s1->w950 = 0;
            }
        }
    } else if (s1->w954 == 0) {
        if ((MsRnd() & 1) == 0) {
            s1->w950 = 1;
        } else {
            s1->w950 = 0;
        }
    }

    {
        float *pvec2_0 = vec2;
        float *pvec2 = pvec2_0;
        float *pvec6;
        float *pvec7;
        COPY_VEC4_B(pvec2, pvec1);
        {
            float d = ADD7(effect_target_get_width(s2));
            if (s1->w950 != 0) {
                d = -d;
            }
            vec6[0] = d;
            {
                float one = 1.0f;
                pvec6 = vec6;
                vec6[1] = 0.0f;
                {
                    float *a0 = pvec4;
                    vec6[3] = one;
                    {
                        float *a1 = pvec2;
                        vec6[2] = 0.0f;
                        vec3_add_rotated_offset(a0, a1, pvec6);
                    }
                }
            }
        }

        flag = 0;
        pvec7 = vec7;
        effect_get_map_center(pvec7);
        {
            int w974 = s1->w974;
            int _c1 = 1;
            if (w974 == _c1 && vec3_distance_xz(pvec7, pvec2_0) > s1->f950) {
                float f20;
                COPY_VEC4(pvec2_0, pvec1);
                {
                    float d = ADD7(effect_target_get_width(s2));
                    if (s1->w950 == 0) {
                        d = -d;
                    }
                    vec6[0] = d;
                    f20 = 1.0f;
                    vec6[1] = 0.0f;
                    vec6[2] = 0.0f;
                    vec6[3] = f20;
                    vec3_add_rotated_offset(pvec4, pvec2, vec6);
                }
                if (vec3_distance_xz(pvec7, pvec2) > s1->f950) {
                    float dist;
                    COPY_VEC4(pvec2_0, pvec1);
                    {
                        int a0_s2 = s2;
                        vec6[0] = 0.0f;
                        vec6[1] = 0.0f;
                        {
                            float r = effect_target_get_width(a0_s2);
                            float s7 = 7.0f;
                            float *a0 = SP_OFF(0x40);
                            vec6[3] = f20;
                            vec6[2] = r + s7;
                            vec3_add_rotated_offset(a0, pvec2_0, pvec6);
                        }
                    }
                    {
                        float *a0 = SP_OFF(0x70);
                        float r;
                        float rad;
                        r = vec3_distance_xz(a0, pvec2_0);
                        rad = s1->f950;
                        dist = r;
                        if (dist > rad) {
                            slice_dice_intersect_arena_circle(vec8, vec0, pvec2_0, rad);
                            vec2[0] = vec8[0];
                            vec2[2] = vec8[2];
                            vec6[0] = 0.0f;
                            vec6[1] = 0.0f;
                            vec6[2] = 10.0f;
                            vec6[3] = f20;
                            vec3_add_rotated_offset(pvec4, pvec2_0, pvec6);
                        } else {
                            float ten = 10.0f;
                            float tmp = rad - ten;
                            if (dist > tmp) {
                                vec6[0] = 0.0f;
                                vec6[1] = 0.0f;
                                vec6[2] = ten;
                                vec6[3] = f20;
                                vec3_add_rotated_offset(pvec4, pvec2_0, pvec6);
                            }
                        }
                        flag = 1;
                    }
                } else {
                    if (s1->w950 == 0) {
                        s1->w950 = 1;
                    } else {
                        s1->w950 = 0;
                    }
                }
            }
        }

        COPY_VEC4_B(s1->v760, pvec2);
        if (flag == 0) {
            float f20;
            {
                float *a0 = pvec4;
                float *a2 = pvec2_0;
                f20 = 1.0f;
                vec3_dir_to_pitch_yaw(a0, vec0, a2);
            }
            {
                float *p750;
                p750 = s1->v750;
                {
                    float m32 = -32.0f;
                    {
                        float *a2 = vec6;
                        vec6[3] = f20;
                        {
                            float *a0 = pvec4;
                            vec6[2] = m32;
                            {
                                float *a1 = pvec2_0;
                                vec4[0] = 0.0f;
                                vec4[2] = 0.0f;
                                vec6[0] = 0.0f;
                                vec6[1] = 0.0f;
                                vec3_add_rotated_offset(a0, a1, a2);
                            }
                        }
                    }
                }
                COPY_VEC4_B(p750, pvec2_0);
                if (s1->w974 == 1) {
                    float r = vec3_distance_xz(pvec7, pvec2_0);
                    float h100 = s1->f950;
                    float dist;
                    dist = r;
                    {
                        float *a0;
                        float *a1;
                        float *a2;
                        if (dist > h100) {
                            slice_dice_intersect_arena_circle(vec8, vec0, pvec2_0, h100);
                            {
                                float f2 = vec8[0];
                                float f1;
                                float ten;
                                a0 = SP_OFF(0x40);
                                f1 = vec8[2];
                                a1 = p750;
                                ten = 10.0f;
                                a2 = pvec6;
                                s1->v750[0] = f2;
                                s1->v750[2] = f1;
                                vec6[2] = ten;
                                vec6[3] = f20;
                                goto do_6188; /* DEBT(GOTO): preserve ee-gcc CFG */
                            }
                        } else {
                            {
                                float ten = 10.0f;
                                float tmp = h100 - ten;
                                a0 = SP_OFF(0x40);
                                if (dist > tmp) {
                                vec6[2] = ten;
                                vec6[3] = f20;
                                a1 = p750;
                                a2 = pvec6;
                            do_6188:
                                vec6[0] = 0.0f;
                                vec6[1] = 0.0f;
                                vec3_add_rotated_offset(a0, a1, a2);
                                }
                            }
                        }
                    }
                }
            }
        } else {
            COPY_VEC4_B(s1->v750, pvec2_0);
        }
    }

    s1->v720[0] = 0.0f;
    s1->v720[1] = effect_target_get_yaw(-1);
    {
        float *p730 = s1->v730;
        s1->v720[3] = 0.0f;
        s1->v720[2] = 0.0f;
        COPY_VEC4_B(p730, pvec4);
    }
}
