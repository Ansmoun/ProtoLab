/* test_brush.c — oráculo del brush por planos (S5 §orden 5, última).
 * Números exactos: cubos axiales, AABB de vértices, save/load epair. */
#include "../../modules/geditor/src/ged_brush.h"

#include <stdio.h>
#include <string.h>

static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) g_pass++;                                                \
        else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

/* cubo axial [0,2]³ con normales exteriores */
static void cube02(void)
{
    GED_BrushClear();
    CHECK(GED_BrushPlaneN(-1, 0, 0, 0) == true);   /* x >= 0 */
    CHECK(GED_BrushPlaneN(1, 0, 0, 2) == true);    /* x <= 2 */
    CHECK(GED_BrushPlaneN(0, -1, 0, 0) == true);   /* y >= 0 */
    CHECK(GED_BrushPlaneN(0, 1, 0, 2) == true);    /* y <= 2 */
    CHECK(GED_BrushPlaneN(0, 0, -1, 0) == true);   /* z >= 0 */
    CHECK(GED_BrushPlaneN(0, 0, 1, 2) == true);    /* z <= 2 */
    CHECK(GED_BrushPlanes() == 6);
}

static void test_cube_and_validaciones(void)
{
    cube02();
    float mn[3], mx[3];
    CHECK(GED_BrushAABB(mn, mx) == true);
    CHECK(mn[0] == 0.0f && mn[1] == 0.0f && mn[2] == 0.0f);
    CHECK(mx[0] == 2.0f && mx[1] == 2.0f && mx[2] == 2.0f);

    /* normal nula = rechazo, sin corromper */
    GED_BrushClear();
    CHECK(GED_BrushPlaneN(0, 0, 0, 1) == false);
    CHECK(GED_BrushPlanes() == 0);

    /* 3 puntos colineales = rechazo */
    const float a[3] = { 0, 0, 0 }, b[3] = { 1, 0, 0 }, c[3] = { 2, 0, 0 };
    CHECK(GED_BrushPlane3p(a, b, c) == false);
    CHECK(GED_BrushPlanes() == 0);

    /* estilo .map: cara y=0 con normal exterior (0,-1,0):
     * winding correcta de los 3 puntos */
    const float q0[3] = { 0, 0, 0 }, q1[3] = { 0, 0, 1 }, q2[3] = { 1, 0, 0 };
    CHECK(GED_BrushPlane3p(q0, q1, q2) == true);
    const GED_BPlane* pl = GED_BrushPlaneAt(0);
    CHECK(pl != 0 && pl->nx == 0.0f && pl->ny == 1.0f && pl->nz == 0.0f && pl->d == 0.0f);
    CHECK(GED_BrushPlaneAt(1) == 0);
    CHECK(GED_BrushPlaneAt(-1) == 0);
}

static void test_cube_cap_and_empty(void)
{
    /* techo de planos: el 9º cae, el brush queda con 8 */
    GED_BrushClear();
    for (int i = 0; i < GED_BRUSH_MAX_PLANES; i++)
        CHECK(GED_BrushPlaneN(1, 0, 0, (float)i) == true);
    CHECK(GED_BrushPlanes() == GED_BRUSH_MAX_PLANES);
    CHECK(GED_BrushPlaneN(0, 1, 0, 1) == false);
    CHECK(GED_BrushPlanes() == GED_BRUSH_MAX_PLANES);

    /* brush sin volumen: 3 planos paralelos no dan vértice */
    GED_BrushClear();
    CHECK(GED_BrushPlaneN(1, 0, 0, 0) == true);
    CHECK(GED_BrushPlaneN(1, 0, 0, 1) == true);
    CHECK(GED_BrushPlaneN(1, 0, 0, 2) == true);
    float mn[3], mx[3];
    CHECK(GED_BrushAABB(mn, mx) == false);   /* < 4 planos */

    /* 4 planos dependientes: sin vértice finito -> false */
    GED_BrushClear();
    CHECK(GED_BrushPlaneN(1, 0, 0, 0) == true);
    CHECK(GED_BrushPlaneN(2, 0, 0, 4) == true);
    CHECK(GED_BrushPlaneN(3, 0, 0, 9) == true);
    CHECK(GED_BrushPlaneN(0, 1, 0, 0) == true);
    CHECK(GED_BrushAABB(mn, mx) == false);
}

