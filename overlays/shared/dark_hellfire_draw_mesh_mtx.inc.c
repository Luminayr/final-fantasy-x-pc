/* Shared: draws a mesh with the matrix of an object. The includer declares MeshModel, OmdH, OpMdDrawReq and what else
 * is used here. */
void dark_hellfire_draw_mesh_mtx(MeshModel *mesh, float *matrix)
{
    float screen_matrix[4][4];
    float projection[4][4];
    float view[4][4];
    OpMdDrawReq *draw;

    effect_copy_screen_camera_mtx(projection, view);
    sceVu0MulMatrix(screen_matrix, view, matrix);
    sceVu0MulMatrix(screen_matrix, projection, screen_matrix);
    draw = mdcRequest(&g_scene_work->draw);
    draw->matrix = screen_matrix;
    op1_md_draw((struct OmdH *)mesh, draw);
}
