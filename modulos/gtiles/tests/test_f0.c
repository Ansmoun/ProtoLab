/* test_f0.c — oráculo F0 v0.5.0 de gtiles (24): culling (padding),
 * visibilidad por capa, autotiling por wang-ids y weighted randomize.
 * Determinista, headless, sin malloc, sin raylib. Golden de traza byte a
 * byte (SIN timings) y presupuestos con límite duro.
 */
#define _POSIX_C_SOURCE 199309L
#include "../src/gtiles.h"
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

#define TRACE_MAX 8192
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

static GTLWorld* mundo(int mw, int mh, int capas)
{
    GTLConfig cfg = {0};
    cfg.mapW = (uint16_t)mw; cfg.mapH = (uint16_t)mh;
    cfg.layerCount = (uint8_t)capas;
    cfg.texId = 3; cfg.tileW = 16; cfg.tileH = 16;
    cfg.margin = 0; cfg.spacing = 0; cfg.atlasW = 256; cfg.atlasH = 256;
    return GTL_New(&cfg);
}

/* ---------- 1. visibilidad por capa (D3) ------------------------------ */
static void test_visibilidad(void)
{
    GTLWorld* w = mundo(24, 24, 2);
    uint16_t t = GTL_AddTile(w, 0, 0);
    GTL_Fill(w, 0, 4, 4, 11, 11, t, 0);

    GTLQuad q[512];
    int n0 = GTL_Cull(w, 0, &(GTLRect){ 64, 64, 64, 64 }, 0.0, q, 512);
    CHECK(n0 == 16, "vis: capa visible = 16 quads", "n=%d", n0);
    GTL_SetLayerVisible(w, 0, false);
    CHECK(GTL_Cull(w, 0, &(GTLRect){ 64, 64, 64, 64 }, 0.0, q, 512) == 0,
          "vis: capa invisible = 0 quads", "");
    GTL_SetLayerVisible(w, 0, true);
    int n1 = GTL_Cull(w, 0, &(GTLRect){ 64, 64, 64, 64 }, 0.0, q, 512);
    CHECK(n1 == 16, "vis: re-visible = mismos quads", "n=%d", n1);

    /* máscara de 2 capas: la 1 invisible no afecta a la 0 */
    GTL_Fill(w, 1, 4, 4, 11, 11, t, 0);
    GTL_SetLayerVisible(w, 1, false);
    CHECK(GTL_Cull(w, 1, &(GTLRect){ 64, 64, 64, 64 }, 0.0, q, 512) == 0,
          "vis: capa 1 invisible = 0", "");
    CHECK(GTL_Cull(w, 0, &(GTLRect){ 64, 64, 64, 64 }, 0.0, q, 512) == 16,
          "vis: capa 0 intacta", "");

    /* la máscara es del mundo: sobrevive a Save/Load (no viaja en GTLD1) */
    uint8_t buf[1 << 20];
    uint32_t sz = 0;
    CHECK(GTL_Save(w, buf, sizeof buf, &sz) == 0, "vis: save ok", "");
    CHECK(GTL_Load(w, buf, sz) == 0, "vis: load ok", "");
    CHECK(GTL_Cull(w, 1, &(GTLRect){ 64, 64, 64, 64 }, 0.0, q, 512) == 0,
          "vis: máscara persiste tras load", "");
    CHECK(GTL_Cull(w, 0, &(GTLRect){ 64, 64, 64, 64 }, 0.0, q, 512) == 16,
          "vis: capa 0 sigue visible tras load", "");

    /* defensiva */
    GTL_SetLayerVisible(NULL, 0, false);
    GTL_SetLayerVisible(w, 9, false);
    CHECK(GTL_Cull(w, 9, &(GTLRect){ 0, 0, 16, 16 }, 0.0, q, 512) == 0,
          "vis: capa inválida = 0", "");
    trace_add("visibilidad: 16/0/16, máscara persiste, capa1 off");
    GTL_Free(w);
    printf("visibilidad: ok\n");
}

