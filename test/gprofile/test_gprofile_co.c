/* test_gprofile_co.c — verificación del compile-out (-DGPR_DISABLED):
 * la instrumentación entera es no-op con las mismas firmas. */
#include "gprofile.h"
#include "gtest.h"

int main(void)
{
    GTTester *t = GT_New("gprofile compile-out");
    GT_CheckEqI64(t, GPR_Init(), 0, "init no-op ok");
    GPR_SetClock(0);
    GT_CheckEqI64(t, GPR_Zone("x"), 0, "zone no-op");
    GPR_ZoneBegin(0);
    GPR_ZoneEnd();
    GPR_BeginFrame();
    GPR_EndFrame();
    GT_CheckEqI64(t, GPR_ZoneCount(), 0, "zoneCount 0");
    GT_Check(t, GPR_Stats(0) == NULL, "stats NULL");
    GT_CheckEqI64(t, GPR_Top(0, 8), 0, "top 0");
    GT_Check(t, GPR_ZoneName(0) == NULL, "name NULL");
    GT_CheckEqI64(t, GPR_Dump(0, 0), 0, "dump 0");
    GT_Check(t, GPR_Global() == NULL, "global NULL");
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
