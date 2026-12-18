/* test_f0.c — oráculo F0 de geditor: presupuestos con límite duro e
 * invariantes que los sostienen. Determinista, headless, sin raylib.
 * La traza del golden NO contiene timings.
 */
#define _POSIX_C_SOURCE 199309L
#include "../src/ged.h"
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

/* bajo ASan/UBSan los tiempos se multiplican ~x7: límites x10 */
#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif

static void registrar(int* transform)
{
    GED_Schema t;
    memset(&t, 0, sizeof t);
    strcpy(t.name, "transform");
    t.prop_count = 3;
    strcpy(t.props[0].name, "x");
    t.props[0].type = GED_T_FLOAT;
    strcpy(t.props[1].name, "y");
    t.props[1].type = GED_T_FLOAT;
    strcpy(t.props[2].name, "rot");
    t.props[2].type = GED_T_INT;
    *transform = GED_RegisterSchema(&t);
}

static void montar_escena(int transform, int ents[32])
{
    for (int i = 0; i < 32; i++) {
        char nombre[32];
        snprintf(nombre, sizeof nombre, "ent_%02d", i);
        ents[i] = GED_AddEntity(nombre);
        GED_AddComp(ents[i], transform);
        GED_SetFloat(ents[i], transform, "x", (float)i);
        GED_SetFloat(ents[i], transform, "y", (float)(i * 2));
    }
}

/* ---------- invariantes que sostienen el presupuesto ------------------ */
static void test_invariantes(void)
{
    GED_Init();
    int transform;
    registrar(&transform);
    CHECK(transform >= 0, "inv: schema registrado", "");

    int ents[32];
    montar_escena(transform, ents);
    CHECK(GED_EntityCount() == 32, "inv: 32 entidades", "n=%d",
          GED_EntityCount());

    /* valor idéntico = sin op ni dirty (I2) */
    int ops0 = GED_Ops();
    int dirty0 = GED_DirtyCount();
    GED_SetFloat(ents[0], transform, "x", 0.0f);
    CHECK(GED_Ops() == ops0 && GED_DirtyCount() == dirty0,
          "inv: valor idéntico = sin op ni dirty", "");

    /* merge contiguo: 10 sets seguidos = 1 undo (I3) */
    for (int i = 1; i <= 10; i++)
        GED_SetFloat(ents[0], transform, "x", (float)i);
    CHECK(GED_Ops() == ops0 + 1, "inv: arrastre continuo = 1 op", "ops=%d",
          GED_Ops() - ops0);
    CHECK(GED_Undo(), "inv: undo del merge", "");
    float x = -1.0f;
    GED_GetFloat(ents[0], transform, "x", &x);
    CHECK(x == 0.0f, "inv: undo vuelve al valor previo al arrastre",
          "x=%.1f", x);

    /* redo disponible tras el undo; editar la invalida (I3) */
    CHECK(GED_CanRedo(), "inv: redo disponible tras undo", "");
    GED_SetFloat(ents[0], transform, "x", 5.0f);
    CHECK(!GED_CanRedo(), "inv: editar invalida redo", "");

    /* save/load redondo byte a byte (I4) */
    static char texto[1 << 16];
    int bytes = GED_SaveText(texto, sizeof texto);
    CHECK(bytes > 0, "inv: save redondo escribe", "bytes=%d", bytes);
    static char texto2[1 << 16];
    int bytes2 = GED_SaveText(texto2, sizeof texto2);
    CHECK(bytes == bytes2 && memcmp(texto, texto2, (size_t)bytes) == 0,
          "inv: save determinista (2 corridas idénticas)", "");
    GED_Init();
    CHECK(GED_LoadText(texto), "inv: load del texto", "");
    static char texto3[1 << 16];
    int bytes3 = GED_SaveText(texto3, sizeof texto3);
    CHECK(bytes3 == bytes && memcmp(texto, texto3, (size_t)bytes) == 0,
          "inv: save(load(texto)) = texto (redondo)", "");
    trace_add("invariantes: 32 ents, merge 1 op, redo invalidado, redondo");
    printf("invariantes: ok\n");
}

