#define _POSIX_C_SOURCE 199309L
/* gtest_core.c — implementación del framework de verificación de la casa.
 * Sin malloc en checks, sin exit(), cero reloj en la lógica de
 * verificación (GT_NowMs solo alimenta números que se comparan). */
#include "gtest.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

struct GTTester {
    char     nombre[64];
    uint32_t passed;
    uint32_t failed;
    uint32_t grupos;
};

/* ------------------------------------------------------------------ vida */

GTTester* GT_New(const char* nombre)
{
    GTTester* t = (GTTester*)calloc(1, sizeof(GTTester));
    if (!t) return NULL;
    snprintf(t->nombre, sizeof(t->nombre), "%s",
             nombre ? nombre : "sin-nombre");
    return t;
}

void GT_Free(GTTester* t)
{
    free(t);
}

/* ---------------------------------------------------------------- internos */

static void falla(GTTester* t, const char* fmt, ...)
{
    va_list ap;
    if (!t) return;
    t->failed++;
    fputs("FALLO: ", stdout);
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
}

static void pasa(GTTester* t)
{
    if (t) t->passed++;
}

/* ----------------------------------------------------------------- checks */

void GT_Check(GTTester* t, bool cond, const char* fmt, ...)
{
    char buf[256];
    va_list ap;
    if (!t) return;
    if (cond) { pasa(t); return; }
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt ? fmt : "(sin descripcion)", ap);
    va_end(ap);
    falla(t, "%s", buf);
}

void GT_CheckEqU64(GTTester* t, uint64_t got, uint64_t want, const char* que)
{
    if (!t) return;
    if (got == want) { pasa(t); return; }
    falla(t, "%s: got=%llu want=%llu", que ? que : "?",
          (unsigned long long)got, (unsigned long long)want);
}

void GT_CheckEqI64(GTTester* t, int64_t got, int64_t want, const char* que)
{
    if (!t) return;
    if (got == want) { pasa(t); return; }
    falla(t, "%s: got=%lld want=%lld", que ? que : "?",
          (long long)got, (long long)want);
}

void GT_CheckEqF64(GTTester* t, double got, double want, double eps,
                   const char* que)
{
    if (!t) return;
    if (!(eps > 0.0)) {
        falla(t, "%s: eps debe ser > 0 (near sin eps explícito prohibido)",
              que ? que : "?");
        return;
    }
    if (got >= want - eps && got <= want + eps) { pasa(t); return; }
    falla(t, "%s: got=%.17g want=%.17g (eps=%g)", que ? que : "?",
          got, want, eps);
}

void GT_CheckBytes(GTTester* t, const void* got, const void* want,
                   size_t n, const char* que)
{
    if (!t) return;
    if (!got || !want) {
        falla(t, "%s: puntero NULL (%s%s%s)", que ? que : "?",
              got ? "" : "got",
              (!got && !want) ? " y " : (got ? "want" : ""),
              want ? "" : "want");
        return;
    }
    if (memcmp(got, want, n) == 0) { pasa(t); return; }
    for (size_t i = 0; i < n; i++) {
        if (((const unsigned char*)got)[i]
            != ((const unsigned char*)want)[i]) {
            falla(t, "%s: difieren en offset %zu de %zu (got=%02x want=%02x)",
                  que ? que : "?", i, n,
                  ((const unsigned char*)got)[i],
                  ((const unsigned char*)want)[i]);
            return;
        }
    }
    falla(t, "%s: difieren (n=%zu)", que ? que : "?", n);
}

/* ---------------------------------------------------------------- golden */

static bool golden_update(void)
{
    const char* e = getenv("GT_UPDATE_GOLDEN");
    return e && e[0] && strcmp(e, "0") != 0;
}

