#define _POSIX_C_SOURCE 199309L
/* demo_visual.c — demo visual de gtest (F0 #2).
 * El tablero NO es decorativo: cada fila EJECUTA una batería real del
 * framework (checks exactos, goldens, fuzz 20k, mínimo 10k, presupuesto
 * medido, comparación de runs) y pinta su resultado: barra de checks
 * pasados/fallidos + tile PASS/FALLO. Una fila inyecta fallos a propósito
 * para mostrar el reporte de fallos. Determinista: nada de reloj en el
 * pintado (solo en la medición del presupuesto).
 * Uso: ./demo_visual [--shot captura.png] [--frames N]
 */
#include "../../modules/gtest/src/gtest.h"
#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- sistema de muestra (misma FIFO del oráculo) ---- */
#define FIFO_CAP 64
typedef struct {
    uint32_t buf[FIFO_CAP];
    uint32_t head, tail, count;
    uint64_t suma;
} Fifo;

static void fifo_reset(Fifo* f) { memset(f, 0, sizeof(*f)); }

static int fifo_push(Fifo* f, uint32_t v)
{
    if (f->count == FIFO_CAP) return 1;
    f->buf[f->tail] = v;
    f->tail = (f->tail + 1) % FIFO_CAP;
    f->count++;
    f->suma += v;
    return 0;
}

static int fifo_pop(Fifo* f, uint32_t* out)
{
    if (f->count == 0) return 2;
    *out = f->buf[f->head];
    f->head = (f->head + 1) % FIFO_CAP;
    f->count--;
    f->suma -= *out;
    return 0;
}

static int fuzz_fifo(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    Fifo* f = (Fifo*)ud;
    if (a & 1u) {
        if (fifo_push(f, b) != 0 && f->count != FIFO_CAP) return 10;
    }
    if (b % 4u == 1u) {
        uint32_t v = 0;
        if (fifo_pop(f, &v) != 0 && f->count != 0) return 11;
    }
    if (f->count > FIFO_CAP) return 12;
    if (f->head >= FIFO_CAP || f->tail >= FIFO_CAP) return 13;
    uint64_t esperado = 0;
    for (uint32_t i = 0; i < f->count; i++)
        esperado += f->buf[(f->head + i) % FIFO_CAP];
    if (f->suma != esperado) return 14;
    (void)caso;
    return 0;
}

#define N_FILAS 7
typedef struct {
    const char* name;
    uint32_t checks;
    uint32_t failures;
    double measured_ms;   /* para la fila de presupuesto */
    double limite_ms;
} Fila;

