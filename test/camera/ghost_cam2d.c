// ghost_cam2d.c — capa 2D con -DRLC2_DISABLED: el módulo NO EXISTE.
#ifndef RLC2_DISABLED
#define RLC2_DISABLED
#endif
#include "../../modules/camera/src/rlc2.h"
#include <stdio.h>

int main(void)
{
    int f = 0;
    RLC2_Cfg cfg = {0};
    RLC2_Init(&cfg);
    RLC2_SetZoom(2.0f, 1.0f);
    RLC2_Teleport(10.0f, 20.0f);
    RLC2_Update(1.0f / 60.0f, 100.0f, 50.0f);
    float cx = 1, cy = 1, ox = 1, oy = 1, w = 1, h = 1;
    RLC2_GetCenter(&cx, &cy);
    RLC2_GetOrigin(&ox, &oy);
    RLC2_GetView(&w, &h);
    if (cx != 0 || cy != 0 || ox != 0 || oy != 0 || w != 0 || h != 0) f++;
    RLC2_GetCenter(NULL, NULL);
    printf("ghost_cam2d: %s\n", f ? "FALLO" : "ok");
    return f ? 1 : 0;
}
