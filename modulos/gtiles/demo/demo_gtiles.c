/* demo_gtiles.c — demo de 8 fases del módulo gtiles (sin ventana:
 * se construye un mapa de plataformas y se "juega" contra él).
 * Sale 0 solo si TODAS las fases pasan. */
#include "gtiles.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int fases_ok = 0, fases_tot = 0;

#define INICIO(n) fases_tot++; printf("F%d %s: ", n, #n)
#define OK(cond)                                                        \
    do {                                                                \
        if (cond) { fases_ok++; printf("OK\n"); }                       \
        else printf("FALLO\n");                                         \
    } while (0)

#define MAP_W 256
#define MAP_H 64
#define TS    16

static GTLWorld* mundo(void)
{
    GTLConfig cfg = {0};
    cfg.mapW = MAP_W; cfg.mapH = MAP_H; cfg.layerCount = 2;
    cfg.texId = 1; cfg.tileW = TS; cfg.tileH = TS;
    cfg.margin = 0; cfg.spacing = 0; cfg.atlasW = 512; cfg.atlasH = 512;
    return GTL_New(&cfg);
}

int main(void)
{
    /* F1: tileset y mapa base — suelo con huecos, decoración               */
    GTLWorld* w = mundo();
    uint16_t tierra = GTL_AddTile(w, 0, 0);
    uint16_t hierba = GTL_AddTile(w, 1, 0);
    uint16_t agua0 = GTL_AddTile(w, 0, 1);
    uint16_t agua1 = GTL_AddTile(w, 1, 1);
    uint16_t puente = GTL_AddTile(w, 2, 0);
    (void)puente;
    GTL_SetSolid(w, tierra, true, false);
    GTL_SetSolid(w, hierba, true, false);
    uint16_t fr[2] = { agua0, agua1 };
    GTL_SetAnim(w, agua0, 2.0f, fr, 2);
    GTL_SetTerrain(w, tierra, 1, 0xFF);
    GTL_SetTerrain(w, hierba, 1, 0xFF & ~(1u << 0)); /* hierba: sin techo   */

    {
        INICIO(1);
        /* terreno: dos pisos con un foso                                   */
        GTL_Fill(w, 0, 0, 40, 120, 44, 0, 0);      /* vaciado preventivo    */
        int p = GTL_Autotile(w, 0, 0, 40, 120, 44, 0); /* sin tiles: 0      */
        /* base: filas 42..44 sólidas de tierra en todo el ancho            */
        GTL_Fill(w, 0, 0, 42, MAP_W - 1, 44, tierra, 0);
        /* foso: quitar x=60..65                                            */
        GTL_Fill(w, 0, 60, 42, 65, 44, GTL_EMPTY, 0);
        /* plataforma flotante                                              */
        GTL_Fill(w, 0, 30, 34, 38, 34, hierba, 0);
        bool ok = GTL_SolidAt(w, 0, 10, 43) && !GTL_SolidAt(w, 0, 62, 43)
               && GTL_SolidAt(w, 0, 34, 34);
        OK(ok && p == 0);
    }

    /* F2: autotiling — la hierba corona el terreno                         */
    {
        INICIO(2);
        int p = GTL_Autotile(w, 0, 0, 42, MAP_W - 1, 42, 1);
        bool ok = p > 200; /* fila superior re-pintada con pattern de borde  */
        ok = ok && GTL_TileAt(w, 0, 10, 42) == hierba;
        ok = ok && GTL_TileAt(w, 0, 10, 43) == tierra; /* interior intacto   */
        OK(ok);
    }

    /* F3: agua animada en el foso (capa 1)                                 */
    {
        INICIO(3);
        GTL_Fill(w, 1, 60, 43, 65, 44, agua0, 0);
        GTLRect view = { 60.0f * TS, 40.0f * TS, 16.0f * TS, 8.0f * TS };
        GTLQuad q[64];
        int n0 = GTL_Cull(w, 1, &view, 0.0, q, 64);
        int n1 = GTL_Cull(w, 1, &view, 0.6, q, 64);
        bool ok = n0 == 12 && n1 == 12; /* 6x2 celdas                        */
        ok = ok && q[0].tile == agua1 && q[0].x == 60.0f * TS; /* 0.6*2 → f1 */
        GTL_Cull(w, 1, &view, 0.0, q, 64); /* vuelta a t=0: frame 0           */
        ok = ok && q[0].tile == agua0;
        OK(ok);
    }

    /* F4: culling con cámara en paseo — presupuesto determinista           */
    {
        INICIO(4);
        GTLQuad quads[512];
        int maxVistos = 0;
        uint32_t checksum = 0;
        for (int f = 0; f < 60; f++) {
            float cx = (float)f * 8.0f; /* la cámara avanza 8 px/frame       */
            GTLRect view = { cx, 34.0f * TS, 20.0f * TS, 11.0f * TS };
            int n = GTL_Cull(w, 0, &view, f / 60.0, quads, 512);
            if (n > maxVistos)
                maxVistos = n;
            checksum = checksum * 31 + (uint32_t)n;
        }
        bool ok = maxVistos <= 20 * 11 && maxVistos >= 20 * 3;
        /* determinismo: repetir el paseo da el mismo checksum              */
        uint32_t checksum2 = 0;
        for (int f = 0; f < 60; f++) {
            GTLRect view = { (float)f * 8.0f, 34.0f * TS, 20.0f * TS, 11.0f * TS };
            checksum2 = checksum2 * 31 + (uint32_t)GTL_Cull(w, 0, &view, f / 60.0, quads, 512);
        }
        ok = ok && checksum == checksum2;
        OK(ok);
    }

    /* F5: colisiones — un jugador cae y aterriza                           */
    {
        INICIO(5);
        /* plataforma one-way para el final                                 */
        GTL_Fill(w, 0, 100, 30, 106, 30, GTL_AddTile(w, 3, 0), 0);
        GTL_SetSolid(w, GTL_TileAt(w, 0, 100, 30), true, true);
        uint16_t puente2 = GTL_TileAt(w, 0, 100, 30);

        float px = 32.0f * TS, py = 0.0f; /* jugador 12x14 sobre x=512      */
        float vy = 0.0f;
        bool aterrizo = false;
        for (int f = 0; f < 400 && !aterrizo; f++) {
            vy += 900.0f * (1.0f / 60.0f); /* gravedad                       */
            if (vy > 480.0f)
                vy = 480.0f; /* velocidad terminal: paso < 1 tile              */
            float ny = py + vy / 60.0f;
            GTLRect pie = { px, ny + 14.0f, 12.0f, 1.0f };
            if (GTL_SolidRect(w, 0, &pie)) {
                aterrizo = true; /* colisión: el motor pararía aquí          */
                py = (float)((int)((ny + 14.0f) / TS)) * TS - 14.0f;
            } else {
                py = ny;
            }
        }
        bool ok = aterrizo;
        /* aterrizó SOBRE la plataforma flotante (fila 34, x=30..38)        */
        ok = ok && fabs(py - (34.0f * TS - 14.0f)) < 0.01f;
        (void)puente2;
        OK(ok);
    }

    /* F6: one-way — subiendo desde abajo NO colisiona                      */
    {
        INICIO(6);
        GTLRect subiendo = { 100.0f * TS, 30.0f * TS - 4.0f, 12.0f, 6.0f };
        /* el rect solapa la plataforma: SolidRect es "hay sólido" — el
         * TRATAMIENTO one-way lo hace el motor consultando OneWayAt        */
        bool ok = GTL_SolidRect(w, 0, &subiendo)
               && GTL_OneWayAt(w, 0, 100, 30)
               && !GTL_OneWayAt(w, 0, 0, 42); /* el suelo no es one-way      */
        OK(ok);
    }

    /* F7: regiones sucias — editar 1 celda marca 1 región                  */
    {
        INICIO(7);
        GTL_ClearDirty(w);
        GTL_SetTile(w, 0, 100, 10, agua0, GTL_FLIP_H);
        GTLRegion regs[16];
        int n = GTL_DirtyRegions(w, regs, 16);
        bool ok = n == 1 && regs[0].layer == 0 && regs[0].rx == 3
               && regs[0].ry == 0; /* celda (100,10) → región (3,0)         */
        GTL_ClearDirty(w);
        ok = ok && GTL_DirtyRegions(w, regs, 16) == 0;
        OK(ok);
    }

    /* F8: coste — cull completo del mapa y autotile de 11x11               */
    {
        INICIO(8);
        GTLQuad quads[512];
        GTLRect view = { 0, 0, MAP_W * TS, MAP_H * TS };
        clock_t t0 = clock();
        int vueltas = 200;
        int total = 0;
        for (int i = 0; i < vueltas; i++)
            total += GTL_Cull(w, 0, &view, i / 100.0, quads, 512);
        double msCull = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC / vueltas;
        t0 = clock();
        for (int i = 0; i < 100; i++)
            GTL_Autotile(w, 1, 0, 0, 10, 10, 1); /* 11x11 con vecindario    */
        double msAuto = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC / 100.0;
        bool ok = msCull < 0.5 && msAuto < 1.0 && total > 0;
        printf("(cull mapa %.3f ms, autotile 11x11 %.3f ms) ", msCull, msAuto);
        OK(ok);
    }

    GTL_Free(w);
    printf("\ngtiles demo: %d/%d fases OK\n", fases_ok, fases_tot);
    return (fases_ok == fases_tot) ? 0 : 1;
}
