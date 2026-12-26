/* 09414: the matrix that turns the z axis from one point to another. */
#include "common.h"

#include "ovl_resident.h"
typedef int qword __attribute__((mode(TI)));

#include "../../types/Vec4Q_09414.h"

extern Vec4Q_09414 g_look_at_up;

void mtx_look_at(float matrix[4][4], float *eye, float *at)
{
    float dir[4];
    float x[4];
    float y[4];
    float z[4];
    Vec4Q_09414 up = g_look_at_up;

    sceVu0SubVector(dir, at, eye);
    sceVu0Normalize(z, dir);
    sceVu0OuterProduct(x, &up, z);
    sceVu0OuterProduct(y, z, x);
    sceVu0Normalize(x, x);
    sceVu0Normalize(y, y);
    *(qword *)matrix[3] = 0;
    matrix[0][0] = x[0];
    matrix[0][1] = x[1];
    matrix[0][2] = x[2];
    matrix[0][3] = 0.0f;
    matrix[1][0] = y[0];
    matrix[1][1] = y[1];
    matrix[1][2] = y[2];
    matrix[1][3] = 0.0f;
    matrix[2][0] = z[0];
    matrix[2][1] = z[1];
    matrix[2][2] = z[2];
    matrix[2][3] = 0.0f;
    matrix[3][3] = 1.0f;
}
