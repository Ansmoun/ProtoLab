/* test_goctree_ghost — compile-out -DGOT_DISABLED (práctica de la casa):
 * los stubs NO explotan y NO consultan; el módulo se apaga entero para
 * builds finales. Compilado por el Makefile con -DGOT_DISABLED. */
#include <string.h>

#include "../../modules/goctree/src/goctree.h"
#include "gtest.h"

int main(void) {
    GTTester* t = GT_New("goctree-ghost");
    GOTree tr;
    GOTAabb caja = {0, 0, 0, 1, 1, 1};
    float o[3] = {0, 0, 0}, d[3] = {0, 0, 1};
    int32_t ids[4];
    GT_CheckEqI64(t, GOT_Init(&tr), -1, "stub init = -1");
    GT_CheckEqI64(t, GOT_Build(&tr, NULL, 0), -1, "stub build = -1");
    GT_CheckEqI64(t, GOT_QueryPoint(&tr, 0, 0, 0, 1.f, ids, 4), -1,
                  "stub query punto = -1");
    GT_CheckEqI64(t, GOT_QueryAabb(&tr, &caja, ids, 4), -1,
                  "stub query aabb = -1");
    GT_CheckEqI64(t, GOT_RayAabb(&tr, o, d, 1.f, &caja), -1,
                  "stub ray = -1");
    GT_CheckEqU64(t, GOT_NodeCount(&tr), 0, "stub nodes = 0");
    GT_CheckEqU64(t, GOT_LeafCount(&tr), 0, "stub hojas = 0");
    GT_CheckEqU64(t, GOT_PointCount(&tr), 0, "stub puntos = 0");
    GOT_Extents(&tr, &caja);
    GT_Check(t, caja.minx == 0.f && caja.maxx == 0.f,
             "stub extents limpios (no explota)");
    GOT_Clear(&tr);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
