/* demo_gassets_f0 — demo headless de gassets v0.3.0 (F0, OMEGA).
 *
 * GUION que MUESTRA el sistema F0 funcionando (no un cartel):
 *   1. handles: acquire/release con refs; publish v2 caduca el handle viejo
 *      (GA_ERR_STALE) y el re-acquire ve los bytes nuevos
 *   2. bundle GAB1: serialize (orden canónico id ASC) -> Shutdown -> Init
 *      -> load: el mundo renace byte a byte y re-serialize es idéntico
 *   3. deps vivas: republish de la causa ensucia en cadena al dependiente
 *   4. async: Request -> Fulfill publica; Cancel desencola sin publicar
 *   5. determinismo x2: el mismo orden de Fulfill da las mismas versiones
 *   6. coste: serialize/load de 64 assets dentro del presupuesto DISENO-F0
 *
 * make f0demo && build/demo_gassets_f0   (EXIT 0 = demo en verde)
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gassets.h"

static int g_fases_ok;
static int g_fases_total;

static void fase(const char* nombre, bool ok) {
    g_fases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", nombre);
    if (ok) g_fases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static bool bytes_son(const void* b, uint32_t sz, const char* espera) {
    return b && sz == strlen(espera) && memcmp(b, espera, sz) == 0;
}

int main(void) {
    printf("== gassets F0 (v0.3.0) — demo headless ==\n");
    GAConfig cfg = {0};
    fase("init", GA_Init(&cfg) == 0);

    /* 1. handles: refs + STALE por publish (contrato gen-based: el handle
     *    adquirido antes del primer publish no ve bytes) */
    int tex = GA_Id("demo_tex");
    GA_Handle h1 = GA_Acquire(tex);
    GA_Publish(tex, "TEX-v1", 6);
    GA_Handle h2 = GA_Acquire(tex);
    uint32_t sz = 0;
    const void* bv = GA_HandleBytes(h2, &sz);
    bool ok1 = GA_Refs(tex) == 2 && h1 && h2;
    ok1 = ok1 && bytes_son(bv, sz, "TEX-v1");
    GA_Publish(tex, "TEX-v2-mas-larga", 16);
    ok1 = ok1 && GA_HandleBytes(h1, &sz) == NULL &&
          GA_GetErrorCode() == GA_ERR_STALE;
    GA_Handle h3 = GA_Acquire(tex);
    bv = GA_HandleBytes(h3, &sz);
    ok1 = ok1 && bytes_son(bv, sz, "TEX-v2-mas-larga");
    GA_Release(h1);
    GA_Release(h2);
    GA_Release(h3);
    fase("1. handles refs + STALE por publish", ok1);

    /* 2. bundle: serialize -> Shutdown -> Init -> load idempotente */
    int mat = GA_Id("demo_mat"), mod = GA_Id("demo_mod");
    GA_Publish(mat, "MAT-1", 5);
    GA_Publish(mod, "MOD-1", 5);
    GA_Depend(mat, tex);
    GA_Depend(mod, mat);
    static uint8_t buf[64 * 1024];
    int pedidos[3] = {mod, tex, mat}; /* desordenados a propósito */
    uint32_t nb = GA_BundleSerialize(pedidos, 3, buf, sizeof buf);
    bool ok2 = nb > 0 && memcmp(buf, "GAB1", 4) == 0;
    GA_Shutdown();
    GA_Init(&cfg);
    ok2 = ok2 && GA_BundleLoad(buf, nb) == 3;
    int tex2 = GA_Find("demo_tex");
    ok2 = ok2 && tex2 >= 0 && GA_Version(tex2) == 2; /* dos publishes viajan */
    static uint8_t buf2[64 * 1024];
    int de_nuevo[3] = {tex2, GA_Find("demo_mat"), GA_Find("demo_mod")};
    uint32_t nb2 = GA_BundleSerialize(de_nuevo, 3, buf2, sizeof buf2);
    ok2 = ok2 && nb2 == nb && memcmp(buf, buf2, nb) == 0;
    fase("2. bundle GAB1 roundtrip idempotente", ok2);

    /* 3. deps vivas: republish de la causa ensucia la cadena */
    GA_DrainReloads(NULL, NULL);
    GA_Publish(tex2, "TEX-v3", 6);
    bool ok3 = GA_IsDirty(GA_Find("demo_mat")) == 1 &&
               GA_IsDirty(GA_Find("demo_mod")) == 1;
    fase("3. suciedad transitiva al republish de la causa", ok3);

    /* 4. async: request -> fulfill publica; cancel no publica */
    int son = GA_Id("demo_son"), amb = GA_Id("demo_amb");
    GA_Request(son);
    GA_Request(amb);
    bool ok4 = GA_Pending(son) && GA_Pending(amb);
    ok4 = ok4 && GA_Cancel(amb) == GA_OK && !GA_Pending(amb) &&
          GA_Version(amb) == 0;
    ok4 = ok4 && GA_Fulfill(son, "SON-1", 5) == GA_OK &&
          !GA_Pending(son) && GA_Version(son) == 1;
    fase("4. request/fulfill/cancel sin hilos", ok4);

    /* 5. determinismo x2: mismo orden de Fulfill = mismas versiones */
    uint64_t firma[2];
    for (int run = 0; run < 2; run++) {
        GA_Shutdown();
        GA_Init(&cfg);
        int x = GA_Id("d_x"), y = GA_Id("d_y");
        GA_Request(x);
        GA_Request(y);
        GA_Fulfill(y, "Y", 1);
        GA_Fulfill(x, "X", 1);
        firma[run] = (uint64_t)GA_Version(x) * 10 + GA_Version(y);
    }
    fase("5. determinismo x2 (mismas versiones)", firma[0] == firma[1]);

    /* 6. coste: serialize/load de 64 assets en presupuesto */
    GA_Shutdown();
    GA_Init(&cfg);
    int ids[64];
    char nombre[32], datos[32];
    for (int i = 0; i < 64; i++) {
        snprintf(nombre, sizeof nombre, "coste_%02d", i);
        ids[i] = GA_Id(nombre);
        snprintf(datos, sizeof datos, "DATOS-%02d", i);
        GA_Publish(ids[i], datos, (uint32_t)strlen(datos) + 1);
        if (i) GA_Depend(ids[i], ids[i - 1]);
    }
    nb = GA_BundleSerialize(ids, 64, buf, sizeof buf);
    const int N = 2000;
    double t0 = now_ms();
    for (int i = 0; i < N; i++) GA_BundleSerialize(ids, 64, buf, sizeof buf);
    double ser = (now_ms() - t0) / N;
    t0 = now_ms();
    for (int i = 0; i < N; i++) {
        GA_Shutdown();
        GA_Init(&cfg);
        GA_BundleLoad(buf, nb);
    }
    double load = (now_ms() - t0) / N;
    printf("presupuesto: serialize 64 = %.5f ms (<= 0.05) | load 64 = %.5f ms"
           " (<= 0.10)\n",
           ser, load);
    fase("6. serialize+load de 64 assets en presupuesto",
         ser <= 0.05 && load <= 0.10 && nb > 0);

    printf("== %d/%d fases DEMO_OK ==\n", g_fases_ok, g_fases_total);
    GA_Shutdown();
    return g_fases_ok == g_fases_total ? 0 : 1;
}
