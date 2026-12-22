/* test_gprofile.c — oráculo gtest de gprofile (puerta 4, U-4).
 *
 * Reloj FALSO inyectado (handmade H2): deltas deterministas con números
 * exactos. Golden del dump del frame (texto, byte a byte). Presupuestos
 * con límite duro. Los totales de sesión se verifican APARTE del golden
 * (lección OMEGA 2026-12-18: acumulativos fuera de la comparación).
 */
#include "gprofile.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>
#include <string.h>

/* reloj falso: acumulador que avanza `g_step` ns por llamada */
static uint64_t g_t = 0;
static uint64_t g_step = 7;
static uint64_t fake_now(void)
{
    g_t += g_step;
    return g_t;
}

static void reset_clock(void)
{
    g_t = 0;
    g_step = 7;
}

/* reloj guionado: devuelve los valores de una tabla, en orden */
static const uint64_t *g_guion = NULL;
static int g_guion_i = 0;
static uint64_t guion_now(void)
{
    return g_guion[g_guion_i++];
}

int main(void)
{
    GTTester *t = GT_New("gprofile oracle");

    /* 1. Init idempotente + interning de zonas */
    {
        GT_CheckEqI64(t, GPR_Init(), 0, "init");
        GT_CheckEqI64(t, GPR_Init(), 0, "init idempotente");
        int a = GPR_Zone("sim");
        int b = GPR_Zone("fisica");
        int a2 = GPR_Zone("sim");
        GT_Check(t, a == 0 && b == 1 && a2 == a, "interning: mismo nombre = mismo id");
        GT_CheckEqI64(t, GPR_ZoneCount(), 2, "zoneCount");
        GT_CheckEqI64(t, GPR_Zone(NULL), -1, "nombre NULL = -1");
        char long_name[64];
        memset(long_name, 'x', sizeof long_name);
        long_name[63] = '\0';
        int lz = GPR_Zone(long_name);
        GT_Check(t, lz == 2, "nombre largo se registra");
        int lz2 = GPR_Zone(long_name);
        GT_Check(t, lz2 == lz, "nombre largo truncado = mismo id (interning)");
        GT_Check(t, strlen(GPR_ZoneName(lz)) <= 31, "truncado a 31 chars");
    }

    /* 2. reloj nulo por defecto: contabilidad exacta en ceros */
    {
        int z = GPR_Zone("nula");
        GPR_BeginFrame();
        GPR_ZoneBegin(z);
        GPR_ZoneEnd();
        const GPRZoneStats *s = GPR_Stats(z);
        GT_Check(t, s && s->calls == 1 && s->totalNs == 0 && s->selfNs == 0
                  && s->maxNs == 0, "reloj nulo: 1 llamada, costes 0");
        GPR_BeginFrame();
    }

    /* 3. jerarquía exacta con reloj guionado: A[ B ] */
    {
        GPR_Shutdown();
        GPR_Init();
        reset_clock();
        GPR_SetClock(guion_now);
        int A = GPR_Zone("A"), B = GPR_Zone("B");
        static const uint64_t guion[] = {100, 150, 250, 400}; /* A.b B.b B.e A.e */
        g_guion = guion;
        g_guion_i = 0;
        GPR_BeginFrame();
        GPR_ZoneBegin(A);
        GPR_ZoneBegin(B);
        GPR_ZoneEnd();
        GPR_ZoneEnd();
        const GPRZoneStats *sa = GPR_Stats(A);
        const GPRZoneStats *sb = GPR_Stats(B);
        GT_Check(t, sb && sb->calls == 1 && sb->totalNs == 100 && sb->selfNs == 100
                  && sb->maxNs == 100, "B hoja: total=self=100 exacto");
        GT_Check(t, sa && sa->calls == 1 && sa->totalNs == 300 && sa->selfNs == 200
                  && sa->maxNs == 300, "A padre: total 300, self 200 exacto");
        GT_CheckEqU64(t, GPR_Global()->ends, 2, "2 ends");
        GT_CheckEqU64(t, GPR_Global()->depthMax, 2, "depthMax 2");
        GPR_BeginFrame();
    }

    /* 4. self exacta con 3 niveles y repeticiones:
     * A[ B[ C C ] B[ C ] ] con reloj falso de paso fijo */
    {
        GPR_Shutdown();
        GPR_Init();
        reset_clock();
        GPR_SetClock(fake_now);
        int A = GPR_Zone("A"), B = GPR_Zone("B"), C = GPR_Zone("C");
        GPR_BeginFrame();
        GPR_ZoneBegin(A);            /* t=7 */
        GPR_ZoneBegin(B);            /* t=14 */
        GPR_ZoneBegin(C);            /* t=21 */
        GPR_ZoneEnd();               /* C: 28-21=7 */
        GPR_ZoneBegin(C);            /* t=35 */
        GPR_ZoneEnd();               /* C: 42-35=7 */
        GPR_ZoneEnd();               /* B: 49-14=35, hijos 14 -> self 21 */
        GPR_ZoneBegin(B);            /* t=56 */
        GPR_ZoneBegin(C);            /* t=63 */
        GPR_ZoneEnd();               /* C: 70-63=7 */
        GPR_ZoneEnd();               /* B: 77-56=21, hijos 7 -> self 14 */
        GPR_ZoneEnd();               /* A: 84-7=77, hijos 56 -> self 21 */
        const GPRZoneStats *sa = GPR_Stats(A);
        const GPRZoneStats *sb = GPR_Stats(B);
        const GPRZoneStats *sc = GPR_Stats(C);
        GT_Check(t, sc && sc->calls == 3 && sc->totalNs == 21 && sc->selfNs == 21
                  && sc->maxNs == 7, "C: 3 llamadas, total 21, max 7");
        GT_Check(t, sb && sb->calls == 2 && sb->totalNs == 56 && sb->selfNs == 35,
                 "B: 2 llamadas, total 56, self 35");
        GT_Check(t, sa && sa->calls == 1 && sa->totalNs == 77 && sa->selfNs == 21,
                 "A: total 77, self 21 (56 hijos)");
        /* totales de sesión separados del golden (lección OMEGA) */
        GT_CheckEqU64(t, GPR_Global()->begins, 6, "6 begins");
        GT_CheckEqU64(t, GPR_Global()->ends, 6, "6 ends");
        GPR_BeginFrame();
    }

    /* 5. BeginFrame resetea el frame y cierra zonas sin cerrar */
    {
        GPR_Shutdown();
        GPR_Init();
        reset_clock();
        GPR_SetClock(fake_now);
        int z = GPR_Zone("colgada");
        GPR_BeginFrame();
        GPR_ZoneBegin(z);            /* t=7, sin cerrar */
        GPR_BeginFrame();            /* cierre de urgencia: delta 7 */
        uint64_t st = 0;
        GT_CheckEqU64(t, GPR_Global()->unclosed, 1, "1 zona sin cerrar contada");
        GPR_Session(z, &st, NULL, NULL);
        GT_CheckEqU64(t, st, 7,
                      "colgada: coste hasta el borde en totales de sesión");
        GPR_ZoneBegin(z);            /* t=21 (frame nuevo) */
        GPR_ZoneEnd();               /* delta 7 */
        const GPRZoneStats *s = GPR_Stats(z);
        GT_Check(t, s && s->calls == 1 && s->totalNs == 7,
                 "BeginFrame reseteó el frame (stats frescas)");
        GPR_BeginFrame();
    }

    /* 6. bordes: pila llena, End huérfano, begin descartado emparejado */
    {
        GPR_Shutdown();
        GPR_Init();
        reset_clock();
        GPR_SetClock(fake_now);
        int z = GPR_Zone("z");
        for (int i = 0; i < 64; i++) GPR_ZoneBegin(z); /* pila llena */
        GT_CheckEqU64(t, GPR_Global()->depthMax, 64, "depthMax 64");
        GPR_ZoneBegin(z);            /* 65: descartado */
        GT_CheckEqU64(t, GPR_Global()->discardedBegins, 1, "begin descartado");
        for (int i = 0; i < 64; i++) GPR_ZoneEnd();
        GPR_ZoneEnd();               /* empareja el begin descartado */
        GT_CheckEqU64(t, GPR_Global()->badCalls, 0, "sin ends huérfanos");
        GPR_ZoneEnd();               /* huérfano de verdad */
        GT_CheckEqU64(t, GPR_Global()->badCalls, 1, "End huérfano contado");
        GPR_ZoneBegin(-1);           /* id malo: descartado */
        GPR_ZoneEnd();               /* lo empareja */
        GT_CheckEqU64(t, GPR_Global()->discardedBegins, 2, "2 begins descartados");
        GT_CheckEqU64(t, GPR_Global()->badCalls, 1, "end del id malo no es huérfano");
        GPR_BeginFrame();
    }

    /* 7. Top-N: selfNs DESC, desempate id ASC */
    {
        GPR_Shutdown();
        GPR_Init();
        reset_clock();
        g_step = 7;
        GPR_SetClock(fake_now);
        int alpha = GPR_Zone("alpha"), beta = GPR_Zone("beta"),
            gamma = GPR_Zone("gamma"), delta = GPR_Zone("delta");
        (void)delta; /* sin llamadas: no aparece en Top */
        GPR_BeginFrame();
        GPR_ZoneBegin(alpha);        /* t=7  */
        GPR_ZoneBegin(beta);         /* t=14 */
        GPR_ZoneBegin(gamma);        /* t=21 */
        GPR_ZoneEnd();               /* gamma: 28-21 = 7 */
        GPR_ZoneEnd();               /* beta: 35-14 = 21, self 14 */
        GPR_ZoneEnd();               /* alpha: 42-7 = 35, self 14 (empate con beta) */
        GPRZoneStats top[8];
        int n = GPR_Top(top, 8);
        GT_CheckEqI64(t, n, 3, "Top: 3 zonas con llamadas (delta fuera)");
        GT_Check(t, top[0].selfNs == 14 && top[1].selfNs == 14
                  && top[2].selfNs == 7, "Top: selfs 14/14/7");
        GT_Check(t, top[0].selfNs >= top[1].selfNs
                  && top[1].selfNs >= top[2].selfNs, "Top ordenado DESC");
        /* empate alpha/beta (14=14) → id ASC: alpha (id 0) primero;
         * lo verificamos por orden de registro en el dump */
        char buf[512];
        GPR_Dump(buf, sizeof buf);
        const char *pa = strstr(buf, "alpha"), *pb = strstr(buf, "beta");
        GT_Check(t, pa && pb && pa < pb, "empate: id ASC (alpha antes que beta)");
        GPRZoneStats top2[2];
        GT_CheckEqI64(t, GPR_Top(top2, 2), 2, "Top cap 2 escribe 2");
        GT_CheckEqI64(t, GPR_Top(top2, 0), 0, "Top n=0 escribe 0");
        GPR_BeginFrame();
    }

    /* 8. Dump determinista + golden del frame (byte a byte) */
    {
        GPR_Shutdown();
        GPR_Init();
        reset_clock();
        GPR_SetClock(fake_now);
        int sim = GPR_Zone("sim"), fis = GPR_Zone("fisica"), render = GPR_Zone("render");
        char buf[1024];
        for (int frame = 0; frame < 2; frame++) {
            GPR_BeginFrame();
            GPR_ZoneBegin(sim);
            GPR_ZoneBegin(fis);
            GPR_ZoneEnd();
            GPR_ZoneEnd();
            GPR_ZoneBegin(render);
            GPR_ZoneEnd();
        }
        int n = GPR_Dump(buf, sizeof buf);
        GT_Check(t, n > 0 && (int)strlen(buf) == n, "dump: chars devueltos = strlen");
        const char *ps = strstr(buf, "sim"), *pf = strstr(buf, "fisica"),
                   *pr = strstr(buf, "render");
        GT_Check(t, ps == buf && pf && pr && ps < pf && pf < pr,
                 "dump: orden id ASC (sim, fisica, render)");
        GT_GoldenText(t, "../../test/gprofile/golden/profile_frame_v1.txt", buf);
        /* totales de sesión: 2 frames, aparte del golden (OMEGA) */
        uint64_t st = 0, ss = 0;
        uint32_t sc = 0;
        GT_CheckEqI64(t, GPR_Session(sim, &st, &ss, &sc), 0, "session ok");
        GT_CheckEqU64(t, sc, 2, "sim: 2 llamadas de sesión");
        GT_Check(t, st > 0 && ss > 0 && ss <= st, "sim: totales de sesión > 0");
        GT_CheckEqI64(t, GPR_Session(99, &st, &ss, &sc), -1, "session id malo = -1");
        GPR_BeginFrame();
    }

    /* 9. Dump con cap chico: truncado limpio */
    {
        char buf[32];
        GT_Check(t, GPR_Dump(buf, sizeof buf) < (int)sizeof buf,
                 "cap chico: truncado sin desbordar");
        GT_CheckEqI64(t, GPR_Dump(NULL, 100), 0, "dump NULL = 0");
        GPR_BeginFrame();
    }

    /* 10. presupuestos con límite duro (medición real, CLOCK_MONOTONIC) */
    {
        GPR_Shutdown();
        GPR_Init();
        GPR_SetClock(NULL); /* reloj nulo: mide SOLO el overhead del profiler */
        int z = GPR_Zone("hot");
        const int N = 100000;
        double t0 = GT_NowMs();
        for (int i = 0; i < N; i++) {
            GPR_ZoneBegin(z);
            GPR_ZoneEnd();
        }
        double par = (GT_NowMs() - t0) / (double)N;
        GT_Budget(t, "ZoneBegin+End par", par, 0.0002);

        for (int i = 0; i < 64; i++) {
            char nom[16];
            snprintf(nom, sizeof nom, "zona%d", i);
            int zi = GPR_Zone(nom);
            GPR_ZoneBegin(zi);
            GPR_ZoneEnd();
        }
        GPRZoneStats top[10];
        t0 = GT_NowMs();
        for (int i = 0; i < 1000; i++)
            GPR_Top(top, 10);
        double topMs = (GT_NowMs() - t0) / 1000.0;
        GT_Budget(t, "Top(10) 64 zonas", topMs, 0.002);
        GPR_BeginFrame();
    }

    /* 11. Benchmark de frames: avg/p99/worst y capacidad honesta */
    {
        GPR_Init();
        const GPRFrameStats *fs = GPR_BenchmarkStats();
        GT_Check(t, fs != NULL, "benchmark stats disponible");
        GT_CheckEqU64(t, fs->count, 0, "benchmark: 0 muestras");
        GT_CheckEqU64(t, fs->avgNs, 0, "benchmark: avg 0");
        for (int i = 100; i >= 1; i--) GPR_BenchmarkSample((uint64_t)i);
        fs = GPR_BenchmarkStats();
        GT_CheckEqU64(t, fs->count, 100, "benchmark: count=100");
        GT_CheckEqU64(t, fs->totalNs, 5050, "benchmark: total=5050");
        GT_CheckEqU64(t, fs->avgNs, 50, "benchmark: avg=50");
        GT_CheckEqU64(t, fs->p99Ns, 99, "benchmark: p99=99");
        GT_CheckEqU64(t, fs->worstNs, 100, "benchmark: worst=100");
        GT_CheckEqU64(t, fs->dropped, 0, "benchmark: sin descartes");
        GPR_BenchmarkSample(101);
        fs = GPR_BenchmarkStats();
        GT_CheckEqU64(t, fs->count, 101, "benchmark: muestra 101 almacenada");
        GT_CheckEqU64(t, fs->dropped, 0, "benchmark: aún sin descartes");
        for (int i = 102; i <= 1024; i++) GPR_BenchmarkSample((uint64_t)i);
        GPR_BenchmarkSample(1025);
        fs = GPR_BenchmarkStats();
        GT_CheckEqU64(t, fs->count, 1024, "benchmark: capacidad 1024");
        GT_CheckEqU64(t, fs->dropped, 1, "benchmark: descarte contado");
        GPR_BenchmarkReset();
        GPR_BenchmarkSample(5);
        GPR_BenchmarkSample(1);
        GPR_BenchmarkSample(3);
        fs = GPR_BenchmarkStats();
        GT_CheckEqU64(t, fs->count, 3, "benchmark reset: count=3");
        GT_CheckEqU64(t, fs->totalNs, 9, "benchmark reset: total=9");
        GT_CheckEqU64(t, fs->avgNs, 3, "benchmark reset: avg=3");
        GT_CheckEqU64(t, fs->p99Ns, 3, "benchmark reset: p99=3");
        GT_CheckEqU64(t, fs->worstNs, 5, "benchmark reset: worst=5");
        GPR_Shutdown();
        GT_Check(t, GPR_BenchmarkStats() == NULL, "benchmark stats NULL tras Shutdown");
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
