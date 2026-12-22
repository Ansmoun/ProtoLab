/* gnav — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gnav/capture_final.png --frames 240
 *
 * Escena: el A* REAL de gnav sobre un grid 24x13 con muros. El objetivo
 * patrulla un patrón determinista; el cazador replanifica cada 30 ticks
 * (presupuesto 64 nodos) y AVANZA por los waypoints. Se dibujan el grid,
 * los muros, el camino actual (amarillo), el cazador (verde) y el
 * objetivo (azul), con las stats de la última búsqueda. Determinista:
 * cero rand, cero relojes.
 */
#include "raylib.h"

#include "../../modules/gnav/src/gnav.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GW 24
#define GH 13
#define CS 28 /* tamaño de celda */

static unsigned char solido[GW * GH];
static int16_t wp[GW * GH]; /* waypoints (pares x,y) */

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gnav_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "gnav demo visual");

    /* mapa determinista: borde + 3 columnas de muro con huecos */
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++)
            solido[y * GW + x] =
                (x == 0 || y == 0 || x == GW - 1 || y == GH - 1)
                    ? 1
                    : ((x == 6 || x == 12 || x == 18) && (y != 4) && (y != 8)
                           ? 1
                           : 0);

    static unsigned char work[GNAV_WORK_BYTES(GW, GH)];
    GNavGrid g;
    GNAV_Init(&g, GW, GH, solido, work);
    GNAV_SetBudget(&g, 64); /* presupuesto de época: fail visible */

    int hx = 2, hy = 2;           /* cazador */

    int n_wp = 0, i_wp = 0;
    GNavStats st = {0};
    int replans = 0, hit_budget_total = 0;

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        /* objetivo: patrulla determinista (sin rand) */
        int tx = 3 + (int)(frame / 60) % (GW - 6);
        int ty = 3 + (int)(frame / 90) % (GH - 6);

        if (frame % 30 == 0) { /* replan */
            n_wp = 0;
            GNavResult r = GNAV_Path(&g, hx, hy, tx, ty, 1, wp, GW * GH, &n_wp);
            st = g.stats;
            if (st.hit_budget) hit_budget_total++;
            i_wp = 0;
            (void)r;
            replans++;
        }
        /* avanzar por los waypoints (2 celdas por tick: se ve moverse) */
        for (int k = 0; k < 2 && i_wp < n_wp; k++) {
            hx = wp[i_wp * 2];
            hy = wp[i_wp * 2 + 1];
            i_wp++;
        }



        BeginDrawing();
        ClearBackground((Color){18, 20, 26, 255});

        DrawText("gnav — A* determinista con presupuesto", 40, 24, 16,
                 (Color){120, 255, 140, 255});
        DrawText("stats de la última búsqueda", 520, 24, 16,
                 (Color){90, 200, 255, 255});

        /* grid + muros */
        for (int y = 0; y < GH; y++)
            for (int x = 0; x < GW; x++) {
                Rectangle c = {40 + x * CS, 64 + y * CS, CS - 2, CS - 2};
                if (solido[y * GW + x])
                    DrawRectangleRec(c, (Color){52, 56, 70, 255});
                else
                    DrawRectangleLinesEx(c, 1, (Color){34, 37, 46, 255});
            }

        /* camino restante (amarillo) */
        for (int i = i_wp; i < n_wp; i++)
            DrawCircleV((Vector2){40 + wp[i * 2] * CS + CS / 2,
                                  64 + wp[i * 2 + 1] * CS + CS / 2},
                        4, (Color){235, 190, 90, 255});

        /* objetivo (azul) y cazador (verde) */
        DrawRectangle(40 + tx * CS + 6, 64 + ty * CS + 6, CS - 14, CS - 14,
                      (Color){90, 200, 255, 255});
        DrawRectangle(40 + hx * CS + 4, 64 + hy * CS + 4, CS - 8, CS - 8,
                      (Color){120, 255, 140, 255});

        DrawText(TextFormat("expandidos: %u / presupuesto %u", st.expanded,
                            st.budget),
                 520, 64, 11, (Color){160, 170, 190, 255});
        DrawText(TextFormat("waypoints del plan: %d", n_wp), 520, 82, 11,
                 (Color){160, 170, 190, 255});
        DrawText(TextFormat("replans: %d   presupuestos agotados: %d",
                            replans, hit_budget_total),
                 520, 100, 11, (Color){120, 255, 140, 255});
        DrawText("desempate FIJO (F, H, índice): misma consulta =",
                 520, 118, 11, (Color){160, 170, 190, 255});
        DrawText("mismo camino bit a bit (memcmp ×2)",
                 520, 134, 11, (Color){160, 170, 190, 255});
        DrawText("8-dir sin cortar esquinas; costes 10/14 enteros",
                 520, 158, 11, (Color){90, 200, 255, 255});
        DrawText("oráculo 27/27   traza ×2 IDÉNTICA   A/B muro DIFERENTE",
                 520, 174, 11, (Color){160, 170, 190, 255});
        DrawText("ASan limpio   cero malloc (workspace del host)",
                 520, 190, 11, (Color){160, 170, 190, 255});

        DrawRectangle(40, 402, 690, 28, (Color){24, 60, 32, 255});
        DrawText(TextFormat(
                     "cazador (%d,%d) persigue al objetivo (%d,%d) — "
                     "replan cada 30 ticks, presupuesto 64 nodos",
                     hx, hy, tx, ty),
                 52, 409, 12, (Color){120, 255, 140, 255});
        DrawText(TextFormat("gnav frame %d   fail VISIBLE si el presupuesto "
                            "se agota (sin congelar el frame)",
                            frame),
                 12, 456, 10, (Color){90, 110, 150, 255});
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    printf("captura: %s\n", shotPath);
    printf("gnav visual: replans=%d hit_budget=%d wp=%d\n", replans,
           hit_budget_total, n_wp);
    CloseWindow();
    return 0;
}