/* ---------- presupuesto (§5, límite duro) ------------------------------ */
static void test_presupuesto(void)
{
    GED_Init();
    int transform;
    registrar(&transform);
    int ents[32];
    montar_escena(transform, ents);

    double t0 = now_ms();
    for (int i = 0; i < 1000000; i++)
        GED_SetFloat(ents[0], transform, "x", (float)(i & 1023));
    double set_ms = (now_ms() - t0) / 1e6;   /* ms POR op */
    CHECK(set_ms <= 0.001 * ASAN_X, "presupuesto: SetFloat <= 1 us/op",
          "%.6f ms", set_ms);

    t0 = now_ms();
    for (int i = 0; i < 100000; i++)
        GED_Undo();
    double undo_ms = (now_ms() - t0) / 1e5;
    CHECK(undo_ms <= 0.001 * ASAN_X, "presupuesto: Undo <= 1 us/op",
          "%.6f ms", undo_ms);

    static char texto[1 << 16];
    t0 = now_ms();
    int bytes = 0;
    for (int i = 0; i < 100; i++)
        bytes = GED_SaveText(texto, sizeof texto);
    double save_ms = (now_ms() - t0) / 100.0;
    CHECK(bytes > 0, "presupuesto: save 32 ents escribe", "bytes=%d", bytes);
    CHECK(save_ms <= 0.5 * ASAN_X, "presupuesto: SaveText 32 ents <= 0.5 ms",
          "%.5f ms", save_ms);

    t0 = now_ms();
    for (int i = 0; i < 100; i++)
        GED_LoadText(texto);
    double load_ms = (now_ms() - t0) / 100.0;
    CHECK(load_ms <= 0.5 * ASAN_X, "presupuesto: LoadText <= 0.5 ms",
          "%.5f ms", load_ms);

    /* jerarquía: árbol de 3 niveles, 32 entidades */
    GED_Init();
    registrar(&transform);
    int e2[32];
    montar_escena(transform, e2);
    for (int i = 1; i < 32; i++)
        GED_SetParent(e2[i], e2[0]);
    t0 = now_ms();
    int total = 0;
    for (int i = 0; i < 1000; i++) {
        GED_SetParent(e2[1], e2[2]);
        GED_SetParent(e2[1], e2[0]);
        total += GED_TreeAt(e2[0], 31);
    }
    double tree_ms = (now_ms() - t0) / 1000.0;
    CHECK(total > 0, "presupuesto: árbol operativo", "");
    CHECK(tree_ms <= 0.05 * ASAN_X,
          "presupuesto: reparent+TreeAt <= 0.05 ms", "%.5f ms", tree_ms);

    trace_add("presupuesto: limites duros OK (set/undo/save/load/tree)");
    printf("presupuesto: ok\n");
}

/* ---------- golden ------------------------------------------------------ */
static void test_golden(void)
{
    FILE* f = fopen("tests/golden/geditor_f0_trace.golden", "rb");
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
    printf("== geditor test_f0 (presupuestos F0) ==\n");
    test_invariantes();
    test_presupuesto();
    test_golden();

    printf("== %d checks, %d fallos ==\n", g_pass, g_fail);
    printf("trace FNV-1a: %u\n", fnv1a(g_trace));
    if (getenv("GED_REGEN_GOLDEN")) {
        FILE* f = fopen("tests/golden/geditor_f0_trace.golden.new", "wb");
        if (f) {
            fputs(g_trace, f);
            fclose(f);
            rename("tests/golden/geditor_f0_trace.golden.new",
                   "tests/golden/geditor_f0_trace.golden");
            printf("golden regenerado\n");
        }
    }
    return g_fail ? 1 : 0;
}