int main(int argc, char** argv)
{
    const char* shot = NULL;
    int frames = 240;
    for (int i = 1; i < argc - 1; i++) {
        if (!strcmp(argv[i], "--shot")) shot = argv[i + 1];
        if (!strcmp(argv[i], "--frames")) frames = atoi(argv[i + 1]);
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(960, 540, "gtest — framework de verificación (BETA)");
    SetTargetFPS(60);

    /* cada batería se EJECUTA de verdad, una vez, antes del bucle */
    Fila filas[N_FILAS] = { 0 };
    const char* names[N_FILAS] = {
        "checks exactos", "goldens byte a byte", "fuzz fifo 20k",
        "minimo 10k", "presupuesto duro", "comparacion de runs",
        "fallos inyectados (demo)"
    };

    /* 1: checks exactos */
    {
        GTTester* t = GT_New("b1");
        GT_CheckEqU64(t, 7, 7, "u64");
        GT_CheckEqI64(t, -5, -5, "i64");
        GT_CheckEqF64(t, 0.25, 0.25, 1e-9, "f64");
        GT_Check(t, 3 * 4 == 12, "aritmetica");
        GT_CheckBytes(t, "abc", "abc", 3, "bytes");
        filas[0].checks = GT_Passed(t);
        filas[0].failures = GT_Failed(t);
        GT_Free(t);
    }
    /* 2: goldens (usar los commiteados; regeneración NO en la demo) */
    {
        GTTester* t = GT_New("b2");
        unsigned char buf[256];
        for (int i = 0; i < 256; i++) buf[i] = (unsigned char)(i * 7 + 13);
        GT_Golden(t, "../../test/gtest/golden/buffer_v1.bin", buf, sizeof(buf));
        GT_GoldenText(t, "../../test/gtest/golden/report_v1.txt",
                      "gtest: 42 checks, 0 fallos\n");
        filas[1].checks = GT_Passed(t);
        filas[1].failures = GT_Failed(t);
        GT_Free(t);
    }
    /* 3: fuzz 20k determinista */
    {
        GTTester* t = GT_New("b3");
        Fifo f;
        fifo_reset(&f);
        GT_Fuzz(t, "fifo", 0xC0FFEEu, 20000u, fuzz_fifo, &f);
        filas[2].checks = GT_Passed(t);
        filas[2].failures = GT_Failed(t);
        GT_Free(t);
    }
    /* 4: mínimo 10k: 9999 debe FALLAR y 10000 pasar */
    {
        GTTester* t = GT_New("b4");
        Fifo f;
        fifo_reset(&f);
        GT_Fuzz(t, "corto", 1u, 9999u, fuzz_fifo, &f);
        GT_Fuzz(t, "minimo", 1u, 10000u, fuzz_fifo, &f);
        filas[3].checks = GT_Passed(t);
        filas[3].failures = GT_Failed(t);
        GT_Free(t);
    }
    /* 5: presupuesto medido con límite duro */
    {
        GTTester* t = GT_New("b5");
        double acum = 0.0;
        for (int m = 0; m < 200; m++) {
            double a = GT_NowMs();
            GTTester* r = GT_New("muestra");
            for (int i = 0; i < 100; i++) GT_CheckEqU64(r, 1, 1, "m");
            GT_Free(r);
            acum += GT_NowMs() - a;
        }
        double percent = acum / 200.0 / 100.0 * 100.0;
        filas[4].measured_ms = percent;
        filas[4].limite_ms = 1.0;
        GT_Budget(t, "100 checks", percent, 1.0);
        filas[4].checks = GT_Passed(t);
        filas[4].failures = GT_Failed(t);
        GT_Free(t);
    }
    /* 6: comparación de runs (replay determinista) */
    {
        GTTester* t = GT_New("b6");
        Fifo a, b;
        uint32_t s1 = 42u, s2 = 42u;
        fifo_reset(&a); fifo_reset(&b);
        for (uint32_t i = 0; i < 2000u; i++) {
            s1 = s1 * 1664525u + 1013904223u;
            uint32_t x = s1;
            s1 = s1 * 1664525u + 1013904223u;
            (void)fuzz_fifo(i, x, s1, &a);
            s2 = s2 * 1664525u + 1013904223u;
            uint32_t y = s2;
            s2 = s2 * 1664525u + 1013904223u;
            (void)fuzz_fifo(i, y, s2, &b);
        }
        GT_CheckEqHash(t, GT_Hash(&a, sizeof(a)), GT_Hash(&b, sizeof(b)),
                       "replay == replay");
        filas[5].checks = GT_Passed(t);
        filas[5].failures = GT_Failed(t);
        GT_Free(t);
    }
    /* 7: fallos inyectados a propósito (muestra el reporte de fallos) */
    {
        GTTester* t = GT_New("b7");
        GT_CheckEqU64(t, 1, 1, "pasa");
        GT_CheckEqU64(t, 1, 2, "fallo inyectado");
        GT_Check(t, false, "fallo inyectado 2");
        filas[6].checks = GT_Passed(t);
        filas[6].failures = GT_Failed(t);
        GT_Free(t);
    }

    for (int i = 0; i < N_FILAS; i++)
        printf("fila %d %s: %u checks, %u fallos\n", i, names[i],
               filas[i].checks, filas[i].failures);

    uint32_t tot_checks = 0, tot_failures = 0;
    for (int i = 0; i < N_FILAS; i++) {
        tot_checks += filas[i].checks;
        tot_failures += filas[i].failures;
    }

    for (int fr = 0; fr < frames && !WindowShouldClose(); fr++) {
        BeginDrawing();
        ClearBackground((Color) { 12, 14, 22, 255 });

        DrawText("gtest — framework de verificación de ProtoLab",
                 16, 14, 20, (Color) { 255, 220, 200, 255 });
        DrawText(TextFormat("baterias en vivo: %d   checks: %u   fallos: %u",
                            N_FILAS, tot_checks, tot_failures),
                 16, 40, 18, (Color) { 160, 170, 190, 255 });

        DrawText("cada fila EJECUTA su batería real (checks | barra = pasados | tile = veredicto):",
                 16, 84, 16, (Color) { 200, 200, 210, 255 });

        for (int i = 0; i < N_FILAS; i++) {
            int ly = 116 + i * 50;
            bool ok = filas[i].failures == 0 && filas[i].checks > 0;
            Color c = ok ? (Color) { 120, 220, 140, 255 }
                         : (Color) { 255, 120, 120, 255 };
            DrawText(TextFormat("%-26s", names[i]), 20, ly + 8, 15, c);

            /* barra de checks: pasados (verde) / fallos (rojo) */
            uint32_t total = filas[i].checks + filas[i].failures;
            int bw = 520;
            DrawRectangle(300, ly + 4, bw, 30, (Color) { 30, 34, 48, 255 });
            if (total > 0) {
                int wok = (int)((double)filas[i].checks / total * bw);
                DrawRectangle(300, ly + 4, wok, 30,
                              (Color) { 90, 180, 120, 255 });
                if (filas[i].failures)
                    DrawRectangle(300 + wok, ly + 4, bw - wok, 30,
                                  (Color) { 190, 80, 80, 255 });
            }
            DrawRectangleLines(300, ly + 4, bw, 30,
                               (Color) { 70, 76, 96, 255 });
            DrawText(TextFormat("%u/%u", filas[i].checks, total),
                     306, ly + 10, 15, (Color) { 230, 230, 240, 255 });

            /* tile de veredicto */
            DrawRectangle(844, ly + 4, 96, 30, c);
            DrawText(ok ? "PASS" : "FALLO", 858, ly + 10, 17,
                     (Color) { 16, 18, 24, 255 });
        }

        /* presupuesto de la fila 5: barra log con marcador del límite */
        {
            int ly = 452;
            /* el número medido va al log/oráculo (no es determinista en
             * pantalla); aquí solo el veredicto del límite duro */
            bool inside = filas[4].failures == 0;
            DrawText("presupuesto: 100 checks vs limite 1.0 ms — medido en el oracle",
                     300, ly, 14, (Color) { 160, 170, 190, 255 });
            DrawRectangle(300, ly + 26, 520, 8,
                          inside ? (Color) { 120, 200, 255, 255 }
                                 : (Color) { 255, 120, 120, 255 });
        }

        DrawText(TextFormat("veredicto global: %s (%u checks, %u fallos)  exit=%d",
                            tot_failures ? "CON FALLOS (esperado: la fila 7 inyecta)"
                                       : "VERDE",
                            tot_checks, tot_failures,
                            tot_failures ? 1 : 0),
                 16, 512, 16, (Color) { 255, 220, 200, 255 });

        EndDrawing();
    }

    if (shot) {
        TakeScreenshot(shot);
        printf("captura: %s\n", shot);
    }

    CloseWindow();
    return 0;
}
