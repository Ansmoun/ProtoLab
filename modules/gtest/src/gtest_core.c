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
    char     name[64];
    uint32_t passed;
    uint32_t failed;
    uint32_t grupos;
};

/* ------------------------------------------------------------------ vida */

GTTester* GT_New(const char* name)
{
    GTTester* t = (GTTester*)calloc(1, sizeof(GTTester));
    if (!t) return NULL;
    snprintf(t->name, sizeof(t->name), "%s",
             name ? name : "sin-nombre");
    return t;
}

void GT_Free(GTTester* t)
{
    free(t);
}

/* ---------------------------------------------------------------- internos */

static void fail(GTTester* t, const char* fmt, ...)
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
    fail(t, "%s", buf);
}

void GT_CheckEqU64(GTTester* t, uint64_t got, uint64_t want, const char* message)
{
    if (!t) return;
    if (got == want) { pasa(t); return; }
    fail(t, "%s: got=%llu want=%llu", message ? message : "?",
          (unsigned long long)got, (unsigned long long)want);
}

void GT_CheckEqI64(GTTester* t, int64_t got, int64_t want, const char* message)
{
    if (!t) return;
    if (got == want) { pasa(t); return; }
    fail(t, "%s: got=%lld want=%lld", message ? message : "?",
          (long long)got, (long long)want);
}

void GT_CheckEqF64(GTTester* t, double got, double want, double eps,
                   const char* message)
{
    if (!t) return;
    if (!(eps > 0.0)) {
        fail(t, "%s: eps debe ser > 0 (near sin eps explícito prohibido)",
              message ? message : "?");
        return;
    }
    if (got >= want - eps && got <= want + eps) { pasa(t); return; }
    fail(t, "%s: got=%.17g want=%.17g (eps=%g)", message ? message : "?",
          got, want, eps);
}

void GT_CheckBytes(GTTester* t, const void* got, const void* want,
                   size_t n, const char* message)
{
    if (!t) return;
    if (!got || !want) {
        fail(t, "%s: puntero NULL (%s%s%s)", message ? message : "?",
              got ? "" : "got",
              (!got && !want) ? " y " : (got ? "want" : ""),
              want ? "" : "want");
        return;
    }
    if (memcmp(got, want, n) == 0) { pasa(t); return; }
    for (size_t i = 0; i < n; i++) {
        if (((const unsigned char*)got)[i]
            != ((const unsigned char*)want)[i]) {
            fail(t, "%s: difieren en offset %zu de %zu (got=%02x want=%02x)",
                  message ? message : "?", i, n,
                  ((const unsigned char*)got)[i],
                  ((const unsigned char*)want)[i]);
            return;
        }
    }
    fail(t, "%s: difieren (n=%zu)", message ? message : "?", n);
}

/* ---------------------------------------------------------------- golden */

static bool golden_update(void)
{
    const char* e = getenv("GT_UPDATE_GOLDEN");
    return e && e[0] && strcmp(e, "0") != 0;
}

static void golden_comun(GTTester* t, const char* path, const void* data,
                         size_t n)
{
    if (!t) return;
    t->grupos++;
    if (!path || !data) {
        fail(t, "golden: ruta o datos NULL");
        return;
    }
    if (golden_update()) {
        FILE* f = fopen(path, "wb");
        if (!f) { fail(t, "golden: no se pudo escribir %s", path); return; }
        if (fwrite(data, 1, n, f) != n) {
            fclose(f);
            fail(t, "golden: escritura incompleta en %s", path);
            return;
        }
        fclose(f);
        pasa(t);
        return;
    }
    FILE* f = fopen(path, "rb");
    if (!f) {
        fail(t, "golden: %s no existe (regenéralo con GT_UPDATE_GOLDEN=1)",
              path);
        return;
    }
    unsigned char buf[4096];
    size_t read = 0;
    int diff = 0;
    size_t off = 0, want_len = n;
    while (!diff && read < n) {
        size_t k = fread(buf, 1, sizeof(buf), f);
        if (k == 0) { diff = 1; want_len = read; off = read; break; }
        size_t cmp = k < (n - read) ? k : (n - read);
        for (size_t i = 0; i < cmp; i++) {
            if (buf[i] != ((const unsigned char*)data)[read + i]) {
                diff = 1;
                off = read + i;
                break;
            }
        }
        read += cmp;
    }
    if (!diff) {
        if (fread(buf, 1, 1, f) == 1) {
            diff = 1;                 /* el golden tiene datos de más */
            off = n;
        }
    }
    fclose(f);
    if (diff) {
        fail(t, "golden %s: difiere en offset %zu (golden con %zu bytes,"
                " esperados %zu; regenéralo con GT_UPDATE_GOLDEN=1 si el"
                " cambio es intencional)", path, off, want_len, n);
        return;
    }
    pasa(t);
}

