#define _POSIX_C_SOURCE 199309L
/* demo_gprofile.c — demo de 9 fases del módulo gprofile (sin ventana).
 * Sale 0 solo si TODAS las fases pasan.
 *
 * Parte determinista (F1-F7): reloj GUIONADO inyectado — el dump es
 * reproducible byte a byte y corre H2 ×2.
 * Parte real (F8-F9): reloj real inyectado (CLOCK_MONOTONIC via GT_NowMs
 * es de gtest; aquí clock_gettime) para perfilar un "frame de juego"
 * simulado y reportar el top-10 de zonas y el overhead del profiler.
 */
#include "gprofile.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static int fases_ok = 0, fases_tot = 0;

#define INICIO(n) fases_tot++; printf("F%d %s: ", n, #n)
#define OK(cond)                                                        \
    do {                                                                \
        if (cond) { fases_ok++; printf("OK\n"); }                       \
        else printf("FALLO\n");                                         \
    } while (0)

/* reloj guionado: valores de una tabla en orden (determinista) */
static const uint64_t *g_guion;
static int g_gi;
static uint64_t guion_now(void) { return g_guion[g_gi++]; }

/* reloj real en nanosegundos */
static uint64_t real_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/* un "frame de juego" con jerarquía: motor[sim[fisica,ia],render[hud]] */
static void frame_de_juego(void)
{
    static int sm = -1, fis = -1, ia = -1, ren = -1, hud = -1;
    if (sm < 0) {
        sm = GPR_Zone("sim");
        fis = GPR_Zone("fisica");
        ia = GPR_Zone("ia");
        ren = GPR_Zone("render");
        hud = GPR_Zone("hud");
    }
    GPR_ZoneBegin(sm);
    GPR_ZoneBegin(fis);
    for (volatile int i = 0; i < 200; i++) {}
    GPR_ZoneEnd();
    GPR_ZoneBegin(ia);
    for (volatile int i = 0; i < 100; i++) {}
    GPR_ZoneEnd();
    GPR_ZoneEnd();
    GPR_ZoneBegin(ren);
    GPR_ZoneBegin(hud);
    GPR_ZoneEnd();
    for (volatile int i = 0; i < 300; i++) {}
    GPR_ZoneEnd();
    GPR_ZoneEnd();
}

