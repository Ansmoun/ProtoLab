/* demo_gworld_visual.c — demo visual autónoma de gworld (protocolo de
 * madurez): una COLONIA de entidades del mundo jugada en vivo —
 * wander determinista, plagas periódicas que dan lápida (GW_Destroy) y
 * reuso de ranuras con generación nueva (GW_Spawn). Los recién nacidos
 * (ranura reusada, gen joven) se ven DORADOS; los veteranos, AZULES.
 * El núcleo decide quién vive y dónde está; esto solo pinta.
 * Determinista: paso fijo 60 Hz, movimiento 3-senos, plagas por frame.
 * --shot <ruta> [--frames N]: captura PNG al terminar (tras EndDrawing). */
#include "gworld.h"
#include "raylib.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIN_W 960
#define WIN_H 540
#define N_AGENTES 48
#define PLAGA_CADA 45
#define PLAGA_K 4

typedef struct Pos { float x, y; int32_t nacido; } Pos;

static float seno3(float t, float f, float p)
{
    return 0.5f * sinf(t * f + p) + 0.3f * sinf(t * f * 2.3f + p * 1.7f)
         + 0.2f * sinf(t * f * 4.1f + p * 2.9f);
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    GWConfig cfg = { 0, 0 };
    if (GW_Init(&cfg) != GW_OK) return 1;
    int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                              .name = "pos" });
    if (tPos < 0) return 1;

    GWEntity ag[N_AGENTES];
    for (int i = 0; i < N_AGENTES; i++) {
        ag[i] = GW_Spawn();
        Pos p = { .x = 80.0f + 800.0f * (0.5f + 0.5f * sinf(i * 2.399963f)),
                  .y = 80.0f + 380.0f * (0.5f + 0.5f * sinf(i * 1.2347f + 1.0f)),
                  .nacido = 0 };
        GW_Attach(ag[i], tPos, &p);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(WIN_W, WIN_H, "gworld: colonia con plagas");
    SetTargetFPS(0);
    double time = 0.0;
    int frame = 0;
    int vivos = 0, genMax = 0, destruidos = 0;

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        /* think: wander determinista (3-senos por indice) */
        for (int i = 0; i < N_AGENTES; i++) {
            if (!GW_Alive(ag[i])) continue;
            Pos *p = GW_Get(ag[i], tPos);
            if (!p) continue;
            p->x += 26.0f * seno3((float)time, 0.9f, i * 0.7f);
            p->y += 26.0f * seno3((float)time, 1.1f, i * 0.7f + 2.1f);
            if (p->x < 40) p->x = 40;   if (p->x > WIN_W - 40) p->x = WIN_W - 40;
            if (p->y < 70) p->y = 70;   if (p->y > WIN_H - 30) p->y = WIN_H - 30;
        }
        /* plaga: lápida de K agentes (indices vivos menores) y reuso */
        if (frame > 0 && frame % PLAGA_CADA == 0) {
            int matados = 0;
            for (int i = 0; i < N_AGENTES && matados < PLAGA_K; i++) {
                if (GW_Alive(ag[i]) == 1) { GW_Destroy(ag[i]); matados++; }
            }
            destruidos += matados;
            for (int i = 0; i < N_AGENTES && matados > 0; i++) {
                if (GW_Alive(ag[i]) == 0) {
                    ag[i] = GW_Spawn();          /* ranura reusada, gen+1 */
                    if (ag[i]) {
                        Pos p = { .x = 120.0f + 720.0f * (0.5f + 0.5f * sinf(i * 3.1f + frame)),
                                  .y = 120.0f + 300.0f * (0.5f + 0.5f * sinf(i * 2.7f + frame)),
                                  .nacido = frame };
                        GW_Attach(ag[i], tPos, &p);
                        matados--;
                    }
                }
            }
        }

        const GWStats *st = GW_Stats();
        vivos = (int)st->live; genMax = (int)st->genMax;

        BeginDrawing();
        ClearBackground((Color){ 16, 18, 26, 255 });
        for (int i = 0; i < N_AGENTES; i++) {
            if (!GW_Alive(ag[i])) continue;
            Pos *p = GW_Get(ag[i], tPos);
            if (!p) continue;
            int edad = frame - p->nacido;
            Color c = (edad < 90) ? (Color){ 240, 200, 70, 255 }
                                  : (Color){ 80, 150, 230, 255 };
            DrawCircle((int)p->x, (int)p->y, 7.0f, c);
        }
        DrawText(TextFormat("gworld  vivos: %d  nacidos: %lld  lapidas: %lld  genMax: %d",
                            vivos, (long long)st->spawnedTotal,
                            (long long)st->destroyedTotal, genMax),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("plaga cada 45 frames: lapida + reuso de ranura (nuevos en dorado)",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        EndDrawing();

        time += 1.0 / 60.0;
        frame++;
    }

    GW_Shutdown();
    if (shot) TakeScreenshot(shotPath);
    CloseWindow();
    if (shot) printf("captura: %s (vivos %d, genMax %d)\n", shotPath, vivos, genMax);
    return 0;
}
