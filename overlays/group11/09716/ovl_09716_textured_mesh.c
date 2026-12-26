/* Effect 09716 (a boss dies): draws the shell over the dying caster. The texture of the shell moves
 * (ovl_09716_01b01920.c). */
#define PROJECT_VERTICES vu0_project_points_pipelined
#define MATERIAL_BLEND 0x0000008000000048ULL
#define MATERIAL_RED 96
#define MATERIAL_GREEN 96
#define MATERIAL_UV_SCALE 0.5f
#define MATERIAL_POSITION_SCALE 0.00003f
#define MATERIAL_UV_ALPHA_ARGS int alpha, float u, float v
#define DRAW_FIRST_ENTRY_ONLY
#include "../../draw_animated_uv_mesh.inc.c"
