/* test_frustum.c — oráculo del frustum offset 3D (S3 §3D). Números exactos. */
#include "../../modulos/camera/src/rlc.h"

#include <stdio.h>

static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) g_pass++;                                                \
        else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static int nearf(float v, float want, float eps) { return v > want - eps && v < want + eps; }

int main(void)
{
    RLC_Init();
    const float p[3] = {0, 0, 5}, t[3] = {0, 0, 0};
    int a = RLC_AddShot3D("a", p, t, 60.0f);
    int b = RLC_AddShot3D("b", p, t, 60.0f);
    CHECK(a == 0 && b == 1);

    /* activar la toma inicial (corte) y leer el estado de frame */
    RLC_Go(a, 0.0f);
    RLC_Tick(0.0f);
    float ox = 9, oy = 9;
    RLC_Get3DExt(0, 0, 0, &ox, &oy);
    CHECK(ox == 0.0f && oy == 0.0f);

    /* set exacto + clamp a [-1,1] */
    RLC_SetFrustumOffset(a, 0.5f, -0.25f);
    RLC_Tick(0.0f);
    RLC_Get3DExt(0, 0, 0, &ox, &oy);
    CHECK(ox == 0.5f && oy == -0.25f);
    RLC_SetFrustumOffset(a, 3.0f, -7.0f);
    RLC_Tick(0.0f);
    RLC_Get3DExt(0, 0, 0, &ox, &oy);
    CHECK(ox == 1.0f && oy == -1.0f);
    RLC_SetFrustumOffset(a, 0.5f, 0.0f);

    /* id inválido: ignorado (el frame sigue con el offset de a) */
    RLC_SetFrustumOffset(99, 0.9f, 0.9f);
    RLC_Tick(0.0f);
    RLC_Get3DExt(0, 0, 0, &ox, &oy);
    CHECK(ox == 0.5f);

    /* blend completo hacia b: F = b exacto */
    RLC_SetFrustumOffset(b, 1.0f, 0.5f);
    RLC_Go(b, 1.0f);
    RLC_Tick(2.0f);
    RLC_Get3DExt(0, 0, 0, &ox, &oy);
    CHECK(ox == 1.0f && oy == 0.5f);

    /* segundo Go SÍ funde: a(0.5,0) -> b? no: b -> a, e(0.5)=0.5 */
    RLC_SetFrustumOffset(a, 0.0f, 0.0f);
    RLC_Go(a, 1.0f);
    RLC_Tick(0.5f); /* e = smoothstep(0.5) = 0.5 */
    float fov;
    RLC_Get3DExt(0, 0, &fov, &ox, &oy);
    CHECK(nearf(ox, 0.5f, 1e-4f)); /* 1.0 + (0.0-1.0)*0.5 */
    CHECK(nearf(oy, 0.25f, 1e-4f)); /* 0.5 + (0.0-0.5)*0.5 */
    CHECK(nearf(fov, 60.0f, 1e-4f));

    /* blend terminado */
    RLC_Tick(0.5f);
    RLC_Get3DExt(0, 0, &fov, &ox, &oy);
    CHECK(ox == 0.0f && oy == 0.0f);

    /* shake/handheld NO tocan el offset */
    RLC_Trauma(1.0f);
    RLC_Tick(0.1f);
    RLC_Get3DExt(0, 0, &fov, &ox, &oy);
    CHECK(ox == 0.0f && oy == 0.0f);

    printf("rlc frustum: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
