/* demo_rld — demo headless de debug draw: un frame de caza de bugs.
 * Determinista, sin raylib, 4 fases: escena, persistencia, presupuesto
 * y resumen de telemetría. La salida es la captura dorada. */
#include "rld.h"

#include <stdio.h>

static void escena(void)
{
    for (int i = 0; i < 4; i++)
        RLD_Line2(0.0f, (float)i, 3.0f, (float)i, RLD_C_GRAY, 0);
    RLD_Circle2(1.5f, 1.5f, 0.25f, RLD_C_CYAN, 0);
    RLD_Box2(1.0f, 1.0f, 2.0f, 2.0f, RLD_C_YELLOW, 0);
    const float p0[3] = { 2.0f, 3.0f, 1.0f }, p1[3] = { 2.0f, 0.0f, 1.0f };
    RLD_Line3(p0, p1, RLD_C_GREEN, 0);
    const float mn[3] = { 1.5f, 0.5f, 0.5f }, mx[3] = { 2.5f, 1.5f, 1.5f };
    RLD_Box3(mn, mx, RLD_C_ORANGE, 0);
}

static void dump_resumen(void)
{
    printf("   por tipo: line2=%d circle2=%d box2=%d line3=%d box3=%d\n",
           RLD_ByType(RLD_LINE2), RLD_ByType(RLD_CIRCLE2), RLD_ByType(RLD_BOX2),
           RLD_ByType(RLD_LINE3), RLD_ByType(RLD_BOX3));
}

int main(void)
{
    RLD_Init();

    /* FASE 1 — escena: grid, waypoint, selección, raycast (efímeras, el
     * juego las re-emite cada frame) + una línea temporizada persist 3. */
    printf("== fase 1: escena ==\n");
    escena();
    RLD_Line2(0.0f, 0.0f, 3.0f, 3.0f, RLD_C_RED, 3);
    printf("   vivas=%d added=%d dropped=%d\n", RLD_Count(), RLD_Added(), RLD_Dropped());
    dump_resumen();

    /* FASE 2 — persistencia: cada frame el núcleo purga las efímeras, la
     * roja decae 255 → 170 → 85 y muere; la escena se re-emite (uso real). */
    printf("== fase 2: persistencia ==\n");
    for (int f = 1; f <= 3; f++) {
        RLD_BeginFrame();
        RLD_Prim roja;
        int viva = RLD_Get(0, &roja) && roja.type == RLD_LINE2 && roja.color == RLD_C_RED;
        int antes = RLD_Count();
        escena();
        if (viva)
            printf("   frame %d: roja life=%d alpha=%d (purga deja %d, re-emitidas: %d)\n",
                   f, roja.life, roja.alpha_q8, antes, RLD_Count() - antes);
        else
            printf("   frame %d: roja purgada (purga deja %d, re-emitidas: %d)\n",
                   f, antes, RLD_Count() - antes);
    }

    /* FASE 3 — presupuesto: lleno 1024 con círculos y desbordo con 16:
     * la nueva se descarta (eviction contable), el orden se conserva. */
    printf("== fase 3: presupuesto ==\n");
    int objetivo = RLD_MAX_PRIMS - RLD_Count() + 16;
    for (int i = 0; i < objetivo; i++)
        RLD_Circle2((float)(i % 64), (float)(i / 64), 0.1f, RLD_C_LTBLUE, 0);
    printf("   vivas=%d added=%d dropped=%d\n", RLD_Count(), RLD_Added(), RLD_Dropped());
    RLD_Prim primero, ultimo;
    RLD_Get(0, &primero);
    RLD_Get(RLD_Count() - 1, &ultimo);
    printf("   primero: type=%d color=%d · ultimo: type=%d color=%d\n",
           primero.type, primero.color, ultimo.type, ultimo.color);

    /* FASE 4 — resumen: paleta completa y suma de control determinista. */
    printf("== fase 4: resumen ==\n");
    dump_resumen();
    printf("   paleta:");
    for (int c = 0; c < 16; c++)
        printf(" %06X", RLD_ColorRGB(c));
    printf("\n");
    unsigned suma = 0;
    for (int i = 0; i < RLD_Count(); i++) {
        RLD_Prim p;
        RLD_Get(i, &p);
        suma = suma * 31u + p.type + p.color + p.alpha_q8 + (unsigned)p.life;
    }
    printf("   checksum=%u\n", suma % 65536u);
    return 0;
}
