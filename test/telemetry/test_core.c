// test_core.c — ORÁCULO del núcleo de Telemetría sobre gtest (framework
// de la casa). Migración F0: mismos escenarios y checks que el oráculo
// clásico (35), ahora contabilizados por GTTester (un fallo jamás
// aborta; GT_ExitCode decide). Nuevo: fuzz determinista 20k con reloj
// falso avanzado por LCG + golden TEXTO de la captura
// (../../test/telemetry/golden/fuzz_capture_v1.txt) + presupuesto como límite duro.
// El reloj es INYECTADO y manual: mismo guion -> mismos números.
#define _POSIX_C_SOURCE 199309L

#include "../../modules/telemetry/src/rlt.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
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

#define NEAR(a, b) (fabs((a) - (b)) < 1e-9)

/* -------------------------------------------------------- oráculo 1:1 -- */

static void test_ciclo_and_scope(GTTester* t)
{
    RLT_Info info;
    RLT_Init(16.6);
    RLT_SetClock(fake_clock, NULL);
    GT_CheckEqI64(t, RLT_N(), 0, "cero canales tras Init");

    RLT_FrameBegin();                       // frameStart = 100.0
    int id = RLT_Begin("fisica");
    advance(2.5);
    RLT_End();                              // scope = 2.5
    RLT_FrameEnd();                         // frameMs = 2.5
    GT_Check(t, id >= 0, "id de canal válido");
    GT_CheckEqI64(t, RLT_Find("fisica"), id, "Find por nombre");
    GT_Check(t, RLT_Get(id, &info) && NEAR(info.ms, 2.5), "scope mide 2.5 ms");
    GT_Check(t, NEAR(RLT_FrameMs(), 2.5), "frameMs = fin - inicio");
    GT_CheckEqI64(t, info.count, 1, "scope cuenta 1 llamada");

    /* anidación */
    RLT_FrameBegin();
    RLT_Begin("update");
        RLT_Begin("ai"); advance(3.0); RLT_End();
        advance(7.0);                        // resto del update
    RLT_End();
    RLT_FrameEnd();
    GT_Check(t, RLT_Get(RLT_Find("update"), &info) && NEAR(info.ms, 10.0),
             "padre = 10 ms");
    GT_Check(t, RLT_Get(RLT_Find("ai"), &info) && NEAR(info.ms, 3.0),
             "hijo = 3 ms");

    /* scope colgado (FrameEnd cierra lo abierto) */
    RLT_FrameBegin();
    RLT_Begin("colgado");
    advance(5.0);
    RLT_FrameEnd();                          // sin End
    GT_Check(t, RLT_Get(RLT_Find("colgado"), &info) && NEAR(info.ms, 5.0),
             "colgado se cierra en FrameEnd");
    GT_CheckEqI64(t, RLT_FrameOverBudget(), 0, "sin presupuesto: sin aviso");

    /* contadores y gauges */
    RLT_FrameBegin();
    RLT_Count("draws", 30);
    RLT_Count("draws", 12);
    RLT_Gauge("memoria_kb", 8123.0);
    RLT_Gauge("memoria_kb", 8192.0);         // el último valor manda
    advance(1.0);
    RLT_FrameEnd();
    GT_Check(t, RLT_Get(RLT_Find("draws"), &info) && info.count == 42,
             "contador suma 42");
    GT_Check(t, RLT_Get(RLT_Find("memoria_kb"), &info) && NEAR(info.ms, 8192.0),
             "gauge: último valor");
    GT_Check(t, RLT_Get(RLT_Find("memoria_kb"), &info) && info.histLen == 1,
             "gauge guarda historia");

    /* presupuesto por canal + global */
    RLT_Budget("ai", 1.0);                   // ai duró 3 ms: pasa
    RLT_FrameBegin();
    RLT_Begin("ai"); advance(2.0); RLT_End();
    advance(1.0);
    RLT_FrameEnd();
    GT_Check(t, RLT_Get(RLT_Find("ai"), &info) && info.over == 1,
             "canal ai over (2.0 > 1.0)");
    GT_CheckEqI64(t, RLT_FrameOverBudget(), 1, "over de canal sube al frame");

    RLT_Shutdown();
    RLT_Init(5.0);                           // presupuesto global 5 ms
    RLT_SetClock(fake_clock, NULL);
    RLT_FrameBegin();
    advance(6.0);
    RLT_FrameEnd();
    GT_Check(t, RLT_FrameMs() > 5.0 && RLT_FrameOverBudget() == 1,
             "frame over global (6 > 5)");
}