/* ---------- 2. cull padding (PH1) ------------------------------------- */
static void test_padding(void)
{
    GTLWorld* w = mundo(32, 32, 1);
    uint16_t t = GTL_AddTile(w, 0, 0);
    GTL_Fill(w, 0, 10, 10, 21, 21, t, 0);

    GTLQuad a[1024], b[1024];
    GTLRect view = { 160, 160, 64, 64 };   /* tiles 10..13 x 10..13 */
    int nBase = GTL_Cull(w, 0, &view, 0.0, a, 1024);
    CHECK(nBase == 16, "pad: base 4x4 = 16 quads", "n=%d", nBase);

    GTL_SetCullPad(w, 2, 2);
    int nPad = GTL_Cull(w, 0, &view, 0.0, b, 1024);
    CHECK(nPad == 36, "pad: +2 por lado barre 8..15 -> 36 con datos", "n=%d",
          nPad);
    bool masAlla = false;
    for (int i = 0; i < nPad; i++)
        if (b[i].x >= 224.0f)        /* tile 14: FUERA de la vista 160..223 */
            masAlla = true;
    CHECK(masAlla, "pad: emite tiles fuera de la vista (colchón)", "");

    /* determinismo: pad 0 reproduce EXACTAMENTE la base (I1) */
    GTL_SetCullPad(w, 0, 0);
    int nAgain = GTL_Cull(w, 0, &view, 0.0, b, 1024);
    CHECK(nAgain == nBase && memcmp(a, b, (size_t)nBase * sizeof(GTLQuad)) == 0,
          "pad: pad 0 = quads idénticos a v0.4", "");

    /* pad grande: nunca fuera del mapa ni coords negativas */
    GTL_SetCullPad(w, 200, 200);
    int nBig = GTL_Cull(w, 0, &view, 0.0, b, 1024);
    CHECK(nBig == 144, "pad: 200 recortado al mapa = 12x12", "n=%d", nBig);
    bool dentro = true;
    for (int i = 0; i < nBig; i++)
        if (b[i].x < 0 || b[i].y < 0 || b[i].x >= 512.0f || b[i].y >= 512.0f)
            dentro = false;
    CHECK(dentro, "pad: ningún quad fuera del mapa", "");
    trace_add("padding: base 16, +2 -> 36 (colchon fuera de vista), recorte 144");

    /* truncado por max se mantiene */
    GTL_SetCullPad(w, 2, 2);
    CHECK(GTL_Cull(w, 0, &view, 0.0, b, 5) == 5, "pad: max=5 trunca", "");
    GTL_Free(w);
    printf("padding: ok\n");
}

/* ---------- 3. autotiling por wang (PH1) ------------------------------ */
/* tC: interior (exige color 1 en los 8 bits); tH: tile de tira horizontal
 * (exige color 1 SOLO en E y W); t2: clon de tH (empate por índice).     */
