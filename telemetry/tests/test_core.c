// test_core.c — tests deterministas del nucleo de Telemetria (sin ventana).
// El reloj es INYECTADO y manual: mismo guion -> mismos numeros (oraculo).

#define _POSIX_C_SOURCE 199309L

#include "../src/rlt.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

static double rlt_wall_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

static double g_t = 100.0;
static double fake_clock(void *u) { (void)u; return g_t; }
static void   advance(double ms)  { g_t += ms; }

static int g_checks = 0, g_fails = 0;
#define CHECK(cond, msg) do { g_checks++; if (!(cond)) { g_fails++; \
    printf("FALLO: %s (linea %d)\n", msg, __LINE__); } } while (0)
#define NEAR(a, b) (fabs((a) - (b)) < 1e-9)

int main(void)
{
    RLT_Info info;

    // --- ciclo de vida y scope simple -------------------------------------
    RLT_Init(16.6);
    RLT_SetClock(fake_clock, NULL);
    CHECK(RLT_N() == 0, "cero canales tras Init");

    RLT_FrameBegin();                       // frameStart = 100.0
    int id = RLT_Begin("fisica");
    advance(2.5);
    RLT_End();                              // scope = 2.5
    RLT_FrameEnd();                         // frameMs = 2.5
    CHECK(id >= 0, "id de canal valido");
    CHECK(RLT_Find("fisica") == id, "Find por nombre");
    CHECK(RLT_Get(id, &info) && NEAR(info.ms, 2.5), "scope mide 2.5 ms");
    CHECK(NEAR(RLT_FrameMs(), 2.5), "frameMs = fin - inicio");
    CHECK(info.count == 1, "scope cuenta 1 llamada");

    // --- anidacion ----------------------------------------------------------
    RLT_FrameBegin();
    RLT_Begin("update");
        RLT_Begin("ia"); advance(3.0); RLT_End();
        advance(7.0);                        // resto del update
    RLT_End();
    RLT_FrameEnd();
    CHECK(RLT_Get(RLT_Find("update"), &info) && NEAR(info.ms, 10.0), "padre = 10 ms");
    CHECK(RLT_Get(RLT_Find("ia"), &info) && NEAR(info.ms, 3.0), "hijo = 3 ms");

    // --- scope colgado (FrameEnd cierra lo abierto) -------------------------
    RLT_FrameBegin();
    RLT_Begin("colgado");
    advance(5.0);
    RLT_FrameEnd();                          // sin End
    CHECK(RLT_Get(RLT_Find("colgado"), &info) && NEAR(info.ms, 5.0), "colgado se cierra en FrameEnd");
    CHECK(RLT_FrameOverBudget() == 0, "sin presupuesto: sin aviso");

    // --- contadores y gauges -------------------------------------------------
    RLT_FrameBegin();
    RLT_Count("draws", 30);
    RLT_Count("draws", 12);
    RLT_Gauge("memoria_kb", 8123.0);
    RLT_Gauge("memoria_kb", 8192.0);         // el ultimo valor manda
    advance(1.0);
    RLT_FrameEnd();
    CHECK(RLT_Get(RLT_Find("draws"), &info) && info.count == 42, "contador suma 42");
    CHECK(RLT_Get(RLT_Find("memoria_kb"), &info) && NEAR(info.ms, 8192.0), "gauge: ultimo valor");
    CHECK(RLT_Get(RLT_Find("memoria_kb"), &info) && info.histLen == 1, "gauge guarda historia");

    // --- presupuesto por canal + global -------------------------------------
    RLT_Budget("ia", 1.0);                   // ia duro 3 ms: pasa
    RLT_FrameBegin();
    RLT_Begin("ia"); advance(2.0); RLT_End();
    advance(1.0);
    RLT_FrameEnd();
    CHECK(RLT_Get(RLT_Find("ia"), &info) && info.over == 1, "canal ia over (2.0 > 1.0)");
    CHECK(RLT_FrameOverBudget() == 1, "over de canal sube al frame");

    RLT_Shutdown();
    RLT_Init(5.0);                           // presupuesto global 5 ms
    RLT_SetClock(fake_clock, NULL);
    RLT_FrameBegin();
    advance(6.0);
    RLT_FrameEnd();
    CHECK(RLT_FrameMs() > 5.0 && RLT_FrameOverBudget() == 1, "frame over global (6 > 5)");

    // --- historia en anillo (RLT_HISTORY) -----------------------------------
    RLT_Shutdown();
    RLT_Init(0.0);
    RLT_SetClock(fake_clock, NULL);
    for (int f = 1; f <= 130; f++) {
        RLT_FrameBegin();
        RLT_Gauge("v", (double)f);
        advance(0.1);
        RLT_FrameEnd();
    }
    CHECK(RLT_Get(RLT_Find("v"), &info) && info.histLen == RLT_HISTORY, "anillo lleno a 128");
    CHECK(RLT_Get(RLT_Find("v"), &info) && info.history[0] == 129.0f, "anillo: muestra 129");
    CHECK(RLT_Get(RLT_Find("v"), &info) && info.history[1] == 130.0f, "anillo: muestra 130");
    CHECK(RLT_Get(RLT_Find("v"), &info) && NEAR(info.maxMs, 130.0), "max = 130");
    CHECK(RLT_Get(RLT_Find("v"), &info) && NEAR(info.avgMs, 65.5), "avg = 65.5");
    CHECK(RLT_Get(RLT_Find("v"), &info) && info.totalCount == 0, "gauge no cuenta");

    // --- checksum determinista ----------------------------------------------
    RLT_Shutdown();
    unsigned long sums[2][3];
    for (int run = 0; run < 2; run++) {
        RLT_Init(16.6);
        RLT_SetClock(fake_clock, NULL);
        g_t = 100.0;
        for (int f = 0; f < 3; f++) {
            RLT_FrameBegin();
            RLT_Begin("fisica"); advance(2.0); RLT_End();
            RLT_Count("draws", 7);
            advance(0.5);
            RLT_FrameEnd();
            sums[run][f] = RLT_FrameChecksum();
        }
        RLT_Shutdown();
    }
    CHECK(sums[0][0] == sums[1][0] && sums[0][1] == sums[1][1] && sums[0][2] == sums[1][2],
          "checksum: mismo guion -> mismos checksums");
    CHECK(sums[0][0] != sums[0][1], "checksum: frame distinto -> checksum distinto");

    // --- soft-toggle en runtime ---------------------------------------------
    RLT_Init(0.0);
    RLT_SetClock(fake_clock, NULL);
    RLT_SetEnabled(0);
    CHECK(RLT_Begin("x") == -1, "apagado: Begin devuelve -1");
    RLT_End();
    RLT_FrameBegin();
    RLT_FrameEnd();
    CHECK(RLT_N() == 0, "apagado: no crea canales");
    RLT_SetEnabled(1);
    RLT_FrameBegin();
    CHECK(RLT_Begin("x") >= 0, "reencendido: vuelve a medir");
    RLT_End();
    RLT_FrameEnd();

    // --- anidacion al limite (RLT_MAX_DEPTH) --------------------------------
    RLT_Shutdown();
    RLT_Init(0.0);
    RLT_SetClock(fake_clock, NULL);
    RLT_FrameBegin();
    int ok = 1;
    for (int i = 0; i < RLT_MAX_DEPTH; i++) if (RLT_Begin("niv") < 0) ok = 0;
    CHECK(ok, "anida RLT_MAX_DEPTH niveles");
    CHECK(RLT_Begin("niv") == -1, "nivel extra rechazado");
    RLT_FrameEnd();                          // cierra todos

    // --- resumen de captura (modo RLT_CAP_SUMMARY) ---------------------------
    RLT_Shutdown();
    RLT_Init(5.0);
    RLT_SetClock(fake_clock, NULL);
    FILE *cap = tmpfile();
    CHECK(cap != NULL, "tmpfile para resumen");
    RLT_CaptureStart(cap, RLT_CAP_SUMMARY);
    RLT_Budget("ia", 1.5);                   // declarado ANTES: 2 frames lo pasan
    for (int f = 0; f < 4; f++) {
        RLT_FrameBegin();
        RLT_Begin("ia"); advance(f < 2 ? 1.0 : 2.0); RLT_End();
        advance(0.5);
        RLT_FrameEnd();
    }
    RLT_CaptureStop();                       // escribe el resumen al cerrar
    fflush(cap);                             // stdio: flush antes de releer
    fseek(cap, 0, SEEK_SET);
    char buf[2048]; size_t got = fread(buf, 1, sizeof buf - 1, cap);
    buf[got] = 0;
    fclose(cap);
    {   // ia: avg (1+1+2+2)/4 = 1.5, max 2.0, 2 frames over, y NINGUNA fila f;
        char *s = strstr(buf, "s;ia;t;");
        CHECK(s != NULL, "resumen: linea del canal ia");
        double avg = 0, max = 0; long over = 0, fr = 0;
        if (s) sscanf(s, "s;%*[^;];t;%ld;%lf;%lf;%ld;", &fr, &avg, &max, &over);
        CHECK(fr == 4 && NEAR(avg, 1.5) && NEAR(max, 2.0), "resumen: avg/max de ia");
        CHECK(over == 2, "resumen: 2 frames over en ia");
        CHECK(strstr(buf, "\nf;") == NULL && strncmp(buf, "f;", 2) != 0, "resumen: sin filas por frame");
    }

    // --- coste propio (restriccion declarada: <= 0.05 ms/frame, 16 canales) --
    RLT_Shutdown();
    RLT_Init(16.6);
    RLT_SetClock(NULL, NULL);                // reloj real del sistema
    for (int i = 0; i < 16; i++) {
        char name[16];
        snprintf(name, sizeof name, "sub%d", i);
        RLT_Begin(name); RLT_End();          // crea los 16 canales fuera de medida
    }
    const int FRAMES = 2000;
    double t0 = rlt_wall_ms();
    for (int f = 0; f < FRAMES; f++) {
        RLT_FrameBegin();
        for (int i = 0; i < 16; i++) {
            char name[16];
            snprintf(name, sizeof name, "sub%d", i);
            RLT_Begin(name);
            RLT_End();
        }
        RLT_FrameEnd();
    }
    double perFrame = (rlt_wall_ms() - t0) / (double)FRAMES;
    CHECK(perFrame < 0.05, "coste: frame de 16 canales < 0.05 ms");
    printf("coste medido: %.4f ms/frame (16 canales, %d frames)\n", perFrame, FRAMES);

    RLT_Shutdown();

    printf("%d/%d checks ok\n", g_checks - g_fails, g_checks);
    return g_fails ? 1 : 0;
}
