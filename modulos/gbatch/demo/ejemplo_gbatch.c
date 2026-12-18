#include "gbatch.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    if (GBA_Init() != GBA_OK) return 1;
    GBA_BeginFrame();
    GBADrawable d[3];
    memset(d, 0, sizeof d);
    d[0].radius = 1.0f; d[0].material = 1; d[0].texture = 2; d[0].mesh = 7;
    d[1].x = 5.0f; d[1].radius = 1.0f; d[1].material = 1;
    d[1].texture = 2; d[1].mesh = 7;
    d[2].x = 20.0f; d[2].radius = 1.0f; d[2].material = 3; d[2].mesh = 1;
    for (int i = 0; i < 3; i++)
        if (GBA_Add(&d[i]) != i) return 2;
    float planes[GBA_PLANES][4] = {
        { 1, 0, 0, 10 }, { -1, 0, 0, 10 },
        { 0, 1, 0, 10 }, { 0, -1, 0, 10 },
        { 0, 0, 1, 10 }, { 0, 0, -1, 10 }
    };
    if (GBA_Build(planes) != GBA_OK) return 3;
    const GBAStats *s = GBA_Stats();
    printf("visibles=%u lotes=%u drawCalls=%u\n",
           s->visible, s->batches, s->drawCalls);
    int ok = s->visible == 2 && s->batches == 1 && s->drawCalls == 1;
    GBA_Shutdown();
    return ok ? 0 : 4;
}