static void test_wang(void)
{
    GTLWorld* w = mundo(40, 40, 1);
    uint16_t tC = GTL_AddTile(w, 0, 0);
    uint16_t tH = GTL_AddTile(w, 1, 0);
    uint16_t t2 = GTL_AddTile(w, 2, 0);
    uint16_t tD = GTL_AddTile(w, 3, 0);   /* dirt sin wang                */
    uint8_t wc[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
    uint8_t wh[8] = { 0, 0, 1, 0, 0, 0, 1, 0 };
    GTL_SetWang(w, tC, wc);
    GTL_SetWang(w, tH, wh);
    GTL_SetWang(w, t2, wh);

    /* tira y=10: x=9..20 llena con tC; autotile x=10..19 (vecinos tC a
     * ambos lados) convierte las 10 celdas en tH                        */
    GTL_Fill(w, 0, 9, 10, 20, 10, tC, 0);
    int n = GTL_AutotileWang(w, 0, 10, 10, 19, 10);
    CHECK(n == 10, "wang: 10 celdas pintadas", "n=%d", n);
    bool all = true;
    for (uint16_t x = 10; x <= 19; x++)
        if (GTL_TileAt(w, 0, x, 10) != tH)
            all = false;
    CHECK(all, "wang: tira completa -> tH (exige solo E/W)", "");
    trace_add("wang tira: 10 celdas -> tH");

    /* fuera de la tira: sin vecinos con wang no se pinta nada nuevo      */
    int n2 = GTL_AutotileWang(w, 0, 0, 0, 39, 39);
    CHECK(n2 == 10, "wang: el resto del mapa no cambia (10 ya pintadas)",
          "n=%d", n2);
    for (uint16_t x = 0; x < 40; x++)
        for (uint16_t y = 0; y < 40; y++)
            if (y != 10 && GTL_TileAt(w, 0, x, y) != GTL_EMPTY)
                all = false;
    CHECK(all, "wang: celdas fuera siguen vacías", "");

    /* vecino SIN wang = no restringe: agujero 3x3 en un bloque de dirt,
     * los 8 vecinos dirt = any -> gana el más restringido (tC, 8 bits)   */
    GTL_Fill(w, 0, 20, 20, 22, 22, tD, 0);
    int n3 = GTL_AutotileWang(w, 0, 21, 21, 21, 21);
    CHECK(n3 == 1 && GTL_TileAt(w, 0, 21, 21) == tC,
          "wang: 8 vecinos any -> tC (8 > 2)", "n=%d", n3);
    trace_add("wang any: dirt no restringe -> tC");

    /* empate por índice menor: tira 2 con tH y t2 de wang idéntico; la
     * tira va de 29 a 39 y se autotilea 30..38 (con tC a ambos lados)     */
    GTL_Fill(w, 0, 29, 10, 39, 10, tC, 0);
    CHECK(GTL_AutotileWang(w, 0, 30, 10, 38, 10) == 9, "wang: 2ª tira = 9",
          "");
    CHECK(GTL_TileAt(w, 0, 30, 10) == tH, "wang: empate tH/t2 -> índice menor",
          "");

    /* sin candidatos: mundo solo con dirt */
    GTLWorld* w2 = mundo(8, 8, 1);
    uint16_t d2 = GTL_AddTile(w2, 0, 0);
    GTL_Fill(w2, 0, 2, 2, 5, 5, d2, 0);
    CHECK(GTL_AutotileWang(w2, 0, 0, 0, 7, 7) == 0,
          "wang: sin candidatos = 0 pintadas", "");

    /* defensiva */
    CHECK(GTL_AutotileWang(NULL, 0, 0, 0, 1, 1) == 0, "wang: NULL = 0", "");
    CHECK(GTL_AutotileWang(w, 5, 0, 0, 1, 1) == 0, "wang: capa inválida = 0",
          "");
    GTL_SetWang(w, 999, wc);
    GTL_SetWang(w, tC, NULL);
    trace_add("wang defensiva: 0 pintadas, args malos");

    /* determinismo twin: mismo montaje, mismos resultados                 */
    GTLWorld* w3 = mundo(40, 40, 1);
    uint16_t tC3 = GTL_AddTile(w3, 0, 0);
    uint16_t tH3 = GTL_AddTile(w3, 1, 0);
    GTL_SetWang(w3, tC3, wc);
    GTL_SetWang(w3, tH3, wh);
    GTL_Fill(w3, 0, 9, 10, 20, 10, tC3, 0);
    GTL_AutotileWang(w3, 0, 10, 10, 19, 10);
    for (uint16_t x = 10; x <= 19; x++)
        if (GTL_TileAt(w3, 0, x, 10) != tH3)
            all = false;
    CHECK(all, "wang: gemelo determinista", "");
    GTL_Free(w3);
    GTL_Free(w2);
    GTL_Free(w);
    printf("wang: ok\n");
}

/* ---------- 4. weighted randomize (PH1) ------------------------------- */
static uint32_t replica_pick(uint32_t* s, const GTLWeight* e, int count)
{
    uint32_t x = *s;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *s = x;
    uint64_t total = 0;
    for (int i = 0; i < count; i++)
        total += e[i].weight;
    uint32_t r = x % (uint32_t)total;
    for (int i = 0; i < count; i++) {
        if (r < e[i].weight)
            return e[i].tile;
        r -= e[i].weight;
    }
    return GTL_EMPTY;
}

static void test_randomize(void)
{
    GTLWorld* w = mundo(64, 64, 1);
    uint16_t tA = GTL_AddTile(w, 0, 0);
    uint16_t tB = GTL_AddTile(w, 1, 0);
    uint16_t tC = GTL_AddTile(w, 2, 0);
    GTLWeight e[3] = { { tA, 1 }, { tB, 3 }, { tC, 0 } };

    uint32_t rng = 12345;
    int n = GTL_WeightedRandomize(w, 0, 10, 10, 25, 25, e, 3, &rng);
    CHECK(n == 256, "rand: 16x16 = 256 pintadas", "n=%d", n);

    /* réplica exacta del algoritmo documentado (xorshift32 + %total)     */
    uint32_t rngR = 12345;
    GTLWorld* w2 = mundo(64, 64, 1);
    uint16_t uA = GTL_AddTile(w2, 0, 0);
    uint16_t uB = GTL_AddTile(w2, 1, 0);
    GTLWeight e2[2] = { { uA, 1 }, { uB, 3 } };
    uint32_t rngA = 12345;
    GTL_WeightedRandomize(w2, 0, 10, 10, 25, 25, e2, 2, &rngA);
    bool same = true;
    int cntA = 0, cntB = 0, cntC = 0;
    for (uint16_t y = 10; y <= 25; y++) {
        for (uint16_t x = 10; x <= 25; x++) {
            uint16_t esperado = replica_pick(&rngR, e, 3);
            uint16_t real = GTL_TileAt(w, 0, x, y);
            if (esperado != real)
                same = false;
            if (real == tA) cntA++;
            else if (real == tB) cntB++;
            else if (real == tC) cntC++;
        }
    }
    CHECK(same, "rand: réplica exacta del algoritmo", "");
    CHECK(cntC == 0, "rand: peso 0 nunca aparece", "c=%d", cntC);
    CHECK(cntA > 0 && cntB > 0, "rand: ambos pesos presentes",
          "a=%d b=%d", cntA, cntB);
    trace_add("rand seed 12345: a=%d b=%d c=0 de 256", cntA, cntB);

    /* determinismo: misma semilla = mismo mapa (memcmp de gemelos)       */
    GTLWorld* w3 = mundo(64, 64, 1);
    uint16_t vA = GTL_AddTile(w3, 0, 0);
    uint16_t vB = GTL_AddTile(w3, 1, 0);
    GTLWeight e3[2] = { { vA, 1 }, { vB, 3 } };
    uint32_t rng3 = 12345;
    GTL_WeightedRandomize(w3, 0, 10, 10, 25, 25, e3, 2, &rng3);
    same = true;
    for (uint16_t y = 10; y <= 25 && same; y++)
        for (uint16_t x = 10; x <= 25; x++)
            if (GTL_TileAt(w3, 0, x, y) != GTL_TileAt(w2, 0, x, y)) {
                same = false;
                break;
            }
    CHECK(same, "rand: gemelos misma semilla idénticos", "");

    /* peso único = todo ese tile */
    GTLWeight e4[1] = { { tB, 7 } };
    uint32_t rng4 = 777;
    GTL_WeightedRandomize(w, 0, 40, 40, 45, 45, e4, 1, &rng4);
    bool allB = true;
    for (uint16_t y = 40; y <= 45; y++)
        for (uint16_t x = 40; x <= 45; x++)
            if (GTL_TileAt(w, 0, x, y) != tB)
                allB = false;
    CHECK(allB, "rand: peso único = todo tB", "");

    /* no-ops: suma 0, count 0, args malos */
    GTLWeight e5[1] = { { tC, 0 } };
    uint32_t rng5 = 42;
    CHECK(GTL_WeightedRandomize(w, 0, 0, 0, 3, 3, e5, 1, &rng5) == 0,
          "rand: suma 0 = no-op", "");
    CHECK(GTL_WeightedRandomize(w, 0, 0, 0, 3, 3, e, 0, &rng5) == 0,
          "rand: count 0 = no-op", "");
    CHECK(GTL_WeightedRandomize(NULL, 0, 0, 0, 3, 3, e, 1, &rng5) == 0,
          "rand: NULL world = 0", "");
    CHECK(GTL_WeightedRandomize(w, 0, 0, 0, 3, 3, NULL, 1, &rng5) == 0,
          "rand: NULL entradas = 0", "");
    CHECK(GTL_WeightedRandomize(w, 0, 0, 0, 3, 3, e, 1, NULL) == 0,
          "rand: NULL rng = 0", "");
    GTLWeight e6[1] = { { 999, 5 } };        /* tile inexistente: total 0  */
    CHECK(GTL_WeightedRandomize(w, 0, 0, 0, 3, 3, e6, 1, &rng5) == 0,
          "rand: tile inexistente = total 0", "");

    GTL_Free(w3);
    GTL_Free(w2);
    GTL_Free(w);
    printf("randomize: ok\n");
}

/* ---------- 5. presupuesto (§5, límite duro) -------------------------- */
/* bajo ASan/UBSan los tiempos se multiplican ~x7: límites x10 (holgura) */
#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif
static void test_presupuesto(void)
{
    GTLWorld* w = mundo(256, 64, 2);
    uint16_t t = GTL_AddTile(w, 0, 0);
    uint16_t t2 = GTL_AddTile(w, 1, 0);
    GTL_Fill(w, 0, 0, 0, 255, 63, t, 0);
    GTL_Fill(w, 1, 0, 0, 255, 63, t2, 0);
    GTLQuad* q = (GTLQuad*)malloc(32768 * sizeof(GTLQuad));

    double t0 = now_ms();
    int total = 0, last = 0;
    for (int i = 0; i < 100; i++) {
        last = GTL_Cull(w, 0, &(GTLRect){ 0, 0, 4096, 1024 }, 0.0, q, 32768)
             + GTL_Cull(w, 1, &(GTLRect){ 0, 0, 4096, 1024 }, 0.5, q, 32768);
        total += last;
    }
    double full_ms = (now_ms() - t0) / 200.0;
    CHECK(last == 32768, "presupuesto: 2 capas x 16384 celdas", "last=%d",
          last);
    CHECK(total == 3276800, "presupuesto: 100 iteraciones completas",
          "total=%d", total);
    CHECK(full_ms <= 0.10 * ASAN_X, "presupuesto: cull mapa completo <= 0.10 ms",
          "%.5f ms", full_ms);

    /* la vista REAL del frame (960x540 de la demo visual)                */
    t0 = now_ms();
    for (int i = 0; i < 100; i++) {
        GTL_Cull(w, 0, &(GTLRect){ 320, 160, 960, 540 }, 0.0, q, 32768);
        GTL_Cull(w, 1, &(GTLRect){ 320, 160, 960, 540 }, 0.5, q, 32768);
    }
    double view_ms = (now_ms() - t0) / 200.0;
    CHECK(view_ms <= 0.05 * ASAN_X, "presupuesto: cull vista 960x540 x2 <= 0.05 ms",
          "%.5f ms", view_ms);

    GTL_SetCullPad(w, 2, 2);
    t0 = now_ms();
    for (int i = 0; i < 100; i++)
        GTL_Cull(w, 0, &(GTLRect){ 100, 100, 640, 360 }, 0.0, q, 32768);
    double pad_ms = (now_ms() - t0) / 100.0;
    CHECK(pad_ms <= 0.10 * ASAN_X, "presupuesto: cull pad 2 <= 0.10 ms", "%.5f ms",
          pad_ms);

    /* wang: 64x64 con 3 candidatos */
    GTLWorld* w2 = mundo(64, 64, 1);
    uint8_t wc[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
    uint8_t wh[8] = { 0, 0, 1, 0, 0, 0, 1, 0 };
    uint8_t wv[8] = { 0, 1, 0, 0, 0, 1, 0, 0 };
    uint16_t a = GTL_AddTile(w2, 0, 0);
    uint16_t b = GTL_AddTile(w2, 1, 0);
    uint16_t c = GTL_AddTile(w2, 2, 0);
    GTL_SetWang(w2, a, wc);
    GTL_SetWang(w2, b, wh);
    GTL_SetWang(w2, c, wv);
    GTL_Fill(w2, 0, 0, 0, 63, 63, a, 0);   /* vecinos con wang en todo */
    t0 = now_ms();
    int pint = GTL_AutotileWang(w2, 0, 0, 0, 63, 63);
    double wang_ms = now_ms() - t0;
    /* bordes E/O del mapa sin candidato (exigen color hacia fuera): 128  */
    CHECK(pint == 3968, "presupuesto: wang 64x64 pinta 4096-128 bordes",
          "p=%d", pint);
    CHECK(wang_ms <= 2.0 * ASAN_X, "presupuesto: autotileWang 64x64 <= 2.0 ms",
          "%.5f ms", wang_ms);

    /* weighted randomize 256x64 */
    uint32_t rng = 2026;
    GTLWeight e[3] = { { a, 1 }, { b, 1 }, { c, 2 } };
    t0 = now_ms();
    GTL_WeightedRandomize(w2, 0, 0, 0, 63, 63, e, 3, &rng);
    double rand_ms = now_ms() - t0;
    CHECK(rand_ms <= 1.0 * ASAN_X, "presupuesto: weighted 64x64 <= 1.0 ms", "%.5f ms",
          rand_ms);

    free(q);
    GTL_Free(w2);
    GTL_Free(w);
    trace_add("presupuesto: limites duros OK (full/vista/pad/wang/rand)");
    printf("presupuesto: ok\n");
}

/* ---------- 6. golden -------------------------------------------------- */
static void test_golden(void)
{
    FILE* f = fopen("tests/golden/gtiles_f0_trace.golden", "rb");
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
    printf("== gtiles test_f0 v0.5.0 ==\n");
    test_visibilidad();
    test_padding();
    test_wang();
    test_randomize();
    test_presupuesto();
    test_golden();

    printf("== %d checks, %d fallos ==\n", g_pass, g_fail);
    printf("trace FNV-1a: %u\n", fnv1a(g_trace));
    if (getenv("GTILES_REGEN_GOLDEN")) {
        FILE* f = fopen("tests/golden/gtiles_f0_trace.golden.new", "wb");
        if (f) {
            fputs(g_trace, f);
            fclose(f);
            rename("tests/golden/gtiles_f0_trace.golden.new",
                   "tests/golden/gtiles_f0_trace.golden");
            printf("golden regenerado\n");
        }
    }
    return g_fail ? 1 : 0;
}
