/* The loop that draws the 18 particles of an emitter as models. The function around it declares scene, particle,
 * entry, i, mtx, rotatedCenter and displacement. MESH_FIRST_MODEL is the number of the first model, MESH_DRAW the
 * function that draws one. */
    particle = scene->emitter.particles;
    for (i = 0; i < 18; i++, particle++) {
        entry = particle_mgr_get_resource(g_particle_mgr, i + MESH_FIRST_MODEL);
        sceVu0UnitMatrix(&mtx[0][0]);
        mtx_rot_zxy(&mtx[0][0], particle->angles);
        sceVu0MulMatrix(&mtx[0][0], scene->emitter.matrix[0], &mtx[0][0]);
        /* Compensate for rotation about the mesh centroid before applying displacement. */
        sceVu0ApplyMatrix(rotatedCenter, &mtx[0][0], particle->offset);
        sceVu0ApplyMatrix(mtx[3], scene->emitter.matrix[0], particle->offset);

        OVL_SUB_XYZ_SRC_FIRST(mtx[3], mtx[3], rotatedCenter);

        sceVu0ScaleVectorXYZ(mtx[3], mtx[3], 0.045f);

        VU0_ADD_XYZ_SRC_FIRST(mtx[3], mtx[3], scene->emitter.position);

        displacement = particle->position;
        VU0_ADD_XYZ_SRC_FIRST(mtx[3], mtx[3], displacement);

        mtx_scale_xyz(&mtx[0][0], 0.045f);
        MESH_DRAW(entry->model, &mtx[0][0]);
    }
