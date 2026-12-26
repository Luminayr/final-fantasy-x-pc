/* Hellfire: draws a model at a given place of the scene. Used by 09351 and 09649; the includer declares MeshModel,
 * OmdH and OpMdDrawReq. */
void hellfire_draw_mesh_mtx(MeshModel *mesh, float *matrix)
{
    float result[4][4];
    float left[4][4];
    float right[4][4];
    OpMdDrawReq *draw;

    effect_copy_screen_camera_mtx(left, right);
    sceVu0MulMatrix(result, right, matrix);
    sceVu0MulMatrix(result, left, result);
    draw = mdcRequest(&g_scene_work->draw);
    draw->packet = g_ppp_packet_ptr;
    draw->matrix = result;
    draw->secondMatrix = 0;
    g_ppp_packet_ptr = op1_md_draw((struct OmdH *)mesh, draw);
}
