/* gmem — oráculo del módulo. Sin ventana, sin dependencias.
 *
 * Cubre: init inválido, alineaciones, bump con highwater, reset que
 * conserva el highwater, OOM visible por presupuesto, pool con freelist
 * (agotamiento y recuperación), rechazo de punteros ajenos, y el GOLDEN
 * ESPEJO: traza byte a byte de offsets y stats de un script
 * determinista contra ../../test/gmem/golden/gmem_trace.golden.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "gmem.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

/* ---------------- traza para el golden --------------------------------- */

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];

static void trace_add(const char* fmt, ...) {
    char line[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(g_trace);
    if (n + strlen(line) + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        strcpy(g_trace + n, line);
    }
}

static void reset_trace(void) { g_trace[0] = '\0'; }

/* Escenario A: arena de frame — offsets, highwater, reset, OOM. */
static void escenario_arena(void) {
    static unsigned char buf[256];
    GMemArena a;
    trace_add("init %d", (int)GMEM_ArenaInit(&a, buf, sizeof buf));

    void* p1 = GMEM_ArenaAlloc(&a, 10, 1);
    void* p2 = GMEM_ArenaAlloc(&a, 10, 16);
    trace_add("off1 %td", p1 ? (ptrdiff_t)((unsigned char*)p1 - buf) : -1);
    trace_add("off2 %td", p2 ? (ptrdiff_t)((unsigned char*)p2 - buf) : -1);

    void* grande = GMEM_ArenaAlloc(&a, 1024, 1); /* OOM visible */
    trace_add("grande %d ooms=%llu", grande != NULL,
              (unsigned long long)a.stats.ooms);

    void* p3 = GMEM_ArenaAlloc(&a, 5, 64);
    trace_add("off3 %td used=%zu peak=%zu",
              p3 ? (ptrdiff_t)((unsigned char*)p3 - buf) : -1,
              a.stats.bytes_used, a.stats.peak);

    GMEM_ArenaReset(&a); /* el highwater se conserva */
    trace_add("reset used=%zu peak=%zu", a.stats.bytes_used, a.stats.peak);

    void* p4 = GMEM_ArenaAlloc(&a, 8, 8);
    trace_add("off4 %td", p4 ? (ptrdiff_t)((unsigned char*)p4 - buf) : -1);
}

/* Escenario D: marcas de arena (v0.2) — sub-frames sin tocar highwater.
 * Sin trace_add: el golden espejo queda intacto (M1-2). */
static void escenario_marcas(void) {
    static unsigned char buf[256];
    GMemArena a;
    CHECK(GMEM_ArenaInit(&a, buf, sizeof buf) == GMEM_OK);

    void* fijo = GMEM_ArenaAlloc(&a, 16, 1);
    CHECK(fijo != NULL);
    GMemMark m0 = GMEM_ArenaMark(&a);
    CHECK(m0.off > 0);

    void* sub1 = GMEM_ArenaAlloc(&a, 32, 8);
    CHECK(sub1 != NULL);
    GMemMark m1 = GMEM_ArenaMark(&a);
    size_t used1 = a.stats.bytes_used;
    void* sub2 = GMEM_ArenaAlloc(&a, 40, 1);
    CHECK(sub2 != NULL && a.stats.bytes_used > used1);
    size_t peak_antes = a.stats.peak;

    GMEM_ArenaRollback(&a, m1);            /* deshace el sub-frame interno */
    CHECK(a.off == m1.off);
    CHECK(a.stats.bytes_used == used1);
    CHECK(a.stats.peak == peak_antes);     /* highwater intacto */
    CHECK(GMEM_ArenaAlloc(&a, 40, 1) != NULL);  /* el espacio vuelve a caber */

    GMEM_ArenaRollback(&a, m0);
    CHECK(a.stats.bytes_used == m0.off);

    GMEM_ArenaRollback(&a, (GMemMark){ 999 });  /* marca futura: ignorada */
    CHECK(a.stats.bytes_used == m0.off);

    GMEM_ArenaReset(&a);
    GMemMark vieja = m0;                   /* marca anterior al Reset */
    GMEM_ArenaRollback(&a, vieja);         /* off(0) >= 0... off==m0.off? no: */
    CHECK(a.off == 0);                     /* rollback a 0 == no-op seguro */
    (void)GMEM_ArenaAlloc(&a, 8, 1);
    GMEM_ArenaRollback(&a, vieja);         /* vieja.off > a.off tras alloc */
    CHECK(a.off != 0);                     /* NO retrocede a marca invalida */
}

/* Escenario B: pool — freelist, agotamiento, recuperación, ajenos. */
static void escenario_pool(void) {
    static unsigned char buf[128];
    GMemPool p;
    trace_add("pinit %d", (int)GMEM_PoolInit(&p, buf, sizeof buf, 10, 8));

    void* b[12];
    int servidos = 0;
    for (int i = 0; i < 12; i++) {
        b[i] = GMEM_PoolAlloc(&p);
        if (b[i]) {
            trace_add("blk %d off %td", i,
                      (ptrdiff_t)((unsigned char*)b[i] - buf));
            servidos++;
        } else {
            trace_add("blk %d OOM", i);
        }
    }
    trace_add("servidos %d used=%zu", servidos, p.stats.bytes_used);

    int dev = GMEM_PoolFree(&p, b[2]) + GMEM_PoolFree(&p, b[0]);
    trace_add("frees %d used=%zu", dev, p.stats.bytes_used);

    int ajeno = GMEM_PoolFree(&p, buf + sizeof buf - 3);
    trace_add("ajeno %d", ajeno);

    void* r1 = GMEM_PoolAlloc(&p);
    void* r2 = GMEM_PoolAlloc(&p);
    trace_add("reoff %td %td peak=%zu",
              r1 ? (ptrdiff_t)((unsigned char*)r1 - buf) : -1,
              r2 ? (ptrdiff_t)((unsigned char*)r2 - buf) : -1,
              p.stats.peak);
}

/* ---------------- oráculo ------------------------------------------------ */

static void test_argumentos(void) {
    static unsigned char buf[64];
    GMemArena a;
    GMemPool p;
    CHECK(GMEM_ArenaInit(NULL, buf, sizeof buf) == GMEM_ERR_ARG);
    CHECK(GMEM_ArenaInit(&a, NULL, sizeof buf) == GMEM_ERR_ARG);
    CHECK(GMEM_ArenaInit(&a, buf, 0) == GMEM_ERR_ARG);
    CHECK(GMEM_ArenaAlloc(&a, 8, 3) == NULL);      /* no potencia de 2 */
    CHECK(GMEM_ArenaAlloc(&a, 8, 128) == NULL);    /* > cacheline */
    CHECK(GMEM_PoolInit(&p, buf, sizeof buf, 0, 8) == GMEM_ERR_ARG);
    CHECK(GMEM_PoolInit(&p, buf, 4, 100, 8) == GMEM_ERR_ARG);
    CHECK(GMEM_PoolInit(&p, buf, sizeof buf, 10, 0) == GMEM_ERR_ALIGN);
}

static void test_presupuesto_arena(void) {
    static unsigned char buf[32];
    GMemArena a;
    GMEM_ArenaInit(&a, buf, sizeof buf);
    CHECK(GMEM_ArenaAlloc(&a, 16, 8) != NULL);
    CHECK(GMEM_ArenaAlloc(&a, 16, 8) != NULL);
    CHECK(GMEM_ArenaAlloc(&a, 1, 1) == NULL); /* justo agotado */
    CHECK(a.stats.ooms == 1);
    CHECK(GMEM_ArenaAlloc(&a, 0, 1) == NULL); /* tamaño 0: inválido */
}

static void test_pool_recuperacion(void) {
    static unsigned char buf[96];
    GMemPool p;
    CHECK(GMEM_PoolInit(&p, buf, sizeof buf, 16, 8) == GMEM_OK);
    void* x = GMEM_PoolAlloc(&p);
    void* y = GMEM_PoolAlloc(&p);
    void* z = GMEM_PoolAlloc(&p);
    void* w = GMEM_PoolAlloc(&p);
    void* sin_mas = GMEM_PoolAlloc(&p); /* 4 bloques de 16 en 96: 6? no:
                                           96/16=6 bloques; aún hay */
    CHECK(x && y && z && w && sin_mas);
    CHECK(GMEM_PoolFree(&p, y));
    CHECK(GMEM_PoolAlloc(&p) == y);     /* LIFO de la freelist */
    CHECK(!GMEM_PoolFree(&p, (char*)buf + 1)); /* mal alineado */
}

int main(void) {
    test_argumentos();
    test_presupuesto_arena();
    test_pool_recuperacion();

    /* GOLDEN ESPEJO: regenerar con -DGMEM_GEN_GOLDEN si el contrato
     * cambia de forma deliberada; el diff manual ES la revisión. */
    reset_trace();
    escenario_arena();
    escenario_marcas();
    escenario_pool();

#ifdef GMEM_GEN_GOLDEN
    FILE* out = fopen("../../test/gmem/golden/gmem_trace.golden", "w");
    if (!out) {
        printf("FAIL golden: no se puede escribir el golden\n");
        return 1;
    }
    fputs(g_trace, out);
    fclose(out);
    printf("golden regenerado\n");
    return 0;
#else

    FILE* f = fopen("../../test/gmem/golden/gmem_trace.golden", "r");
    if (!f) {
        printf("FAIL golden: no existe ../../test/gmem/golden/gmem_trace.golden\n");
        g_fail++;
    } else {
        char golden[TRACE_MAX];
        size_t n = fread(golden, 1, sizeof golden - 1, f);
        golden[n] = '\0';
        fclose(f);
        if (strcmp(golden, g_trace) != 0) {
            printf("FAIL golden espejo: la traza difiere\n");
            printf("--- esperado ---\n%s\n--- obtenido ---\n%s\n",
                   golden, g_trace);
            g_fail++;
        } else {
            g_pass++;
        }
    }

    printf("gmem oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
#endif /* GMEM_GEN_GOLDEN */
}
