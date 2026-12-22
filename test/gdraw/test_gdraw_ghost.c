/* test_gdraw_ghost — compile-out -DGD_DISABLED (práctica de la casa):
 * los stubs NO explotan y NO dibujan; el módulo se apaga entero para
 * builds finales. Compilado por el Makefile con -DGD_DISABLED. */
#include <string.h>

#include "../../modules/gdraw/src/gdraw.h"
#include "gtest.h"

int main(void) {
    GTTester* t = GT_New("gdraw-ghost");
    GDDraw d;
    float a[3] = {0, 0, 0}, b[3] = {1, 1, 1};
    float mI[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    GT_CheckEqI64(t, GD_Init(&d), -1, "stub init = -1");
    GT_CheckEqI64(t, GD_Begin(&d), -1, "stub begin = -1");
    GT_CheckEqI64(t, GD_Line(&d, a, b, 1u), -1, "stub line = -1");
    GT_CheckEqI64(t, GD_AABB(&d, a, b, 1u), -1, "stub aabb = -1");
    GT_CheckEqI64(t, GD_OBB(&d, a, b, mI, 1u), -1, "stub obb = -1");
    GT_CheckEqI64(t, GD_Sphere(&d, a, 1.f, 1u), -1, "stub esfera = -1");
    GT_CheckEqI64(t, GD_Text(&d, a, "x", 1u), -1, "stub texto = -1");
    GT_CheckEqI64(t, GD_End(&d), -1, "stub end = -1");
    GDView v;
    GD_View(&d, &v);
    GT_CheckEqU64(t, v.nLines, 0, "stub view vacía (no explota)");
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
