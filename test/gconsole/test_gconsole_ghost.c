/* test_gconsole_ghost — compile-out -DGCN_DISABLED (práctica de la casa):
 * stubs que no explotan y no ejecutan nada. Compilado con -DGCN_DISABLED. */
#include <string.h>

#include "../../modules/gconsole/src/gconsole.h"
#include "gtest.h"

int main(void) {
    GTTester* t = GT_New("gconsole-ghost");
    GCConsole c;
    GT_CheckEqI64(t, GCN_Init(&c), -1, "stub init = -1");
    GT_CheckEqI64(t, GCN_CvarRegister(&c, "v", "0", 0), -1, "stub cvar = -1");
    GT_CheckEqI64(t, GCN_CmdRegister(&c, "m", NULL, NULL), -1,
                  "stub cmd = -1");
    GT_Check(t, GCN_Get(&c, 0) == NULL, "stub get = NULL");
    GT_CheckEqI64(t, GCN_Set(&c, 0, "1"), -1, "stub set = -1");
    GT_CheckEqI64(t, GCN_Execute(&c, "v 1"), -1, "stub execute = -1");
    GT_CheckEqI64(t, GCN_LogLine(&c, 0, NULL, 0), -1, "stub log = -1");
    GT_Check(t, GCN_GetStats(&c) == NULL, "stub stats = NULL");
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
