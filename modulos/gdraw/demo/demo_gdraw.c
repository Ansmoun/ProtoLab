/* demo_gdraw.c — demo headless de gdraw (F2 #8): fases EXIT 0.
 * Escena de debug típica: HUD persistente (línea + texto), AABB del
 * jugador, OBB rotado, esfera wireframe y presupuesto que descarta.
 * Sin raylib: la lista congelada se recorre y se imprime determinista.
 */
#include "../src/gdraw.h"
#include <stdio.h>
#include <string.h>

static int fases_ok = 0, fases_total = 0;
#define FASE(cond, nombre) do { \
    ++fases_total; \
    if (cond) { ++fases_ok; printf("fase %d %-46s OK\n", fases_total, nombre); } \
    else      printf("fase %d %-46s FALLO\n", fases_total, nombre); \
} while (0)

int main(void)
{
    FASE(GDR_ResultStr(GDR_OK)[0] == 'O', "result str");

    GDR_Init();

    /* HUD persistente: sobrevive a todos los frames hasta clear */
    float hud_a[3] = { -8, 4.5f, 0 }, hud_b[3] = { 8, 4.5f, 0 };
    float hud_t[3] = { -8, 5, 0 };
    FASE(GDR_Linea(hud_a, hud_b, (GDR_Color){0,1,0,1}, 1, GDR_PERSISTENTE)
         == GDR_OK, "HUD persistente registrado (fuera de frame)");
    FASE(GDR_TextoFlotante(hud_t, "PROTO-LAB debug", (GDR_Color){1,1,1,1}, 1,
         GDR_PERSISTENTE) == GDR_OK, "texto persistente registrado");

    /* frame 1: jugador */
    GDR_Begin();
    float mn[3] = { -0.5f, 0, -0.5f }, mx[3] = { 0.5f, 1.8f, 0.5f };
    float c[3] = { 0, 0.9f, 0 };
    FASE(GDR_AABB(mn, mx, (GDR_Color){1,0,0,1}, 0, GDR_INSTANTANEO) == GDR_OK,
         "AABB del jugador (12 aristas)");
    FASE(GDR_Esfera(c, 0.9f, (GDR_Color){0,0.5f,1,1}, 1, GDR_INSTANTANEO)
         == GDR_OK, "esfera wireframe X-ray (48 segs)");
    FASE(GDR_End() == GDR_OK, "end frame 1");
    FASE(GDR_SegmentosCount() == 1 + 12 + 48, "frame 1: 61 segs (HUD+caja+esfera)");
    FASE(GDR_TextosCount() == 1, "frame 1: 1 texto (HUD)");
    FASE(GDR_Descartes() == 0, "frame 1: sin descartes");

    /* frame 2: OBB rotado 45° + presupuesto ajustado que descarta */
    GDR_Presupuesto(20);
    GDR_Begin();
    float ce[3] = { 5, 1, 0 }, mi[3] = { 1, 1, 1 };
    float ejes[9] = { 0.707106781f, 0.707106781f, 0,
                      -0.707106781f, 0.707106781f, 0,
                      0, 0, 1 };
    FASE(GDR_OBB(ce, mi, ejes, (GDR_Color){1,1,0,1}, 0, GDR_INSTANTANEO)
         == GDR_OK, "OBB rotado 45° (12 segs)");
    FASE(GDR_Esfera(c, 0.9f, (GDR_Color){0,0.5f,1,1}, 0, GDR_INSTANTANEO)
         == GDR_ERR_LLENO, "esfera fuera de presupuesto = LLENO");
    FASE(GDR_End() == GDR_OK, "end frame 2");
    FASE(GDR_SegsUsados() == 13, "frame 2: HUD 1 + OBB 12 = 13 segs");
    FASE(GDR_Descartes() == 1, "frame 2: 1 descarte contable");
    FASE(GDR_TextosCount() == 1, "frame 2: texto persistente reproducido");

    /* frame 3: presupuesto 0 — solo el texto sobrevive, y el OBB persiste */
    GDR_Presupuesto(0);
    GDR_Begin();
    GDR_End();
    FASE(GDR_SegmentosCount() == 0, "frame 3: presupuesto 0, 0 segs");
    FASE(GDR_TextosCount() == 1, "frame 3: texto no gasta, reproducido");

    /* restore: la caja del jugador como persistente + clear */
    GDR_Presupuesto(GDR_PRESUP_DEF);
    FASE(GDR_AABB(mn, mx, (GDR_Color){1,0,0,1}, 0, GDR_PERSISTENTE) == GDR_OK,
         "AABB del jugador ahora persistente");
    GDR_Begin();
    GDR_End();
    FASE(GDR_SegmentosCount() == 13, "frame 4: HUD 1 + caja 12");
    FASE(GDR_ClearPersistente() == GDR_OK, "clear del HUD");
    GDR_Begin();
    GDR_End();
    FASE(GDR_SegmentosCount() == 0 && GDR_TextosCount() == 0,
         "frame 5: vacío tras clear");

    GDR_Shutdown();
    printf("demo_gdraw: %d/%d fases OK -> EXIT %d\n",
           fases_ok, fases_total, fases_ok == fases_total ? 0 : 1);
    return fases_ok == fases_total ? 0 : 1;
}
