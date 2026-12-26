/* The matrix that turns the z axis from one point to another. The includer declares TtVec and what else is used here. */
void mtx_look_at(float *m, float *from, float *to)
{
    float delta[4];
    float x[4];
    float y[4];
    float z[4];
    TtVec up = *(const TtVec *)g_look_at_up;

    sceVu0SubVector(delta, to, from);
    sceVu0Normalize(z, delta);
    sceVu0OuterProduct(x, &up, z);
    sceVu0OuterProduct(y, z, x);
    sceVu0Normalize(x, x);
    sceVu0Normalize(y, y);
    m[3] = 0;
    ((u_long128 *)m)[3] = 0;
    m[0] = x[0]; m[1] = x[1]; m[2] = x[2];
    m[4] = y[0]; m[5] = y[1]; m[6] = y[2]; m[7] = 0;
    m[8] = z[0]; m[9] = z[1]; m[10] = z[2]; m[11] = 0;
    m[15] = 1.0f;
}
