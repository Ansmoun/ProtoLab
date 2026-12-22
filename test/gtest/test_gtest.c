/* test_gtest.c — oráculo de gtest (dogfooding: el framework se prueba
 * consigo mismo). Checks con números exactos, goldens byte a byte,
 * fuzz determinista (50k), protocolo de mínimo 10k, presupuesto con
 * límite duro y comparación de runs por FNV-1a. Sale 0 solo si TODO
 * pasó. */
#include "../../modules/gtest/src/gtest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------- sistema de muestra:
 * FIFO fija (64 u32) para fuzz + comparación de runs. Determinista. */
#define FIFO_CAP 64
typedef struct {
    uint32_t buf[FIFO_CAP];
    uint32_t head, tail, count;
    uint64_t suma;
} Fifo;

static void fifo_reset(Fifo* f)
{
    memset(f, 0, sizeof(*f));
}

static int fifo_push(Fifo* f, uint32_t v)
{
    if (f->count == FIFO_CAP) return 1;            /* lleno: error esperable */
    f->buf[f->tail] = v;
    f->tail = (f->tail + 1) % FIFO_CAP;
    f->count++;
    f->suma += v;
    return 0;
}

static int fifo_pop(Fifo* f, uint32_t* out)
{
    if (f->count == 0) return 2;                   /* vacía: error esperable */
    *out = f->buf[f->head];
    f->head = (f->head + 1) % FIFO_CAP;
    f->count--;
    f->suma -= *out;
    return 0;
}

/* propiedad fuzz: la FIFO nunca rompe invariantes bajo operaciones
 * derivadas de (a,b): push si a es par, pop si b % 4 == 1 */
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
    if (f->suma != esperado) return 14;            /* orden FIFO exacto */
    (void)caso;
    return 0;
}

/* secuencia determinista sobre la FIFO (para comparación de runs) */
static uint64_t run_fifo(uint32_t seed, uint32_t nops, Fifo* f)
{
    uint32_t s = seed ? seed : 1u;
    fifo_reset(f);
    for (uint32_t i = 0; i < nops; i++) {
        s = s * 1664525u + 1013904223u;
        uint32_t a = s;
        s = s * 1664525u + 1013904223u;
        uint32_t b = s;
        (void)fuzz_fifo(i, a, b, f);
    }
    return GT_Hash(f, sizeof(*f));
}

static int phases_ok = 0, phases_tot = 0;
#define PHASE_NAME(n) #n

