/* test_gvfx_ghost — compile-out -DGVFX_DISABLED (práctica de la casa):
 * los stubs NO explotan y NO emiten; el módulo se apaga entero para
 * builds finales. Compilado por el Makefile con -DGVFX_DISABLED. */
#include <string.h>

#include "../../modules/gvfx/src/gvfx.h"
#include "gtest.h"

int main(void) {
    GTTester* t = GT_New("gvfx-ghost");
    GVFx fx;
    float p[3] = {0, 0, 0}, n[3] = {0, 1, 0};
    GT_CheckEqI64(t, GV_Init(&fx), -1, "stub init = -1");
    GT_CheckEqI64(t, GV_Decal(&fx, p, n, 1.f, 1u, 1.f), -1,
                  "stub decal = -1");
    GT_CheckEqI64(t, GV_Flash(&fx, p, 1.f, 1u, 1.f), -1, "stub flash = -1");
    GT_CheckEqI64(t, GV_TrailPoint(&fx, 1u, p, 1.f), -1, "stub trail = -1");
    GT_CheckEqI64(t, GV_Tick(&fx, 0.016f), -1, "stub tick = -1");
    GVView v;
    memset(&v, 0, sizeof v);
    GV_View(&fx, &v);
    GT_Check(t, 1, "stub vista no explota (los stubs no tienen campos)");
    GV_Clear(&fx);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