void GT_Golden(GTTester* t, const char* path, const void* data, size_t n)
{
    golden_comun(t, path, data, n);
}

void GT_GoldenText(GTTester* t, const char* path, const char* texto)
{
    golden_comun(t, path, texto, texto ? strlen(texto) : 0);
}

/* ------------------------------------------------------------------ fuzz */

static uint32_t lcg_next(uint32_t* s)
{
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

void GT_Fuzz(GTTester* t, const char* name, uint32_t seed,
             uint32_t iteraciones, GTFuzzFn fn, void* ud)
{
    if (!t) return;
    t->grupos++;
    if (!fn) { fail(t, "fuzz %s: fn NULL", name ? name : "?"); return; }
    if (iteraciones < 10000u) {
        fail(t, "fuzz %s: %u iteraciones < 10000 (mínimo de la casa)",
              name ? name : "?", iteraciones);
        return;
    }
    uint32_t s = seed ? seed : 1u;
    uint32_t failures = 0;
    for (uint32_t i = 0; i < iteraciones; i++) {
        uint32_t a = lcg_next(&s);
        uint32_t b = lcg_next(&s);
        int rc = fn(i, a, b, ud);
        if (rc != 0) {
            failures++;
            if (failures <= 8)
                fail(t, "fuzz %s[%u] (a=%u b=%u) -> código %d",
                      name ? name : "?", i, a, b, rc);
        }
    }
    if (failures) {
        fail(t, "fuzz %s: %u/%u casos fallaron", name ? name : "?",
              failures, iteraciones);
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

void GT_Budget(GTTester* t, const char* name, double measured_ms,
               double limite_ms)
{
    if (!t) return;
    t->grupos++;
    if (!(limite_ms > 0.0)) {
        fail(t, "budget %s: límite inválido (%g)", name ? name : "?",
              limite_ms);
        return;
    }
    if (measured_ms > limite_ms) {
        fail(t, "budget %s: %.4f ms > límite %.4f ms (regresión de"
                " rendimiento)", name ? name : "?", measured_ms,
              limite_ms);
        return;
    }
    pasa(t);
}

/* -------------------------------------------------------- comparación runs */

uint64_t GT_Hash(const void* data, size_t n)
{
    const unsigned char* p = (const unsigned char*)data;
    uint64_t h = 1469598103934665603ull;   /* FNV-1a 64 basis */
    for (size_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

void GT_CheckEqHash(GTTester* t, uint64_t h1, uint64_t h2, const char* message)
{
    GT_CheckEqU64(t, h1, h2, message);
}

/* ---------------------------------------------------------------- reporte */

uint32_t GT_Passed(const GTTester* t) { return t ? t->passed : 0; }
uint32_t GT_Failed(const GTTester* t)  { return t ? t->failed : 0; }

void GT_Summary(const GTTester* t)
{
    if (!t) return;
    printf("%s: %u checks, %u fallos\n", t->name, t->passed, t->failed);
}

int GT_ExitCode(const GTTester* t)
{
    return (t && t->failed > 0) ? 1 : 0;
}