static void golden_comun(GTTester* t, const char* ruta, const void* datos,
                         size_t n)
{
    if (!t) return;
    t->grupos++;
    if (!ruta || !datos) {
        falla(t, "golden: ruta o datos NULL");
        return;
    }
    if (golden_update()) {
        FILE* f = fopen(ruta, "wb");
        if (!f) { falla(t, "golden: no se pudo escribir %s", ruta); return; }
        if (fwrite(datos, 1, n, f) != n) {
            fclose(f);
            falla(t, "golden: escritura incompleta en %s", ruta);
            return;
        }
        fclose(f);
        pasa(t);
        return;
    }
    FILE* f = fopen(ruta, "rb");
    if (!f) {
        falla(t, "golden: %s no existe (regenéralo con GT_UPDATE_GOLDEN=1)",
              ruta);
        return;
    }
    unsigned char buf[4096];
    size_t leido = 0;
    int dif = 0;
    size_t off = 0, want_len = n;
    while (!dif && leido < n) {
        size_t k = fread(buf, 1, sizeof(buf), f);
        if (k == 0) { dif = 1; want_len = leido; off = leido; break; }
        size_t cmp = k < (n - leido) ? k : (n - leido);
        for (size_t i = 0; i < cmp; i++) {
            if (buf[i] != ((const unsigned char*)datos)[leido + i]) {
                dif = 1;
                off = leido + i;
                break;
            }
        }
        leido += cmp;
    }
    if (!dif) {
        if (fread(buf, 1, 1, f) == 1) {
            dif = 1;                 /* el golden tiene datos de más */
            off = n;
        }
    }
    fclose(f);
    if (dif) {
        falla(t, "golden %s: difiere en offset %zu (golden con %zu bytes,"
                " esperados %zu; regenéralo con GT_UPDATE_GOLDEN=1 si el"
                " cambio es intencional)", ruta, off, want_len, n);
        return;
    }
    pasa(t);
}

void GT_Golden(GTTester* t, const char* ruta, const void* datos, size_t n)
{
    golden_comun(t, ruta, datos, n);
}

void GT_GoldenText(GTTester* t, const char* ruta, const char* texto)
{
    golden_comun(t, ruta, texto, texto ? strlen(texto) : 0);
}

/* ------------------------------------------------------------------ fuzz */

static uint32_t lcg_next(uint32_t* s)
{
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

void GT_Fuzz(GTTester* t, const char* nombre, uint32_t semilla,
             uint32_t iteraciones, GTFuzzFn fn, void* ud)
{
    if (!t) return;
    t->grupos++;
    if (!fn) { falla(t, "fuzz %s: fn NULL", nombre ? nombre : "?"); return; }
    if (iteraciones < 10000u) {
        falla(t, "fuzz %s: %u iteraciones < 10000 (mínimo de la casa)",
              nombre ? nombre : "?", iteraciones);
        return;
    }
    uint32_t s = semilla ? semilla : 1u;
    uint32_t fallos = 0;
    for (uint32_t i = 0; i < iteraciones; i++) {
        uint32_t a = lcg_next(&s);
        uint32_t b = lcg_next(&s);
        int rc = fn(i, a, b, ud);
        if (rc != 0) {
            fallos++;
            if (fallos <= 8)
                falla(t, "fuzz %s[%u] (a=%u b=%u) -> código %d",
                      nombre ? nombre : "?", i, a, b, rc);
        }
    }
    if (fallos) {
        falla(t, "fuzz %s: %u/%u casos fallaron", nombre ? nombre : "?",
              fallos, iteraciones);
        return;
    }
    pasa(t);
}

/* ------------------------------------------------------------- presupuesto */

double GT_NowMs(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1.0e6;
}

void GT_Budget(GTTester* t, const char* nombre, double medido_ms,
               double limite_ms)
{
    if (!t) return;
    t->grupos++;
    if (!(limite_ms > 0.0)) {
        falla(t, "budget %s: límite inválido (%g)", nombre ? nombre : "?",
              limite_ms);
        return;
    }
    if (medido_ms > limite_ms) {
        falla(t, "budget %s: %.4f ms > límite %.4f ms (regresión de"
                " rendimiento)", nombre ? nombre : "?", medido_ms,
              limite_ms);
        return;
    }
    pasa(t);
}

/* -------------------------------------------------------- comparación runs */

uint64_t GT_Hash(const void* datos, size_t n)
{
    const unsigned char* p = (const unsigned char*)datos;
    uint64_t h = 1469598103934665603ull;   /* FNV-1a 64 basis */
    for (size_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

void GT_CheckEqHash(GTTester* t, uint64_t h1, uint64_t h2, const char* que)
{
    GT_CheckEqU64(t, h1, h2, que);
}

/* ---------------------------------------------------------------- reporte */

uint32_t GT_Passed(const GTTester* t) { return t ? t->passed : 0; }
uint32_t GT_Failed(const GTTester* t)  { return t ? t->failed : 0; }

void GT_Summary(const GTTester* t)
{
    if (!t) return;
    printf("%s: %u checks, %u fallos\n", t->nombre, t->passed, t->failed);
}

int GT_ExitCode(const GTTester* t)
{
    return (t && t->failed > 0) ? 1 : 0;
}
