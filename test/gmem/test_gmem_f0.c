/* test_gmem_f0 — oráculo del tracking por sistema (gtest, casa).
 *
 * Etiquetas: id estable, interning (repetido = mismo id), tabla llena,
 * nombre largo/NULL. AllocT actualiza stats global Y etiqueta. Reset
 * zero bytes por etiqueta y conserva peak/allocs. Rollback NO descuenta
 * etiquetas (semántica SERVIDO, documentada en docs/DESIGN.md).
 * Presupuesto: overhead AllocT vs Alloc ≤ 5 ns.
 */
#include <string.h>
#include <stdio.h>

#include "gtest.h"
#include "gmem.h"

static int phase_arena(GTTester* t) {
    static unsigned char buf[4096];
    GMemArena a;
    GMEM_ArenaInit(&a, buf, sizeof buf);

    /* registro: id estable + interning */
    int fis = GMEM_ArenaTag(&a, "fisica");
    int ren = GMEM_ArenaTag(&a, "render");
    GT_Check(t, fis == 0 && ren == 1, "ids en orden de registro");
    GT_CheckEqI64(t, GMEM_ArenaTag(&a, "fisica"), fis,
                  "nombre repetido = mismo id (interning)");

    /* rechazos */
    GT_CheckEqI64(t, GMEM_ArenaTag(&a, NULL), GMEM_ERR_ARG, "NULL = error");
    char long_name[GMEM_TAG_NAME + 2];
    memset(long_name, 'x', sizeof long_name - 1);
    long_name[sizeof long_name - 1] = 0;
    GT_CheckEqI64(t, GMEM_ArenaTag(&a, long_name), GMEM_ERR_ARG,
                  "nombre >= 16 = error");

    /* llenar la tabla con nombres ÚNICOS y verificar el rechazo */
    char name[16];
    int last = -1;
    for (int i = a.n_tags; i < GMEM_TAGS_MAX; i++) {
        snprintf(name, sizeof name, "t%d", i);
        last = GMEM_ArenaTag(&a, name);
        GT_CheckEqI64(t, last, i, "registro secuencial hasta llenar");
    }
    GT_CheckEqI64(t, GMEM_ArenaTag(&a, "otra"), GMEM_ERR_ARG,
                  "tabla llena = error");
    GT_CheckEqI64(t, GMEM_ArenaTag(&a, "fisica"), fis,
                  "duplicado tras llenar = mismo id");

    /* alloc con tag: global Y etiqueta */
    GMemArena a2;
    static unsigned char buf2[4096];
    GMEM_ArenaInit(&a2, buf2, sizeof buf2);
    int f2 = GMEM_ArenaTag(&a2, "fisica");
    int r2 = GMEM_ArenaTag(&a2, "render");
    GT_Check(t, GMEM_ArenaAllocT(&a2, 100, 8, f2) != NULL, "AllocT fisica OK");
    GT_Check(t, GMEM_ArenaAllocT(&a2, 64, 16, r2) != NULL, "AllocT render OK");
    GT_Check(t, GMEM_ArenaAllocT(&a2, 32, 8, f2) != NULL, "AllocT fisica 2 OK");
    const GMemTagStats* sf = GMEM_ArenaTagStats(&a2, f2);
    const GMemTagStats* sr = GMEM_ArenaTagStats(&a2, r2);
    GT_Check(t, sf && sf->allocs == 2 && sf->bytes == 132,
             "fisica: 2 allocs, 132 bytes");
    GT_Check(t, sr && sr->allocs == 1 && sr->bytes == 64,
             "render: 1 alloc, 64 bytes");
    GT_CheckEqU64(t, a2.stats.allocs, 3, "global cuenta todo");
    GT_Check(t, GMEM_ArenaTagStats(&a2, 99) == NULL &&
                GMEM_ArenaTagStats(&a2, -1) == NULL,
             "tag invalido = NULL");

    /* rollback NO descuenta etiquetas (SERVIDO), el global sí es vivo */
    GMemMark mk = GMEM_ArenaMark(&a2);
    GT_Check(t, GMEM_ArenaAllocT(&a2, 50, 8, f2) != NULL, "alloc pre-rollback");
    size_t global_before = a2.stats.bytes_used;
    GMEM_ArenaRollback(&a2, mk);
    GT_Check(t, a2.stats.bytes_used < global_before,
             "rollback descuenta el global");
    GT_CheckEqU64(t, GMEM_ArenaTagStats(&a2, f2)->bytes, 132 + 50,
                  "etiquetas SERVIDO: rollback no descuenta");

    /* reset: bytes por etiqueta a 0, peak y allocs conservados */
    GT_Check(t, sr->peak == 64, "render peak = 64");
    GMEM_ArenaReset(&a2);
    GT_CheckEqU64(t, GMEM_ArenaTagStats(&a2, f2)->bytes, 0,
                  "reset: bytes de etiqueta a 0");
    GT_CheckEqU64(t, GMEM_ArenaTagStats(&a2, f2)->allocs, 3,
                  "reset: allocs conservados");
    GT_CheckEqU64(t, GMEM_ArenaTagStats(&a2, r2)->peak, 64,
                  "reset: peak conservado");
    return 0;
}