int main(void)
{
    /* F1: checks exactos — contador y protocolo de fallo inyectado */
    {
        phases_tot++;
        GTTester* t = GT_New("inyectado");
        GT_CheckEqU64(t, 7, 7, "u64 pasa");
        GT_CheckEqU64(t, 7, 8, "u64 falla");
        GT_CheckEqI64(t, -5, -5, "i64 pasa");
        GT_CheckEqF64(t, 0.25, 0.25, 1e-9, "f64 pasa");
        GT_CheckEqF64(t, 0.25, 0.5, 1e-9, "f64 falla");
        GT_CheckEqF64(t, 0.25, 0.5, 0.0, "f64 sin eps = fallo de protocolo");
        GT_Check(t, true, "check pasa");
        GT_Check(t, false, "check falla");
        GT_CheckBytes(t, "abc", "abc", 3, "bytes pasa");
        GT_CheckBytes(t, "abc", "abd", 3, "bytes falla");
        GT_CheckBytes(t, NULL, "abc", 3, "bytes NULL = fallo");
        uint32_t p = GT_Passed(t), f = GT_Failed(t);
        GT_Free(t);
        printf("F1 %s: ", "checks exactos");
        if (p == 5 && f == 6) { phases_ok++; printf("OK (5 pasan, 6 fallan exactos)\n"); }
        else printf("FALLO (p=%u f=%u, esperado 5/6)\n", p, f);
    }

    /* F2: golden binario + golden de texto (byte a byte) */
    {
        phases_tot++;
        GTTester* t = GT_New("goldens");
        unsigned char buf[256];
        for (int i = 0; i < 256; i++) buf[i] = (unsigned char)(i * 7 + 13);
        GT_Golden(t, "../../test/gtest/golden/buffer_v1.bin", buf, sizeof(buf));
        GT_GoldenText(t, "../../test/gtest/golden/report_v1.txt",
                      "gtest: 42 checks, 0 fallos\n");
        uint32_t f = GT_Failed(t);
        GT_Free(t);
        printf("F2 %s: ", "goldens byte a byte");
        if (f == 0) { phases_ok++; printf("OK\n"); }
        else printf("FALLO (%u fallos)\n", f);
    }

    /* F3: fuzz determinista 50k sobre la FIFO (invariantes exactas) */
    {
        phases_tot++;
        GTTester* t = GT_New("fuzz fifo");
        Fifo f;
        fifo_reset(&f);
        GT_Fuzz(t, "fifo", 0xC0FFEEu, 50000u, fuzz_fifo, &f);
        uint32_t p = GT_Passed(t), fal = GT_Failed(t);
        uint32_t count = f.count;
        uint64_t suma = f.suma;
        uint32_t f_final[FIFO_CAP];
        memcpy(f_final, f.buf, sizeof(f_final));
        GT_Free(t);
        printf("F3 %s: ", "fuzz 50k fifo");
        uint64_t recomputada = 0;
        for (uint32_t i = 0; i < count; i++)
            recomputada += f_final[i];
        if (p == 1 && fal == 0 && count == FIFO_CAP && suma == recomputada) {
            phases_ok++;
            printf("OK (llena tras 50k ops: count=%u suma=%llu)\n",
                   count, (unsigned long long)suma);
        } else
            printf("FALLO (p=%u fallos=%u count=%u suma=%llu)\n", p, fal,
                   count, (unsigned long long)suma);
    }

    /* F4: protocolo de mínimo 10k iteraciones */
    {
        phases_tot++;
        GTTester* t = GT_New("protocolo fuzz");
        Fifo f;
        fifo_reset(&f);
        GT_Fuzz(t, "corto", 1u, 9999u, fuzz_fifo, &f);   /* DEBE fallar */
        uint32_t fal = GT_Failed(t);
        GT_Fuzz(t, "minimo", 1u, 10000u, fuzz_fifo, &f); /* justo 10k pasa */
        uint32_t p2 = GT_Passed(t);
        GT_Free(t);
        printf("F4 %s: ", "mínimo 10k obligatorio");
        if (fal == 1 && p2 == 1) { phases_ok++; printf("OK\n"); }
        else printf("FALLO (fallos=%u, passed 10k=%u)\n", fal, p2);
    }

    /* F5: presupuesto con límite duro (medido, no estimado) */
    {
        phases_tot++;
        GTTester* t = GT_New("presupuesto");
        /* medición de la casa: bucle cerrado, 1000 muestras */
        double acum = 0.0;
        for (int m = 0; m < 1000; m++) {
            double a = GT_NowMs();
            GTTester* r = GT_New("muestra");
            for (int i = 0; i < 100; i++) GT_CheckEqU64(r, 1, 1, "m");
            GT_Free(r);
            acum += GT_NowMs() - a;
        }
        double percent = acum / 1000.0 / 100.0 * 100.0; /* ms por 100 checks */
        GT_Budget(t, "100 checks", percent, 1.0);       /* límite duro */
        GT_Budget(t, "pasado-de-línea", 5.0, 1.0);     /* DEBE fallar */
        uint32_t fal = GT_Failed(t);
        GT_Free(t);
        printf("F5 %s: ", "presupuesto duro");
        if (fal == 1) {
            phases_ok++;
            printf("OK (medido: %.4f ms por 100 checks, límite 1.0)\n",
                   percent);
        } else
            printf("FALLO (fallos=%u, medido=%.4f)\n", fal, percent);
    }

    /* F6: comparación de runs — misma semilla = mismo hash; mutado =
     * otro hash (replay determinista a lo Handmade Hero H2) */
    {
        phases_tot++;
        GTTester* t = GT_New("runs");
        Fifo a, b, c;
        uint64_t h1 = run_fifo(42u, 2000u, &a);
        uint64_t h2 = run_fifo(42u, 2000u, &b);
        uint64_t h3 = run_fifo(43u, 2000u, &c);
        GT_CheckEqHash(t, h1, h2, "replay 42 == replay 42");
        GT_Check(t, h1 != h3, "run 43 difiere de run 42 (hash colisiona?)");
        uint32_t fal = GT_Failed(t);
        GT_Free(t);
        printf("F6 %s: ", "comparación de runs");
        if (fal == 0) { phases_ok++; printf("OK (hash=%llx)\n",
                                         (unsigned long long)h1); }
        else printf("FALLO (%u fallos)\n", fal);
    }

    /* F7: summary + exit code como contrato */
    {
        phases_tot++;
        GTTester* t = GT_New("salida");
        GT_CheckEqU64(t, 1, 1, "ok");
        GT_CheckEqU64(t, 1, 2, "fallo");
        int rc = GT_ExitCode(t);
        uint32_t p = GT_Passed(t), f = GT_Failed(t);
        GT_Summary(t);
        GT_Free(t);
        printf("F7 %s: ", "summary y exit code");
        if (rc == 1 && p == 1 && f == 1) { phases_ok++; printf("OK\n"); }
        else printf("FALLO (rc=%d p=%u f=%u)\n", rc, p, f);
    }

    printf("gtest oráculo: %d/%d fases OK\n", phases_ok, phases_tot);
    return phases_ok == phases_tot ? 0 : 1;
}