static void test_cube_desplazado(void)
{
    /* cubo [-1,1]³ */
    GED_BrushClear();
    CHECK(GED_BrushPlaneN(-1, 0, 0, 1) == true);
    CHECK(GED_BrushPlaneN(1, 0, 0, 1) == true);
    CHECK(GED_BrushPlaneN(0, -1, 0, 1) == true);
    CHECK(GED_BrushPlaneN(0, 1, 0, 1) == true);
    CHECK(GED_BrushPlaneN(0, 0, -1, 1) == true);
    CHECK(GED_BrushPlaneN(0, 0, 1, 1) == true);
    float mn[3], mx[3];
    CHECK(GED_BrushAABB(mn, mx) == true);
    CHECK(mn[0] == -1.0f && mn[1] == -1.0f && mn[2] == -1.0f);
    CHECK(mx[0] == 1.0f && mx[1] == 1.0f && mx[2] == 1.0f);

    /* prisma 2x1x3 desplazado: [1,3]x[0,1]x[-3,0] */
    GED_BrushClear();
    CHECK(GED_BrushPlaneN(-1, 0, 0, -1) == true);  /* x >= 1 */
    CHECK(GED_BrushPlaneN(1, 0, 0, 3) == true);    /* x <= 3 */
    CHECK(GED_BrushPlaneN(0, -1, 0, 0) == true);   /* y >= 0 */
    CHECK(GED_BrushPlaneN(0, 1, 0, 1) == true);    /* y <= 1 */
    CHECK(GED_BrushPlaneN(0, 0, -1, 3) == true);   /* z >= -3 */
    CHECK(GED_BrushPlaneN(0, 0, 1, 0) == true);    /* z <= 0 */
    CHECK(GED_BrushAABB(mn, mx) == true);
    CHECK(mn[0] == 1.0f && mn[1] == 0.0f && mn[2] == -3.0f);
    CHECK(mx[0] == 3.0f && mx[1] == 1.0f && mx[2] == 0.0f);
}

static void test_save_load(void)
{
    cube02();
    char buf[1024];
    int bytes = GED_BrushSave(buf, (int)sizeof buf);
    CHECK(bytes > 0);
    CHECK(strncmp(buf, "BRUSH 1\np ", 10) == 0);

    GED_BrushClear();
    CHECK(GED_BrushPlanes() == 0);
    CHECK(GED_BrushLoad(buf) == true);
    CHECK(GED_BrushPlanes() == 6);
    char buf2[1024];
    CHECK(GED_BrushSave(buf2, (int)sizeof buf2) == bytes);
    CHECK(strcmp(buf, buf2) == 0);           /* roundtrip byte a byte */

    /* load corrupto: atómico, el brush queda como estaba */
    CHECK(GED_BrushLoad("BRUSH 2\np 1 0 0 0\n") == false);
    CHECK(GED_BrushLoad("MAP 1\n") == false);
    CHECK(GED_BrushLoad("BRUSH 1\np 0 0 0 1\n") == false);   /* normal nula */
    CHECK(GED_BrushLoad("BRUSH 1\nx 1 0 0 0\n") == false);   /* registro raro */
    CHECK(GED_BrushLoad("BRUSH 1\np 1 0\n") == false);       /* truncado */
    CHECK(GED_BrushPlanes() == 6);
    CHECK(GED_BrushLoad(0) == false);
    CHECK(GED_BrushPlanes() == 6);

    /* save sin espacio: -1 y brush intacto */
    char chico[8];
    CHECK(GED_BrushSave(chico, (int)sizeof chico) == -1);
    CHECK(GED_BrushPlanes() == 6);
}

int main(void)
{
    test_cube_and_validaciones();
    test_cube_cap_and_empty();
    test_cube_desplazado();
    test_save_load();
    printf("test_brush: %d ok, %d fallas\n", g_pass, g_fail);
    return g_fail != 0;
}