static int phase_pool(GTTester* t) {
    static unsigned char buf[64 * 48];
    GMemPool p;
    GT_CheckEqI64(t, GMEM_PoolInit(&p, buf, sizeof buf, 48, 16), GMEM_OK,
                  "PoolInit OK");
    int fis = GMEM_PoolTag(&p, "proyectiles");
    int ren = GMEM_PoolTag(&p, "particulas");
    GT_Check(t, fis == 0 && ren == 1, "ids de pool en orden");
    GT_CheckEqI64(t, GMEM_PoolTag(&p, "proyectiles"), fis, "interning en pool");

    void* b1 = GMEM_PoolAllocT(&p, fis);
    void* b2 = GMEM_PoolAllocT(&p, fis);
    void* b3 = GMEM_PoolAllocT(&p, ren);
    GT_Check(t, b1 && b2 && b3, "PoolAllocT OK x3");
    GT_CheckEqU64(t, GMEM_PoolTagStats(&p, fis)->allocs, 2, "pool fisica 2");
    GT_CheckEqU64(t, GMEM_PoolTagStats(&p, ren)->bytes, p.block,
                  "pool render = 1 bloque");
    GT_CheckEqU64(t, GMEM_PoolTagStats(&p, fis)->bytes, 2 * p.block,
                  "pool fisica = 2 bloques");

    GT_Check(t, GMEM_PoolFree(&p, b2), "free OK");
    GT_CheckEqU64(t, GMEM_PoolTagStats(&p, fis)->bytes, 2 * p.block,
                  "free no descuenta etiqueta (SERVIDO)");
    GT_CheckEqU64(t, p.stats.bytes_used, 2 * p.block, "global sí es vivo");
    GT_Check(t, GMEM_PoolTagStats(&p, 7) == NULL, "tag invalido = NULL");
    GT_CheckEqI64(t, GMEM_PoolTag(&p, NULL), GMEM_ERR_ARG, "NULL = error");
    return 0;
}

static GMemArena g_bench_a;
static int g_bench_tag;

static int phase_budget(GTTester* t) {
    static unsigned char buf[1 << 16];
    GMEM_ArenaInit(&g_bench_a, buf, sizeof buf);
    g_bench_tag = GMEM_ArenaTag(&g_bench_a, "bench");

    /* Alloc sin tag */
    GMemArena a0;
    static unsigned char buf0[1 << 16];
    GMEM_ArenaInit(&a0, buf0, sizeof buf0);
    double t0 = GT_NowMs();
    for (int i = 0; i < 100000; i++) {
        void* p = GMEM_ArenaAlloc(&a0, 64, 8);
        if (!p) GMEM_ArenaReset(&a0);
    }
    double without_tag_ms = (GT_NowMs() - t0) / 100000.0;

    /* AllocT con tag */
    double t1 = GT_NowMs();
    for (int i = 0; i < 100000; i++) {
        void* p = GMEM_ArenaAllocT(&g_bench_a, 64, 8, g_bench_tag);
        if (!p) GMEM_ArenaReset(&g_bench_a);
    }
    double with_tag_ms = (GT_NowMs() - t1) / 100000.0;

    /* presupuesto: 5 ns = 0.005 ms por alloc */
    GT_Budget(t, "overhead AllocT vs Alloc", with_tag_ms - without_tag_ms, 0.005);
    return 0;
}

int main(void) {
    GTTester* t = GT_New("gmem-f0");
    phase_arena(t);
    phase_pool(t);
    phase_budget(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