static void test_anillo(GTTester* t)
{
    RLT_Info info;
    RLT_Shutdown();
    RLT_Init(0.0);
    RLT_SetClock(fake_clock, NULL);
    for (int f = 1; f <= 130; f++) {
        RLT_FrameBegin();
        RLT_Gauge("v", (double)f);
        advance(0.1);
        RLT_FrameEnd();
    }
    GT_Check(t, RLT_Get(RLT_Find("v"), &info) && info.histLen == RLT_HISTORY,
             "anillo lleno a 128");
    GT_Check(t, RLT_Get(RLT_Find("v"), &info) && info.history[0] == 129.0f,
             "anillo: muestra 129");
    GT_Check(t, RLT_Get(RLT_Find("v"), &info) && info.history[1] == 130.0f,
             "anillo: muestra 130");
    GT_Check(t, RLT_Get(RLT_Find("v"), &info) && NEAR(info.maxMs, 130.0),
             "max = 130");
    GT_Check(t, RLT_Get(RLT_Find("v"), &info) && NEAR(info.avgMs, 65.5),
             "avg = 65.5");
    GT_Check(t, RLT_Get(RLT_Find("v"), &info) && info.totalCount == 0,
             "gauge no cuenta");
}

static void test_checksum_and_toggle(GTTester* t)
{
    /* checksum determinista */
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
    GT_Check(t, sums[0][0] == sums[1][0] && sums[0][1] == sums[1][1]
                  && sums[0][2] == sums[1][2],
             "checksum: mismo guion -> mismos checksums");
    GT_Check(t, sums[0][0] != sums[0][1],
             "checksum: frame distinto -> checksum distinto");

    /* soft-toggle en runtime */
    RLT_Init(0.0);
    RLT_SetClock(fake_clock, NULL);
    RLT_SetEnabled(0);
    GT_CheckEqI64(t, RLT_Begin("x"), -1, "apagado: Begin devuelve -1");
    RLT_End();
    RLT_FrameBegin();
    RLT_FrameEnd();
    GT_CheckEqI64(t, RLT_N(), 0, "apagado: no crea canales");
    RLT_SetEnabled(1);
    RLT_FrameBegin();
    GT_Check(t, RLT_Begin("x") >= 0, "reencendido: vuelve a medir");
    RLT_End();
    RLT_FrameEnd();

    /* anidación al límite (RLT_MAX_DEPTH) */
    RLT_Shutdown();
    RLT_Init(0.0);
    RLT_SetClock(fake_clock, NULL);
    RLT_FrameBegin();
    int ok = 1;
    for (int i = 0; i < RLT_MAX_DEPTH; i++) if (RLT_Begin("niv") < 0) ok = 0;
    GT_Check(t, ok, "anida RLT_MAX_DEPTH niveles");
    GT_CheckEqI64(t, RLT_Begin("niv"), -1, "nivel extra rechazado");
    RLT_FrameEnd();                          // cierra todos
}

static void test_summary_capture(GTTester* t)
{
    RLT_Shutdown();
    RLT_Init(5.0);
    RLT_SetClock(fake_clock, NULL);
    FILE *cap = tmpfile();
    GT_Check(t, cap != NULL, "tmpfile para resumen");
    RLT_CaptureStart(cap, RLT_CAP_SUMMARY);
    RLT_Budget("ai", 1.5);                   // declarado ANTES: 2 frames lo pasan
    for (int f = 0; f < 4; f++) {
        RLT_FrameBegin();
        RLT_Begin("ai"); advance(f < 2 ? 1.0 : 2.0); RLT_End();
        advance(0.5);
        RLT_FrameEnd();
    }
    RLT_CaptureStop();                       // escribe el resumen al cerrar
    fflush(cap);                             // stdio: flush antes de releer
    fseek(cap, 0, SEEK_SET);
    char buf[2048]; size_t got = fread(buf, 1, sizeof buf - 1, cap);
    buf[got] = 0;
    fclose(cap);
    {   /* ai: avg (1+1+2+2)/4 = 1.5, max 2.0, 2 frames over, y NINGUNA fila f; */
        char *s = strstr(buf, "s;ai;t;");
        GT_Check(t, s != NULL, "resumen: línea del canal ai");
        double avg = 0, max = 0; long over = 0, fr = 0;
        if (s) sscanf(s, "s;%*[^;];t;%ld;%lf;%lf;%ld;", &fr, &avg, &max, &over);
        GT_Check(t, fr == 4 && NEAR(avg, 1.5) && NEAR(max, 2.0),
                 "resumen: avg/max de ai");
        GT_CheckEqI64(t, over, 2, "resumen: 2 frames over en ai");
        GT_Check(t, strstr(buf, "\nf;") == NULL && strncmp(buf, "f;", 2) != 0,
                 "resumen: sin filas por frame");
    }
}

/* ------------------------------------------------ fuzz + golden texto -- */

/* Reloj falso avanzado por LCG: mismas (semilla, iteraciones) → misma
 * secuencia de guiones → misma captura. Invariantes por frame: FrameMs
 * == delta exacto del reloj falso; canales ≤ 64; anillo ≤ HISTORY. */
#define F_NAMES 8
static const char* F_N[F_NAMES] = { "fisica", "ai", "render", "gui",
                                    "audio", "particles", "net", "save" };

typedef struct {
    double frameStart;
    double esperado;      /* ms que debería medir el frame */
    bool   inFrame;
    bool   enabled;
    bool   frameOk;       /* frame begun y NO tocado por un toggle:
                           * FrameBegin/End son no-op apagado (frameStart
                           * quedaría rancio): el invariante de FrameMs
                           * solo se exige en frames limpios */
} FCtx;

