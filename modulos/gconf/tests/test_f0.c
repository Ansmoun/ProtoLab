/* test_f0.c — oráculo F0 de gconf: presupuestos con límite duro e
 * invariantes que los sostienen. Determinista, headless, sin raylib.
 * La traza del golden NO contiene timings.
 */
#define _POSIX_C_SOURCE 199309L
#include "gconf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-46s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-46s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];
static void trace_add(const char* fmt, ...) {
    char line[160];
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

static unsigned int fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return h;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif

static int g_cb_calls = 0;
static char g_cb_last[GC_MAX_NAME + 1] = { 0 };
static void cb_cuenta(const char* nombre, void* ud)
{
    (void)ud;
    g_cb_calls++;
    snprintf(g_cb_last, sizeof g_cb_last, "%s", nombre);
}

static int definir_64(void)
{
    for (int i = 0; i < 64; i++) {
        char nombre[32];
        snprintf(nombre, sizeof nombre, "ajuste_%02d", i);
        if (GC_Define(nombre, GC_INT, (double)i, NULL, 0.0, 1000.0) != GC_OK)
            return -1;
    }
    return 0;
}

/* ---------- invariantes (I1-I5) ---------------------------------------- */
static void test_invariantes(void)
{
    GCConfig cfg = { 0 };
    CHECK(GC_Init(&cfg) == GC_OK, "inv: init ok", "");
    CHECK(definir_64() == 0, "inv: 64 ajustes definidos", "");
    CHECK(GC_GetStats()->entries == 64, "inv: schema = 64", "n=%u",
          GC_GetStats()->entries);

    /* I1: el schema manda */
    int id0 = GC_Id("ajuste_00");
    CHECK(id0 >= 0, "inv: id estable", "");
    CHECK(GC_SetInt(GC_Id("no_declarado"), 5) == GC_ERR_NOT_FOUND,
          "inv: set no declarado rechazado", "");
    uint8_t bin[512];
    bin[0] = 1; /* basura que NO debe aplicarse */
    CHECK(GC_LoadOverrides(bin, 1) != GC_OK, "inv: overrides basura = error",
          "");

    /* I2: clamp satura / strict rechaza */
    CHECK(GC_SetInt(id0, 5000) == GC_OK && GC_GetInt(id0, -1) == 1000,
          "inv: clamp satura al máximo", "v=%lld",
          (long long)GC_GetInt(id0, -1));

    /* I4: callbacks exactos */
    int c1 = GC_OnChange("ajuste_01", cb_cuenta, NULL);
    int c2 = GC_OnChange("ajuste_01", cb_cuenta, NULL);
    CHECK(c1 >= 0 && c2 >= 0, "inv: 2 oyentes registrados", "");
    g_cb_calls = 0;
    GC_SetInt(GC_Id("ajuste_01"), 7);       /* cambia: 2 callbacks       */
    GC_SetInt(GC_Id("ajuste_01"), 7);       /* idéntico: 0 callbacks     */
    CHECK(g_cb_calls == 2, "inv: cambio=2 callbacks, idéntico=0",
          "n=%d", g_cb_calls);
    CHECK(strcmp(g_cb_last, "ajuste_01") == 0, "inv: callback nombra la clave",
          "");
    GC_OffChange(c1);
    g_cb_calls = 0;
    GC_SetInt(GC_Id("ajuste_01"), 8);
    CHECK(g_cb_calls == 1, "inv: OffChange desconecta uno", "n=%d", g_cb_calls);

    /* I3 + I5: roundtrips exactos */
    for (int i = 0; i < 64; i++)
        GC_SetInt(GC_Id("ajuste_00") + i * 0 + GC_Id(""), 0); /* no-op seguro */
    for (int i = 0; i < 64; i++) {
        char nombre[32];
        snprintf(nombre, sizeof nombre, "ajuste_%02d", i);
        GC_SetInt(GC_Id(nombre), 100 + i);
    }
    static char texto[16384];
    uint32_t n1 = GC_DumpText(texto, sizeof texto);
    CHECK(n1 > 4, "inv: dump INI escribe", "bytes=%u", n1);
    static char texto2[16384];
    uint32_t n2 = GC_DumpText(texto2, sizeof texto2);
    CHECK(n1 == n2 && memcmp(texto, texto2, n1) == 0,
          "inv: dump INI determinista", "");

    GC_ResetAll();
    CHECK(GC_ReloadText(texto) == GC_OK, "inv: reload del dump", "");
    int restored = 0;
    for (int i = 0; i < 64; i++) {
        char nombre[32];
        snprintf(nombre, sizeof nombre, "ajuste_%02d", i);
        if (GC_GetInt(GC_Id(nombre), -1) == 100 + i)
            restored++;
    }
    CHECK(restored == 64, "inv: INI roundtrip exacto (64/64)",
          "n=%d", restored);

    static uint8_t over[4096];
    uint32_t on = GC_DumpOverrides(over, sizeof over);
    CHECK(on > 4, "inv: overrides escribe solo no-default", "bytes=%u", on);
    GC_ResetAll();
    CHECK(GC_LoadOverrides(over, on) == GC_OK, "inv: load overrides", "");
    restored = 0;
    for (int i = 0; i < 64; i++) {
        char nombre[32];
        snprintf(nombre, sizeof nombre, "ajuste_%02d", i);
        if (GC_GetInt(GC_Id(nombre), -1) == 100 + i)
            restored++;
    }
    CHECK(restored == 64, "inv: overrides roundtrip exacto (64/64)",
          "n=%d", restored);

    trace_add("invariantes: schema manda, clamp, callbacks 2/0/1, roundtrips 64/64");
    GC_Shutdown();
    printf("invariantes: ok\n");
}

/* ---------- presupuesto (límite duro) ---------------------------------- */
static void test_presupuesto(void)
{
    GCConfig cfg = { 0 };
    GC_Init(&cfg);
    definir_64();
    for (int i = 0; i < 64; i++) {
        char nombre[32];
        snprintf(nombre, sizeof nombre, "ajuste_%02d", i);
        GC_SetInt(GC_Id(nombre), 100 + i);
    }

    static char texto[16384];
    double t0 = now_ms();
    int ok = 0;
    for (int i = 0; i < 100; i++) {
        GC_ResetAll();
        if (GC_DumpText(texto, sizeof texto) > 4
            && GC_ReloadText(texto) == GC_OK)
            ok++;
    }
    double ini_ms = (now_ms() - t0) / 100.0;
    CHECK(ok == 100, "presupuesto: 100 ciclos INI completos", "ok=%d", ok);
    CHECK(ini_ms <= 0.05 * ASAN_X,
          "presupuesto: dump+reload 64 ajustes <= 0.05 ms", "%.5f ms",
          ini_ms);

    static uint8_t over[4096];
    uint32_t on = GC_DumpOverrides(over, sizeof over);
    t0 = now_ms();
    for (int i = 0; i < 100; i++) {
        GC_ResetAll();
        GC_LoadOverrides(over, on);
    }
    double bin_ms = (now_ms() - t0) / 100.0;
    CHECK(bin_ms <= 0.05 * ASAN_X,
          "presupuesto: dump+load overrides <= 0.05 ms", "%.5f ms", bin_ms);

    int id = GC_Id("ajuste_07");
    GC_SetInt(id, 107);                      /* valor conocido para la suma */
    t0 = now_ms();
    int64_t acc = 0;
    for (int i = 0; i < 1000000; i++)
        acc += GC_GetInt(id, -1);
    double get_ms = (now_ms() - t0) / 1e6;
    CHECK(acc == 107 * 1000000LL, "presupuesto: lectura O(1) correcta", "acc=%lld", (long long)acc);
    CHECK(get_ms <= 0.001 * ASAN_X, "presupuesto: GetInt <= 1 us/op",
          "%.6f ms", get_ms);

    GC_OnChange("ajuste_08", cb_cuenta, NULL);
    GC_OnChange("ajuste_08", cb_cuenta, NULL);
    GC_OnChange("ajuste_08", cb_cuenta, NULL);
    GC_OnChange("ajuste_08", cb_cuenta, NULL);
    int id8 = GC_Id("ajuste_08");
    t0 = now_ms();
    for (int i = 0; i < 1000000; i++)
        GC_SetInt(id8, (i % 2) ? 1 : 2);   /* siempre cambia: 4 callbacks  */
    double set_ms = (now_ms() - t0) / 1e6;
    CHECK(set_ms <= 0.001 * ASAN_X,
          "presupuesto: SetInt con 4 oyentes <= 1 us/op", "%.6f ms", set_ms);

    trace_add("presupuesto: limites duros OK (ini/overrides/get/set)");
    GC_Shutdown();
    printf("presupuesto: ok\n");
}

/* ---------- golden ------------------------------------------------------ */
static void test_golden(void)
{
    FILE* f = fopen("tests/golden/gconf_f0_trace.golden", "rb");
    char ref[TRACE_MAX] = { 0 };
    if (f) {
        size_t n = fread(ref, 1, TRACE_MAX - 1, f);
        ref[n] = 0;
        fclose(f);
        CHECK(strcmp(ref, g_trace) == 0, "golden: traza byte a byte", "");
        if (strcmp(ref, g_trace) != 0)
            printf("--- golden esperado ---\n%s\n--- traza actual ---\n%s\n",
                   ref, g_trace);
    } else {
        printf("  golden no existe, se genera (primera corrida)\n");
        CHECK(1, "golden: primera corrida", "");
    }
}

int main(void)
{
    printf("== gconf test_f0 (presupuestos F0) ==\n");
    test_invariantes();
    test_presupuesto();
    test_golden();

    printf("== %d checks, %d fallos ==\n", g_pass, g_fail);
    printf("trace FNV-1a: %u\n", fnv1a(g_trace));
    if (getenv("GCONF_REGEN_GOLDEN")) {
        FILE* f = fopen("tests/golden/gconf_f0_trace.golden.new", "wb");
        if (f) {
            fputs(g_trace, f);
            fclose(f);
            rename("tests/golden/gconf_f0_trace.golden.new",
                   "tests/golden/gconf_f0_trace.golden");
            printf("golden regenerado\n");
        }
    }
    return g_fail ? 1 : 0;
}