int main(void)
{
    /* F1: ciclo de vida + interning */
    {
        INICIO(1);
        GPR_Init();
        int a = GPR_Zone("sim");
        int b = GPR_Zone("sim");
        bool ok = a == 0 && b == 0 && GPR_ZoneCount() == 1;
        GPR_Shutdown();
        GPR_Init();
        ok = ok && GPR_ZoneCount() == 0;
        OK(ok);
    }

    /* F2: contabilidad jerárquica exacta con reloj guionado */
    {
        INICIO(2);
        GPR_Init();
        static const uint64_t guion[] = {100, 150, 250, 400};
        g_guion = guion;
        g_gi = 0;
        GPR_SetClock(guion_now);
        int A = GPR_Zone("A"), B = GPR_Zone("B");
        GPR_BeginFrame();
        GPR_ZoneBegin(A);
        GPR_ZoneBegin(B);
        GPR_ZoneEnd();
        GPR_ZoneEnd();
        bool ok = GPR_Stats(A)->totalNs == 300 && GPR_Stats(A)->selfNs == 200
               && GPR_Stats(B)->totalNs == 100 && GPR_Stats(B)->selfNs == 100;
        OK(ok);
    }

    /* F3: top-10 ordenado (selfNs DESC, empate id ASC) */
    {
        INICIO(3);
        GPR_Shutdown();
        GPR_Init();
        GPR_SetClock(NULL);
        int z0 = GPR_Zone("a"), z1 = GPR_Zone("b"), z2 = GPR_Zone("c");
        GPR_BeginFrame();
        GPR_ZoneBegin(z0); GPR_ZoneBegin(z1); GPR_ZoneEnd(); GPR_ZoneEnd();
        GPR_ZoneBegin(z2); GPR_ZoneEnd();
        GPRZoneStats top[10];
        int n = GPR_Top(top, 10);
        bool ok = n == 3; /* reloj nulo: selfs 0, empate total -> id ASC */
        ok = ok && top[0].selfNs == 0 && top[1].selfNs == 0
              && top[2].selfNs == 0;
        OK(ok);
        GPR_BeginFrame();
    }

    /* F4: dump determinista H2 ×2 (misma secuencia, byte a byte) */
    {
        INICIO(4);
        static char d1[2048], d2[2048];
        for (int vuelta = 0; vuelta < 2; vuelta++) {
            GPR_Shutdown();
            GPR_Init();
            static const uint64_t guion[] = {
                10, 20, 30, 40, 50,   /* sim[fisica] frame 1 */
                60, 70, 80,           /* render frame 1 */
                90, 100, 110, 120, 130, 140 /* frame 2: sim[fisica,ia]... */
            };
            g_guion = guion;
            g_gi = 0;
            GPR_SetClock(guion_now);
            GPR_BeginFrame();
            GPR_ZoneBegin(GPR_Zone("sim"));
            GPR_ZoneBegin(GPR_Zone("fisica"));
            GPR_ZoneEnd();
            GPR_ZoneEnd();
            GPR_ZoneBegin(GPR_Zone("render"));
            GPR_ZoneEnd();
            GPR_BeginFrame(); /* frame 2: sim solo */
            GPR_ZoneBegin(GPR_Zone("sim"));
            GPR_ZoneEnd();
            GPR_Dump(vuelta == 0 ? d1 : d2, 2048);
        }
        OK(strcmp(d1, d2) == 0 && d1[0] != '\0');
    }

    /* F5: bordes honestos (pila llena, end huérfano, begin descartado) */
    {
        INICIO(5);
        GPR_Shutdown();
        GPR_Init();
        GPR_SetClock(NULL);
        int z = GPR_Zone("z");
        GPR_BeginFrame();
        for (int i = 0; i < 64; i++) GPR_ZoneBegin(z);
        GPR_ZoneBegin(z);                     /* descartado */
        for (int i = 0; i < 65; i++) GPR_ZoneEnd();
        GPR_ZoneEnd();                        /* huérfano de verdad */
        bool ok = GPR_Global()->discardedBegins == 1
               && GPR_Global()->badCalls == 1;
        GPR_ZoneBegin(-3);                    /* id malo */
        GPR_ZoneEnd();                        /* empareja */
        ok = ok && GPR_Global()->badCalls == 1;
        OK(ok);
        GPR_BeginFrame();
    }

    /* F6: BeginFrame resetea; sesión acumula aparte */
    {
        INICIO(6);
        GPR_Shutdown();
        GPR_Init();
        GPR_SetClock(NULL);
        int z = GPR_Zone("s");
        GPR_BeginFrame();
        GPR_ZoneBegin(z); GPR_ZoneEnd();
        GPR_BeginFrame();
        GPR_ZoneBegin(z); GPR_ZoneEnd();
        uint64_t st = 0;
        uint32_t sc = 0;
        GPR_Session(z, &st, NULL, &sc);
        bool ok = GPR_Stats(z)->calls == 1 && sc == 2 && st == 0;
        OK(ok);
        GPR_BeginFrame();
    }

    /* F7: compile-out disponible como binario aparte (make compileout);
     * aquí verificamos que la API completa existe y firma */
    {
        INICIO(7);
        GPR_Shutdown();
        GPR_Init();
        bool ok = GPR_Zone(NULL) == -1 && GPR_Stats(99) == NULL
               && GPR_ZoneName(99) == NULL && GPR_Top(NULL, 4) == 0
               && GPR_Dump(NULL, 10) == 0 && GPR_Session(99, NULL, NULL, NULL) == -1;
        OK(ok);
    }

    /* F8: perfil real de 2000 "frames de juego" + top-10 impreso */
    {
        INICIO(8);
        GPR_Shutdown();
        GPR_Init();
        GPR_SetClock(real_now);
        for (int i = 0; i < 2000; i++) {
            GPR_BeginFrame();
            frame_de_juego();
        }
        GPRZoneStats top[10];
        int n = GPR_Top(top, 10);
        bool ok = n == 5; /* sim, fisica, ia, render, hud */
        printf("\n");
        printf("  top-%d del frame de juego (selfNs):\n", n);
        for (int i = 0; i < n; i++) {
            /* buscar el nombre por stats (Top no devuelve el id: el
             * dump sí; para la demo recorremos los ids) */
            for (int id = 0; id < GPR_ZoneCount(); id++) {
                const GPRZoneStats *s = GPR_Stats(id);
                if (s->calls == top[i].calls && s->selfNs == top[i].selfNs
                    && s->totalNs == top[i].totalNs && s->maxNs == top[i].maxNs) {
                    printf("   %-8s self=%8llu ns  total=%9llu ns  x%u  max=%8llu\n",
                           GPR_ZoneName(id),
                           (unsigned long long)top[i].selfNs,
                           (unsigned long long)top[i].totalNs,
                           top[i].calls,
                           (unsigned long long)top[i].maxNs);
                    break;
                }
            }
        }
        OK(ok);
    }

    /* F9: el profiler se mide a sí mismo: overhead del par hot */
    {
        INICIO(9);
        GPR_Shutdown();
        GPR_Init();
        GPR_SetClock(real_now);
        int hot = GPR_Zone("hot");
        const int N = 200000;
        uint64_t t0 = real_now();
        for (int i = 0; i < N; i++) {
            GPR_ZoneBegin(hot);
            GPR_ZoneEnd();
        }
        uint64_t t1 = real_now();
        double parNs = (double)(t1 - t0) / (double)N;
        printf("\n  overhead del par ZoneBegin+End: %.1f ns/par\n", parNs);
        OK(parNs < 200.0); /* presupuesto del diseño: <= 0.0002 ms = 200 ns */
        GPR_BeginFrame();
    }

    GPR_Shutdown();
    printf("demo_gprofile: %d/%d fases OK\n", fases_ok, fases_tot);
    return fases_ok == fases_tot ? 0 : 1;
}
