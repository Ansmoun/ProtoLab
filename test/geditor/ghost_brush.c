/* ghost_brush — modo fantasma del brush: el módulo NO EXISTE (-DGED_BRUSH_DISABLED). */
#include "../../modules/geditor/src/ged_brush.h"

#include <stdio.h>

int main(void)
{
    int fail = 0;
    GED_BrushClear();
    if (GED_BrushPlaneN(1, 0, 0, 0)) fail++;
    const float a[3] = { 0, 0, 0 }, b[3] = { 1, 0, 0 }, c[3] = { 0, 1, 0 };
    if (GED_BrushPlane3p(a, b, c)) fail++;
    if (GED_BrushPlanes() != 0) fail++;
    if (GED_BrushPlaneAt(0) != 0) fail++;
    float mn[3], mx[3];
    if (GED_BrushAABB(mn, mx)) fail++;
    char buf[8];
    if (GED_BrushSave(buf, (int)sizeof buf) != -1) fail++;
    if (GED_BrushLoad("BRUSH 1\n")) fail++;
    printf("ghost_brush: %s\n", fail == 0 ? "ok" : "FALLO");
    return fail != 0;
}
