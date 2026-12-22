/* demo_gtiles.c — demo de 8 fases del módulo gtiles (sin ventana:
 * se construye un mapa de plataformas y se "juega" contra él).
 * Sale 0 solo si TODAS las fases pasan. */
#include "gtiles.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int phases_ok = 0, phases_tot = 0;

#define START(n) phases_tot++; printf("F%d %s: ", n, #n)
#define OK(cond)                                                        \
    do {                                                                \
        if (cond) { phases_ok++; printf("OK\n"); }                       \
        else printf("FALLO\n");                                         \
    } while (0)

#define MAP_W 256
#define MAP_H 64
#define TS    16

static GTLWorld* world(void)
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
    GTLWorld* w = world();
    uint16_t terrain = GTL_AddTile(w, 0, 0);
    uint16_t grass = GTL_AddTile(w, 1, 0);
    uint16_t water0 = GTL_AddTile(w, 0, 1);
    uint16_t water1 = GTL_AddTile(w, 1, 1);
    uint16_t bridge = GTL_AddTile(w, 2, 0);
    (void)bridge;
    GTL_SetSolid(w, terrain, true, false);
    GTL_SetSolid(w, grass, true, false);
    uint16_t fr[2] = { water0, water1 };
    GTL_SetAnim(w, water0, 2.0f, fr, 2);
    GTL_SetTerrain(w, terrain, 1, 0xFF);
    GTL_SetTerrain(w, grass, 1, 0xFF & ~(1u << 0)); /* hierba: sin techo   */

    {
        START(1);
        /* terreno: dos pisos con un foso                                   */
        GTL_Fill(w, 0, 0, 40, 120, 44, 0, 0);      /* vaciado preventivo    */
        int p = GTL_Autotile(w, 0, 0, 40, 120, 44, 0); /* sin tiles: 0      */
        /* base: filas 42..44 sólidas de tierra en todo el ancho            */
        GTL_Fill(w, 0, 0, 42, MAP_W - 1, 44, terrain, 0);
        /* foso: quitar x=60..65                                            */
        GTL_Fill(w, 0, 60, 42, 65, 44, GTL_EMPTY, 0);
        /* plataforma flotante                                              */
        GTL_Fill(w, 0, 30, 34, 38, 34, grass, 0);
        bool ok = GTL_SolidAt(w, 0, 10, 43) && !GTL_SolidAt(w, 0, 62, 43)
               && GTL_SolidAt(w, 0, 34, 34);
        OK(ok && p == 0);
    }

    /* F2: autotiling — la hierba corona el terreno                         */
    {
        START(2);
        int p = GTL_Autotile(w, 0, 0, 42, MAP_W - 1, 42, 1);
        bool ok = p > 200; /* fila superior re-pintada con pattern de borde  */
        ok = ok && GTL_TileAt(w, 0, 10, 42) == grass;
        ok = ok && GTL_TileAt(w, 0, 10, 43) == terrain; /* interior intacto   */
        OK(ok);
    }

    /* F3: agua animada en el foso (capa 1)                                 */
    {
        START(3);
        GTL_Fill(w, 1, 60, 43, 65, 44, water0, 0);
        GTLRect view = { 60.0f * TS, 40.0f * TS, 16.0f * TS, 8.0f * TS };
        GTLQuad q[64];
        int n0 = GTL_Cull(w, 1, &view, 0.0, q, 64);
        int n1 = GTL_Cull(w, 1, &view, 0.6, q, 64);
        bool ok = n0 == 12 && n1 == 12; /* 6x2 celdas                        */
        ok = ok && q[0].tile == water1 && q[0].x == 60.0f * TS; /* 0.6*2 → f1 */
        GTL_Cull(w, 1, &view, 0.0, q, 64); /* vuelta a t=0: frame 0           */
        ok = ok && q[0].tile == water0;
        OK(ok);
    }

    /* F4: culling con cámara en paseo — presupuesto determinista           */
    {
        START(4);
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
        START(5);
        /* plataforma one-way para el final                                 */
        GTL_Fill(w, 0, 100, 30, 106, 30, GTL_AddTile(w, 3, 0), 0);
        GTL_SetSolid(w, GTL_TileAt(w, 0, 100, 30), true, true);
        uint16_t bridge2 = GTL_TileAt(w, 0, 100, 30);

        float px = 32.0f * TS, py = 0.0f; /* jugador 12x14 sobre x=512      */
        float vy = 0.0f;
        bool aterrizo = false;
        for (int f = 0; f < 400 && !aterrizo; f++) {
            vy += 900.0f * (1.0f / 60.0f); /* gravedad                       */
            if (vy > 480.0f)
                vy = 480.0f; /* velocidad terminal: paso < 1 tile              */
            float ny = py + vy / 60.0f;
            GTLRect foot = { px, ny + 14.0f, 12.0f, 1.0f };
            if (GTL_SolidRect(w, 0, &foot)) {
                aterrizo = true; /* colisión: el motor pararía aquí          */
                py = (float)((int)((ny + 14.0f) / TS)) * TS - 14.0f;
            } else {
                py = ny;
            }
        }
        bool ok = aterrizo;
        /* aterrizó SOBRE la plataforma flotante (fila 34, x=30..38)        */
        ok = ok && fabs(py - (34.0f * TS - 14.0f)) < 0.01f;
        (void)bridge2;
        OK(ok);
    }

    /* F6: one-way — subiendo desde abajo NO colisiona                      */
    {
        START(6);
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
        START(7);
        GTL_ClearDirty(w);
        GTL_SetTile(w, 0, 100, 10, water0, GTL_FLIP_H);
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
        START(8);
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

    /* F8: MoveBox — un cajón se desliza hasta el muro y cae al suelo */
    {
        START(9);
        GTLWorld* w2 = GTL_New(&(GTLConfig){ .mapW = 20, .mapH = 20,
            .layerCount = 1, .texId = 1, .tileW = 8, .tileH = 8,
            .margin = 0, .spacing = 0, .atlasW = 32, .atlasH = 32 });
        uint16_t tS = GTL_AddTile(w2, 0, 0);
        uint16_t tM = GTL_AddTile(w2, 1, 0);
        GTL_SetSolid(w2, tS, true, false);
        GTL_SetSolid(w2, tM, true, false);
        GTL_Fill(w2, 0, 0, 12, 19, 12, tS, 0);   /* suelo fila 12 (py 96) */
        GTL_Fill(w2, 0, 15, 4, 15, 11, tM, 0);   /* muro col 15 (px 120) */
        GTLRect cajon = { 40.0f, 88.0f, 8.0f, 8.0f };
        float cx = cajon.x, cy = cajon.y, fx, fy;
        uint8_t bx = 0, colx = 0, coly = 0;
        for (int i = 0; i < 40; i++) {
            bx = GTL_MoveBox(w2, 0, &(GTLRect){ cx, cy, 8.0f, 8.0f },
                             4.0f, 2.0f, &fx, &fy);
            if (bx & GTL_BLOCK_X) colx++;
            if (bx & GTL_BLOCK_Y) coly++;
            cx = fx; cy = fy;
        }
        /* cae al suelo (py 96-8=88), se detiene contra el muro (120-8=112) */
        bool ok = colx > 0 && coly > 0 && cx == 112.0f && cy == 88.0f;
        printf("(cajon en %.1f,%.1f; choques x=%u y=%u) ", cx, cy, colx, coly);
        OK(ok);
        GTL_Free(w2);
    }

    /* F10: GTLD1 — mapa salvado, modificado y recargado                */
    {
        START(10);
        GTLWorld* wm = GTL_New(&(GTLConfig){ .mapW = 20, .mapH = 20,
            .layerCount = 2, .texId = 3, .tileW = 8, .tileH = 8,
            .margin = 0, .spacing = 0, .atlasW = 32, .atlasH = 32 });
        uint16_t tA = GTL_AddTile(wm, 0, 0);
        uint16_t tB = GTL_AddTile(wm, 1, 0);
        GTL_SetSolid(wm, tA, true, false);
        GTL_Fill(wm, 0, 0, 15, 19, 15, tA, 0);
        GTL_Fill(wm, 1, 2, 10, 12, 10, tB, GTL_FLIP_V);
        static uint8_t blob[16384];
        uint32_t tam = 0;
        bool ok = GTL_Save(wm, blob, sizeof blob, &tam) == 0 && tam > 27;

        GTL_SetTile(wm, 0, 7, 15, GTL_EMPTY, 0);         /* vandalismo    */
        GTL_SetTile(wm, 1, 5, 10, GTL_EMPTY, 0);
        ok = ok && GTL_TileAt(wm, 0, 7, 15) == GTL_EMPTY;

        ok = ok && GTL_Load(wm, blob, tam) == 0;         /* restauración  */
        ok = ok && GTL_TileAt(wm, 0, 7, 15) == tA
                 && GTL_TileAt(wm, 1, 5, 10) == tB
                 && GTL_MaskAt(wm, 1, 5, 10) == GTL_FLIP_V;
        GTLStats st;
        GTL_GetStats(wm, &st);
        ok = ok && st.dirtyRegions == 0;                 /* carga = limpia*/

        printf("(GTLD1 %u bytes) ", tam);
        OK(ok);
        GTL_Free(wm);
    }

    GTL_Free(w);
    printf("\ngtiles demo: %d/%d fases OK\n", phases_ok, phases_tot);
    return (phases_ok == phases_tot) ? 0 : 1;
}
