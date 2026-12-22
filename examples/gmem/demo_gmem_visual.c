/* demo_gmem_visual.c — demo visual autónoma de gmem (protocolo de
 * madurez): los ALOCADORES RENDERIZADOS. La arena de frame se ve como
 * una tira de memoria llenándose (bump O(1)), el HIGHWATER queda como
 * línea roja que nunca baja (stats.peak tras GMEM_ArenaReset), el pool
 * es una cuadrícula de bloques que se llenan y vacían, y un OOM se ve
 * (petición más grande que el presupuesto: contada, no silenciosa).
 * Todo el estado es REAL por API (GMEM_ArenaAlloc, GMEM_PoolAlloc, ...).
 * Determinista: paso fijo 60 Hz, guion por frames, sin reloj del sistema.
 * --shot <ruta> [--frames N]: captura PNG al terminar (tras EndDrawing). */
#include "gmem.h"
#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIN_W 960
#define WIN_H 540
#define ARENA_CAP 4096
#define POOL_CELLS 64
#define POOL_BLOCK 64

typedef struct { size_t off, len; int hue; } Bloq;

static Bloq alive[256];
static int n_alive = 0;

static Color colorOfHue(int hue)
{
    static const Color palette[5] = {
        { 80, 170, 220, 255 }, { 90, 200, 120, 255 },
        { 240, 200, 70, 255 }, { 170, 130, 220, 255 },
        { 220, 150, 100, 255 },
    };
    return palette[hue % 5];
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    static unsigned char buf[ARENA_CAP];
    static unsigned char pbuf[POOL_CELLS * POOL_BLOCK];
    GMemArena arena;
    GMemPool pool;
    GMEM_ArenaInit(&arena, buf, ARENA_CAP);
    GMEM_PoolInit(&pool, pbuf, sizeof pbuf, POOL_BLOCK, 16);

    void *pool_cells[POOL_CELLS] = { 0 };
    const Color C_OOM = { 200, 80, 80, 255 };
    char notice[96] = "";
    Color cNotice = { 90, 200, 120, 255 };
    int oom_flash = 0;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(WIN_W, WIN_H, "gmem: arena + pool con presupuesto");
    SetTargetFPS(0);
    int frame = 0;
    char stats_line[128];

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        frame++;
        notice[0] = '\0';

        /* guion: llenar la arena (bump visible), reset cada 60 frames;
           en captura el ultimo frame asigna (los bloques quedan visibles) */
        int is_last = shot && frame >= frames;
        if (frame % 60 != 0 || is_last) {
            size_t tam = 64 + (size_t)(frame % 5) * 96;
            void *p = GMEM_ArenaAlloc(&arena, tam, 16);
            if (p) {
                if (n_alive < 256) {
                    alive[n_alive].off = (size_t)((unsigned char *)p - buf);
                    alive[n_alive].len = tam;
                    alive[n_alive].hue = frame;
                    n_alive++;
                }
            }
        } else {
            GMEM_ArenaReset(&arena);          /* el highwater NO baja */
            n_alive = 0;
            snprintf(notice, sizeof notice, "ArenaReset: el frame se recicla, peak=%zu", arena.stats.peak);
            cNotice = (Color){ 240, 200, 70, 255 };
        }
        if (frame == 120) {
            /* OOM visible: pedir más que TODO el presupuesto */
            void *p = GMEM_ArenaAlloc(&arena, ARENA_CAP * 2, 16);
            if (!p) {
                snprintf(notice, sizeof notice, "OOM contado: 8192 B > 4096 B de presupuesto (ooms=%llu)",
                         (unsigned long long)arena.stats.ooms);
                cNotice = C_OOM;
                oom_flash = 40;
            }
        }
        /* pool: ciclo alloc/free determinista */
        if (frame % 3 == 0) {
            for (int i = 0; i < POOL_CELLS; i++) {
                if (!pool_cells[i]) { pool_cells[i] = GMEM_PoolAlloc(&pool); break; }
            }
        }
        if (frame % 5 == 0) {
            for (int i = POOL_CELLS - 1; i >= 0; i--) {
                if (pool_cells[i] && GMEM_PoolFree(&pool, pool_cells[i])) {
                    pool_cells[i] = 0; break;
                }
            }
        }

        const GMemStats *sa = &arena.stats;
        const GMemStats *sp = &pool.stats;
        snprintf(stats_line, sizeof stats_line,
                 "arena: allocs %llu  ooms %llu  used %zu  PEAK %zu     pool: allocs %llu frees %llu peak %llu",
                 (unsigned long long)sa->allocs, (unsigned long long)sa->ooms,
                 sa->bytes_used, sa->peak,
                 (unsigned long long)sp->allocs, (unsigned long long)sp->frees,
                 (unsigned long long)sp->peak);
        if (oom_flash > 0) oom_flash--;

        BeginDrawing();
        ClearBackground((Color){ 22, 24, 32, 255 });
        DrawText("gmem — arena de frame + pool de bloques", 60, 36, 24,
                 (Color){ 200, 220, 255, 255 });

        /* la arena: tira de 4096 B -> 840 px */
        int ax = 60, ay = 90, aw = 840, ah = 56;
        DrawRectangle(ax, ay, aw, ah, (Color){ 52, 58, 74, 255 });
        float esc = (float)aw / (float)ARENA_CAP;
        for (int i = 0; i < n_alive; i++) {
            DrawRectangle((int)(ax + alive[i].off * esc), ay + 8,
                          (int)(alive[i].len * esc) - 2 > 2 ? (int)(alive[i].len * esc) - 2 : 2,
                          ah - 16, colorOfHue(alive[i].hue));
        }
        /* el bump pointer (off) */
        int bx = ax + (int)(arena.off * esc);
        DrawLine(bx, ay - 6, bx, ay + ah + 6, (Color){ 240, 200, 70, 255 });
        /* el highwater: línea roja que nunca baja */
        int hx = ax + (int)(sa->peak * esc);
        DrawLine(hx, ay - 10, hx, ay + ah + 10, C_OOM);
        DrawText("highwater (peak): nunca baja", hx + 6, ay - 26, 14, C_OOM);
        DrawText("bump (off)", bx + 6, ay + ah + 10, 14, (Color){ 240, 200, 70, 255 });

        /* el pool: cuadrícula de bloques */
        DrawText("pool de 64 bloques (alloc/free O(1)):", 60, 190, 16,
                 (Color){ 150, 160, 190, 255 });
        for (int i = 0; i < POOL_CELLS; i++) {
            int cx = 60 + (i % 16) * 52, cy = 214 + (i / 16) * 52;
            DrawRectangle(cx, cy, 44, 44, pool_cells[i]
                          ? (Color){ 90, 200, 120, 255 } : (Color){ 52, 58, 74, 255 });
            DrawRectangleLinesEx((Rectangle){ (float)cx, (float)cy, 44, 44 }, 1.5f,
                                 (Color){ 90, 100, 120, 255 });
        }

        if (notice[0] || oom_flash > 0)
            DrawText(notice[0] ? notice : "OOM contado", 60, 396, 16,
                     oom_flash > 0 ? C_OOM : cNotice);
        DrawText(stats_line, 60, 424, 14, (Color){ 150, 160, 190, 255 });
        DrawText("sin malloc del módulo: el buffer es del host · agotarse se Cuenta, nunca malloc silencioso",
                 60, WIN_H - 24, 14, (Color){ 130, 140, 160, 255 });
        EndDrawing();
    }

    if (shot) TakeScreenshot(shotPath);
    CloseWindow();
    if (shot) printf("captura: %s (arena peak %zu, ooms %llu)\n", shotPath,
                     arena.stats.peak, (unsigned long long)arena.stats.ooms);
    return 0;
}
