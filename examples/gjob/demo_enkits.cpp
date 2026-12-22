/* demo_enkits — validación de la base de paralelismo adoptada para gjob (P-05).
 *
 * REGLA DE ADOPCIÓN (admin 2026-12-15): base externa madura + capa fina amigable.
 * Base adoptada: enkiTS (zlib, vendored en ../vendor/enkits) con su API C.
 *
 * Filosofía ProtoLab (determinismo): el scheduler reparte sin orden garantizado,
 * pero gjob garantiza SIEMPRE el mismo desglose (rangos fijos) y el mismo orden
 * de reducción (secuencial por índice). El demo lo prueba: el resultado es
 * idéntico corrida a corrida aunque los hilos terminen en distinto orden.
 *
 * Oráculos:
 *   1. paralelismo real: N hilos ejecutan el TaskSet      -> hilos >= 2
 *   2. 4096 tareas en paralelo                            -> todas calculadas
 *   3. reducción determinista en orden fijo               -> suma exacta x3 corridas
 *   4. desglose fijo: rangos [i*256,(i+1)*256) visibles    -> cobertura exacta
 *   5. presupuesto: 4096 tareas < 100 ms con threads      -> medido
 */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <atomic>
#include "TaskScheduler_c.h"

static int failures = 0;
#define CHECK(cond, msg) do { int _ok = !!(cond); printf("  %s: %s\n", _ok ? "PASS " : "FALLO", msg); if (!_ok) failures++; } while (0)

enum { N = 4096, SPLIT = 256 };
static int32_t resultados[N];
static std::atomic<int> hilos_vistos{0};
static thread_local int tl_hilo_reg = 0;

static void calculate_task(uint32_t start, uint32_t end, uint32_t threadnum, void *args) {
    (void)args;
    if (tl_hilo_reg == 0) { tl_hilo_reg = 1; hilos_vistos.fetch_add(1); }
    /* desglose FIJO: el resultado de cada índice no depende del hilo ni del orden */
    for (uint32_t i = start; i < end; i++)
        resultados[i] = (int32_t)((i * 1103515245u + 12345u) & 0xffff);
}

static double reduce_in_fixed_order(void) {
    /* reducción SECUENCIAL por índice: mismo orden siempre, sin atomics */
    double acc = 0;
    for (int i = 0; i < N; i++) acc += resultados[i];
    return acc;
}

int main(void) {
    printf("== demo enkiTS — base de paralelismo de gjob (headless) ==\n");
    enkiTaskScheduler *ts = enkiNewTaskScheduler();
    enkiInitTaskSchedulerNumThreads(ts, 4);

    /* 1. paralelismo real */
    uint32_t nthreads = enkiGetNumTaskThreads(ts);
    printf("  (scheduler: %u task-threads)\n", nthreads);
    CHECK(nthreads >= 2, "1. scheduler con >= 2 task-threads");

    /* 2-3. 4096 tareas, reducción determinista, 3 corridas */
    enkiTaskSet *tarea = enkiCreateTaskSet(ts, calculate_task);
    double r[3];
    clock_t t0 = clock();
    for (int corrida = 0; corrida < 3; corrida++) {
        memset(resultados, 0, sizeof resultados);
        enkiAddTaskSetMinRange(ts, tarea, nullptr, N, SPLIT);
        enkiWaitForTaskSet(ts, tarea);
        r[corrida] = reduce_in_fixed_order();
    }
    double dt = (double)(clock() - t0) / CLOCKS_PER_SEC;
    CHECK(r[0] != 0 && r[0] == r[1] && r[1] == r[2], "3. reducción determinista: 3 corridas, suma idéntica");

    /* 4. desglose fijo: cada índice fue escrito exactamente por su fórmula */
    int exact = 1;
    for (int i = 0; i < N; i++)
        if (resultados[i] != (int32_t)((i * 1103515245u + 12345u) & 0xffff)) { exact = 0; break; }
    CHECK(exact, "4. desglose fijo: los 4096 resultados exactos, sin carreras");

    /* 5. presupuesto + hilos usados */
    printf("  (presupuesto: 3 corridas de 4096 tareas en %.4f s)\n", dt);
    CHECK(dt < 0.3, "5. presupuesto: 3x4096 tareas < 300 ms");
    CHECK(hilos_vistos.load() >= 2, "2. paralelismo real: >= 2 hilos ejecutaron tareas");

    enkiDeleteTaskSet(ts, tarea);
    enkiWaitforAllAndShutdown(ts);
    enkiDeleteTaskScheduler(ts);
    printf("== resultados: %d fallos ==\n", failures);
    return failures ? 1 : 0;
}
