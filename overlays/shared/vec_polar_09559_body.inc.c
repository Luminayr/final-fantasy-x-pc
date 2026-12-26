/* Body of vec3_from_yaw_len(out, angle, len), whose parameters stand in another order in 09559: a vector of length `len` in the
 * direction `angle` on the ground. */
    float matrix[16];

    pppGetRotMatrixY(matrix, -angle);
    out[0] = len;
    out[1] = out[2] = 0.0f;
    out[3] = 1.0f;
    sceVu0ApplyMatrix(out, matrix, out);