static int f_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)caso;
    FCtx* f = (FCtx*)ud;
    const char* nom = F_N[b % F_NAMES];
    switch (a % 7) {
    case 0: /* frame begin (si ya hay uno abierto, esta op no hace nada:
             * FrameBegin repetido no es un contrato violado) */
        if (f->inFrame) return 0;
        RLT_FrameBegin();
        f->frameStart = g_t;
        f->esperado = 0.0;
        f->inFrame = true;
        f->frameOk = f->enabled;
        break;
    case 1: { /* scope begin/advance/end */
        double delta = (double)(a % 5) * 0.25;
        if (RLT_Begin(nom) < 0) { if (f->enabled) return 11; break; }
        advance(delta);
        RLT_End();
        if (f->inFrame) f->esperado += delta;
        break;
    }
    case 2: { /* contador: id de canal (>=0) si encendido, -1 si apagado */
        int rc = RLT_Count(nom, (int)(b % 7) - 3);
        if (f->enabled ? rc < 0 : rc != -1) return 12;
        break;
    }
    case 3: { /* gauge: id de canal (>=0) si encendido, -1 si apagado */
        int rc = RLT_Gauge(nom, (double)(b % 1000) * 0.5);
        if (f->enabled ? rc < 0 : rc != -1) return 13;
        break;
    }
    case 4: /* presupuesto por canal */
        RLT_Budget(nom, (double)(a % 4));
        break;
    case 5: /* frame end + invariantes */
        if (!f->inFrame) {
            RLT_FrameBegin();
            f->frameStart = g_t;
            f->esperado = 0.0;
            f->inFrame = true;
            f->frameOk = f->enabled;
        }
        advance((double)(b % 3) * 0.5);
        f->esperado += (double)(b % 3) * 0.5;
        RLT_FrameEnd();
        f->inFrame = false;
        if (f->frameOk && f->enabled && !NEAR(RLT_FrameMs(), f->esperado))
            return 14;
        if (RLT_N() > 64) return 15;
        break;
    default: /* soft-toggle */
        f->enabled = !f->enabled;
        RLT_SetEnabled(f->enabled ? 1 : 0);
        if (!f->enabled) f->frameOk = false; /* el frame vivo queda rancio */
        break;
    }
    return 0;
}

int main(void)
{
    GTTester* t = GT_New("telemetry rlt");

    test_ciclo_and_scope(t);
    test_anillo(t);
    test_checksum_and_toggle(t);
    test_summary_capture(t);

    /* fuzz 20k con reloj falso + golden de captura + presupuesto duro */
    {
        static FCtx f;
        memset(&f, 0, sizeof f);
        f.enabled = true;
        RLT_Shutdown();
        RLT_Init(0.0);
        RLT_SetClock(fake_clock, NULL);
        g_t = 100.0;
        GT_Fuzz(t, "telemetry rlt", 0x7A4C50u, 20000u, f_op, &f);
        RLT_Shutdown();

        /* golden TEXTO: escena fija de 5 frames con captura completa */
        RLT_Init(5.0);
        RLT_SetClock(fake_clock, NULL);
        g_t = 100.0;
        FILE* cap = tmpfile();
        GT_Check(t, cap != NULL, "tmpfile para golden de captura");
        RLT_CaptureStart(cap, RLT_CAP_PER_FRAME | RLT_CAP_SUMMARY);
        RLT_Budget("ai", 1.0);
        for (int k = 0; k < 5; k++) {
            RLT_FrameBegin();
            RLT_Begin("fisica"); advance(1.0 + 0.25 * k); RLT_End();
            RLT_Begin("ai"); advance(k < 3 ? 0.5 : 1.5); RLT_End();
            RLT_Count("draws", 7 + k);
            RLT_Gauge("memoria_kb", 1000.0 + 10.0 * k);
            advance(0.5);
            RLT_FrameEnd();
        }
        RLT_CaptureStop();
        fflush(cap);
        fseek(cap, 0, SEEK_SET);
        static char capbuf[16384];
        size_t got = fread(capbuf, 1, sizeof capbuf - 1, cap);
        capbuf[got] = 0;
        fclose(cap);
        GT_GoldenText(t, "../../test/telemetry/golden/fuzz_capture_v1.txt", capbuf);
        RLT_Shutdown();

        /* presupuesto: frame de 16 canales ≤ 0.05 ms (límite duro) */
        RLT_Init(16.6);
        RLT_SetClock(NULL, NULL);            /* reloj real solo para MEDIR */
        for (int i = 0; i < 16; i++) {
            char name[16];
            snprintf(name, sizeof name, "sub%d", i);
            RLT_Begin(name); RLT_End();      /* crea los 16 fuera de medida */
        }
        const int FRAMES = 2000;
        double t0 = rlt_wall_ms();
        for (int k = 0; k < FRAMES; k++) {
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
        printf("coste medido: %.4f ms/frame (16 canales, %d frames)\n",
               perFrame, FRAMES);
        GT_Budget(t, "frame 16 canales", perFrame, 0.05);
        RLT_Shutdown();
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
