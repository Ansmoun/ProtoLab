/* ghost_dock — modo fantasma del dock: el módulo NO EXISTE (-DGED_DOCK_DISABLED). */
#include "../../modules/geditor/src/ged_dock.h"

#include <stdio.h>

int main(void)
{
    int fail = 0;
    if (GED_DockBind(0, 0, "x", "y") != -1) fail++;
    if (GED_DockUnbind(0)) fail++;
    if (GED_DockCount() != 0) fail++;
    if (GED_DockAt(0, 0)) fail++;
    if (GED_DockSync() != 0) fail++;
    GED_DockReset();
    printf("ghost_dock: %s\n", fail == 0 ? "ok" : "FALLO");
    return fail != 0;
}
