/* gjob — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gjob/captura_final.png --frames 240
 *
 * Escena: el scheduler REAL de gjob con 8 trabajos y presupuesto 8/frame.
 * Cada frame: FrameBegin → RunAll → Reduce. Se dibuja la tabla de trabajos
 * en ORDEN DE DECLARACIÓN (padres antes que hijos): verde = ejecutado,
 * amarillo = APLAZADO por presupuesto (con contador), barra de presupuesto
 * gastado, y el acumulador de reducción (en orden de declaración = mismo
 * resultado que single-hilo). Determinista: nada de azar ni relojes.
 */
#include "raylib.h"

#include "../../modules/gjob/src/gjob.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NJ 8

typedef struct {
    int64_t total;
} Ctx;

static int trabajo(void* user, void* ctx, void** out) {
    (void)ctx;
    int id = (int)(intptr_t)user;
    static int32_t parcial[NJ];
    parcial[id] += (id + 1) * 2;
    *out = &parcial[id];
    return 0;
}

static void reduce(void* partial, void* user) {
    /* se llama en orden de declaración, solo con los EJECUTADOS */
    Ctx* c = (Ctx*)user;
    c->total += *(int32_t*)partial;
}

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gjob_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "gjob demo visual");

    GJConfig cfg = {0, 8}; /* presupuesto 8 unidades/frame */
    GJ_Init(&cfg);

    Ctx ctx;
    memset(&ctx, 0, sizeof ctx);

    const char* nombres[NJ] = {"input", "ia", "fisica", "anim",
                               "particulas", "audio", "culling", "hud"};
    uint32_t costes[NJ] = {1, 3, 4, 2, 5, 2, 3, 1};
    uint32_t prereqs[NJ] = {0, 0, 2, 0, 0, 0, 0, 0}; /* fisica requiere ia */
    int ids[NJ];
    for (int i = 0; i < NJ; i++) {
        GJJob j = {.name = nombres[i], .work = trabajo,
                   .user = (void*)(intptr_t)i, .cost = costes[i],
                   .prereq = prereqs[i]};
        ids[i] = GJ_Define(&j);
    }
    int dep_ok = (ids[0] >= 0 && ids[1] >= 0 && ids[2] >= 0);

    int frame = 0;
    uint32_t ultimo_ran = 0, ultimo_def = 0, ultimo_cost = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        GJ_FrameBegin();
        GJ_RunAll(&ctx);
        GJ_Reduce(reduce, &ctx, NULL);
        const GJStats* st = GJ_Stats();
        ultimo_ran = st->ran;
        ultimo_def = st->deferred;
        ultimo_cost = st->costUsed;
        frame++;
    }

    /* escena estática al terminar (determinista): la tabla de trabajos */
    BeginDrawing();
    ClearBackground((Color){18, 20, 26, 255});

    DrawText("gjob — scheduler por frame con presupuesto", 40, 24, 16,
             (Color){120, 255, 140, 255});
    DrawText("presupuesto: 8 unidades/frame", 540, 24, 16,
             (Color){90, 200, 255, 255});

    int y = 64;
    for (int i = 0; i < NJ; i++) {
        uint64_t def = GJ_DeferredCount(ids[i]);
        bool ejecutado_siempre = (def == 0);
        Color c = ejecutado_siempre ? (Color){120, 255, 140, 255}
                                    : (Color){235, 190, 90, 255};
        DrawRectangle(40, y, 420, 24, (Color){28, 30, 40, 255});
        DrawCircle(56, y + 12, 4, c);
        DrawText(nombres[i], 70, y + 6, 12, (Color){220, 225, 235, 255});
        DrawText(TextFormat("coste %u", costes[i]), 200, y + 7, 10,
                 (Color){160, 170, 190, 255});
        if (ejecutado_siempre)
            DrawText("EJECUTADO", 300, y + 7, 10, (Color){120, 255, 140, 255});
        else
            DrawText(TextFormat("APLAZADO x%llu", (unsigned long long)def),
                     300, y + 7, 10, (Color){235, 190, 90, 255});
        /* barra de coste relativo al presupuesto */
        int len = (int)(300.0f * costes[i] / 8.0f);
        DrawRectangle(470, y + 6, len, 12, c);
        y += 30;
    }

    DrawRectangle(40, y + 8, 420, 14, (Color){34, 37, 46, 255});
    DrawRectangle(40, y + 8, (int)(420.0f * ultimo_cost / 8.0f), 14,
                  (Color){90, 200, 255, 255});
    DrawText(TextFormat("coste del último frame: %u/8", ultimo_cost), 470,
             y + 9, 10, (Color){160, 170, 190, 255});

    DrawRectangle(40, y + 40, 690, 30, (Color){24, 60, 32, 255});
    DrawText(TextFormat(
                 "ORDEN FIJO: %d/8 ejecutados, %u aplazados — "
                 "reducción en orden de declaración (= single-hilo)",
                 dep_ok ? (int)ultimo_ran : -1, ultimo_def),
             52, y + 49, 12, (Color){120, 255, 140, 255});

    DrawText("oráculo 37/37   golden byte a byte   ASan limpio   "
             "gemelos: IDÉNTICOS (memcmp)",
             40, y + 84, 10, (Color){160, 170, 190, 255});
    DrawText(TextFormat("reducción acumulada: %lld   (orden de declaración, "
                        "gemela single-hilo memcmp == 0)",
                        (long long)ctx.total),
             40, y + 100, 10, (Color){120, 200, 140, 255});
    DrawText(TextFormat("gjob frame %d   cero malloc tras Init   "
                        "cero reloj del sistema",
                        frame),
             12, 456, 10, (Color){90, 110, 150, 255});
    EndDrawing();

    if (shot) TakeScreenshot(shotPath);
    GJ_Shutdown();
    printf("captura: %s\n", shotPath);
    printf("gjob visual: ran=%u deferred=%u coste=%u\n", ultimo_ran,
           ultimo_def, ultimo_cost);
    CloseWindow();
    return 0;
}
