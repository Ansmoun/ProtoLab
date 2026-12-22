/* test_gassets_f0 — oráculo F0 de gassets v0.3.0 (gtest, la casa).
 * docs/DISENO-F0.md es el contrato: handles con referencia contada
 * (GA_ERR_STALE), bundles GAB1 serializables (orden canónico id ASC,
 * carga atómica) y Request/Fulfill/Cancel sin hilos.
 *
 * Lección del apagón 2026-12-18 aplicada: la puerta 4 perdida de gassets
 * se reconstruye aquí; el orden canónico ASC del bundle se verifica
 * explícitamente (serialize con ids desordenados → bytes en id ASC).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../modules/gassets/src/gassets.h"
#include "gtest.h"

#define BUF_CAP (64 * 1024)

static int fase_refcount(GTTester* t) {
    GAConfig cfg = {0};
    GT_CheckEqI64(t, GA_Init(&cfg), 0, "init");
    int a = GA_Id("atlas");
    GT_Check(t, a >= 0, "asset atlas");

    /* §1: acquire acumula; release baja con clamp */
    GA_Handle h1 = GA_Acquire(a);
    GA_Handle h2 = GA_Acquire(a);
    GA_Handle h3 = GA_Acquire(a);
    GT_Check(t, h1 && h2 && h3, "handles distintos de 0");
    GT_CheckEqI64(t, (int)GA_Refs(a), 3, "tres refs");
    GT_CheckEqI64(t, GA_Release(h1), 2, "release deja 2");
    GT_CheckEqI64(t, GA_Release(h1), 1, "release repetido deja 1 (clamp)");
    GT_CheckEqI64(t, (int)GA_Refs(a), 1, "refs = 1");
    GT_CheckEqU64(t, GA_Acquire(-1), 0, "acquire inexistente = 0");
    GT_CheckEqI64(t, GA_GetErrorCode(), GA_ERR_NOT_FOUND,
                  "código del último error");
    GT_CheckEqI64(t, GA_Release(0), GA_ERR_ARG, "release de handle 0");

    /* §1: bytes SOLO por handle; el handle adquirido ANTES del primer
     * publish caduca (gen distinta) — el contrato es gen-based */
    const char datos[] = "PNGDISCO";
    uint32_t sz = 0;
    GT_Check(t, GA_HandleBytes(h2, &sz) == NULL,
             "handle previo al publish = NULL (aún sin bytes)");
    GT_CheckEqI64(t, GA_GetErrorCode(), GA_OK,
                  "sin bytes no es caducidad");
    GT_CheckEqI64(t, GA_Publish(a, datos, 8), GA_OK, "publish v1");
    GA_Handle hv = GA_Acquire(a);
    const void* b = GA_HandleBytes(hv, &sz);
    GT_Check(t, b && sz == 8 && memcmp(b, datos, 8) == 0,
             "handle vigente devuelve los bytes");
    GT_CheckEqI64(t, GA_GetErrorCode(), GA_OK, "sin error");
    GT_CheckEqI64(t, (int)GA_Version(a), 1, "versión 1");
    GT_CheckEqI64(t, GA_Publish(a, "PNGDISCOv2", 10), GA_OK, "publish v2");
    GT_Check(t, GA_HandleBytes(hv, &sz) == NULL,
             "handle viejo = NULL tras publish");
    GT_CheckEqI64(t, GA_GetErrorCode(), GA_ERR_STALE, "GA_ERR_STALE de nuevo");
    GA_Handle h4 = GA_Acquire(a);
    b = GA_HandleBytes(h4, &sz);
    GT_Check(t, b && sz == 10 && memcmp(b, "PNGDISCOv2", 10) == 0,
             "re-adquirir ve la versión nueva");
    GT_Check(t, GA_HandleBytes(0, &sz) == NULL, "handle 0 inválido");
    GT_CheckEqI64(t, (int)GA_Refs(a), 3, "refs tras re-adquirir");
    GT_CheckEqU64(t, GA_Stats()->handlesLive, 3, "handlesLive contable");
    GA_Shutdown();
    return 0;
}

/* mundo de la era: textura <- material <- modelo (deps encadenadas) */
static void montar_mundo(int* tex, int* mat, int* mod) {
    *tex = GA_Id("tex_ladrillo");
    *mat = GA_Id("mat_ladrillo");
    *mod = GA_Id("mod_casa");
    GA_Publish(*tex, "T1", 2);
    GA_Publish(*mat, "M1", 2);
    GA_Publish(*mod, "D1", 2);
    GA_Depend(*mat, *tex);
    GA_Depend(*mod, *mat);
}

static int fase_bundle(GTTester* t) {
    GAConfig cfg = {0};
    GA_Init(&cfg);
    int tex, mat, mod;
    montar_mundo(&tex, &mat, &mod);

    /* orden canónico: ids desordenados → bytes en id ASC (dedupe) */
    int pedidos[5] = {mod, tex, mod, mat, tex};
    uint8_t buf[BUF_CAP];
    uint32_t n = GA_BundleSerialize(pedidos, 5, buf, sizeof buf);
    GT_Check(t, n > 0, "serialize escribe bytes");
    GT_Check(t, memcmp(buf, "GAB1", 4) == 0, "mágica GAB1");
    GT_Golden(t, "../../test/gassets/golden/gab1_bundle_v1.bin", buf, n);
    uint32_t n1;
    memcpy(&n1, buf + 8, 4); /* u32 de n tras mágica+versión */
    GT_CheckEqU64(t, n1, 3, "dedupe: 3 únicos de 5 pedidos");
    int malo[1] = {999};
    GT_CheckEqU64(t, GA_BundleSerialize(malo, 1, buf, sizeof buf), 0,
                  "id inexistente = 0");

    /* roundtrip completo: serialize -> Shutdown -> Init -> load */
    GA_Shutdown();
    GA_Init(&cfg);
    int cargados = GA_BundleLoad(buf, n);
    GT_CheckEqI64(t, cargados, 3, "bundle carga 3");
    int tex2 = GA_Find("tex_ladrillo"), mat2 = GA_Find("mat_ladrillo"),
        mod2 = GA_Find("mod_casa");
    GT_Check(t, tex2 >= 0 && mat2 >= 0 && mod2 >= 0, "nombres registrados");
    uint32_t sz;
    GT_Check(t, GA_Bytes(tex2, &sz) && sz == 2 &&
                    memcmp(GA_Bytes(tex2, &sz), "T1", 2) == 0,
             "bytes de la textura intactos");
    GT_CheckEqI64(t, (int)GA_Version(tex2), 1, "versión viaja en el bundle");
    GT_CheckEqI64(t, (int)GA_Version(mod2), 1, "versión del modelo");

    /* idempotencia del formato: re-serialize en estado recién cargado */
    int r2[3] = {tex2, mat2, mod2};
    uint8_t buf2[BUF_CAP];
    uint32_t n2 = GA_BundleSerialize(r2, 3, buf2, sizeof buf2);
    GT_CheckEqU64(t, n2, n, "re-serialize mismo tamaño");
    GT_CheckBytes(t, buf2, buf, n, "re-serialize byte a byte");

    /* deps vivas: drenar la carga, republish la causa, el dependiente
     * se ensucia en cadena */
    GA_DrainReloads(NULL, NULL);
    GT_CheckEqI64(t, GA_Publish(tex2, "T2", 2), GA_OK, "republish causa");
    GT_CheckEqI64(t, GA_IsDirty(mat2), 1, "material sucio (dep directa)");
    GT_CheckEqI64(t, GA_IsDirty(mod2), 1, "modelo sucio (dep transitiva)");
    int deps[4];
    GT_CheckEqI64(t, GA_Deps(mat2, deps, 4), 1, "una arista del material");
    GT_CheckEqI64(t, deps[0], tex2, "causa = la textura");
    GA_Shutdown();
    return 0;
}

static int fase_bundle_robusto(GTTester* t) {
    GAConfig cfg = {0};
    GA_Init(&cfg);
    int tex, mat, mod;
    montar_mundo(&tex, &mat, &mod);
    int pedidos[3] = {tex, mat, mod};
    uint8_t buf[BUF_CAP];
    uint32_t n = GA_BundleSerialize(pedidos, 3, buf, sizeof buf);

    /* truncado: nada se aplica (atómico) */
    for (uint32_t corte = 0; corte < n; corte += 7) {
        GA_Shutdown();
        GA_Init(&cfg);
        uint32_t antes = GA_Stats()->assets;
        int rc = GA_BundleLoad(buf, corte);
        GT_Check(t, rc < 0, "truncado a %u bytes se rechaza", corte);
        GT_CheckEqU64(t, GA_Stats()->assets, antes,
                      "nada se registra con bundle truncado");
    }
    /* cabecera corrupta */
    GA_Shutdown();
    GA_Init(&cfg);
    buf[0] ^= 0xFF;
    GT_CheckEqI64(t, GA_BundleLoad(buf, n), GA_ERR_ARG, "mágica corrupta");
    buf[0] ^= 0xFF;
    /* bytes sobrantes */
    uint8_t largo[BUF_CAP];
    memcpy(largo, buf, n);
    largo[n] = 0;
    GT_Check(t, GA_BundleLoad(largo, n + 1) < 0, "bytes sobrantes rechazados");
    /* buffer que no cabe */
    uint8_t chico[8];
    GT_CheckEqU64(t, GA_BundleSerialize(pedidos, 3, chico, sizeof chico), 0,
                  "serialize sin espacio = 0");
    /* causa ausente: la arista se omite, el asset se carga igual */
    GA_Shutdown();
    GA_Init(&cfg);
    int t3, m3, d3;
    montar_mundo(&t3, &m3, &d3);
    int solo[1] = {m3};
    uint32_t nb = GA_BundleSerialize(solo, 1, buf, sizeof buf);
    GA_Shutdown();
    GA_Init(&cfg);
    int rc = GA_BundleLoad(buf, nb);
    GT_CheckEqI64(t, rc, 1, "asset sin su causa se carga igual");
    int mat2 = GA_Find("mat_ladrillo");
    GT_Check(t, mat2 >= 0, "material registrado");
    int deps[4];
    GT_CheckEqI64(t, GA_Deps(mat2, deps, 4), 0,
                  "causa ausente: arista omitida (política tolerante)");
    GA_Shutdown();
    return 0;
}

static int fase_async(GTTester* t) {
    GAConfig cfg = {0};
    GA_Init(&cfg);
    int a = GA_Id("sonido"), b = GA_Id("musica"), c = GA_Id("ambient");
    GT_CheckEqI64(t, GA_Request(a), GA_OK, "request a");
    GT_CheckEqI64(t, GA_Request(b), GA_OK, "request b");
    GT_CheckEqI64(t, GA_Request(a), GA_OK, "request idempotente");
    GT_Check(t, GA_Pending(a) && GA_Pending(b) && !GA_Pending(c),
             "pendientes marcados");
    GT_CheckEqI64(t, GA_Request(99), GA_ERR_NOT_FOUND, "request inexistente");
    GT_CheckEqI64(t, GA_Fulfill(c, "x", 1), GA_ERR_NOT_FOUND,
                  "fulfill sin petición viva");
    GT_CheckEqI64(t, GA_Cancel(c), GA_ERR_NOT_FOUND, "cancel sin petición");

    /* fulfill publica (versión + suciedad transitiva) y desencola FIFO */
    GA_Depend(c, b);
    GT_CheckEqI64(t, GA_Fulfill(a, "A1", 2), GA_OK, "fulfill a");
    GT_Check(t, !GA_Pending(a) && GA_Pending(b), "a desencolado, b sigue");
    GT_CheckEqI64(t, (int)GA_Version(a), 1, "fulfill sube versión");
    GT_CheckEqI64(t, GA_Fulfill(b, "B1", 2), GA_OK, "fulfill b");
    GT_CheckEqI64(t, GA_IsDirty(c), 1, "suciedad transitiva del fulfill");
    GT_CheckEqU64(t, GA_Stats()->pendingNow, 0, "cola vacía contable");

    /* cancel: desencola sin publicar */
    GT_CheckEqI64(t, GA_Request(c), GA_OK, "request c");
    GT_CheckEqI64(t, GA_Cancel(c), GA_OK, "cancel c");
    GT_Check(t, !GA_Pending(c), "c desencolado");
    GT_CheckEqI64(t, (int)GA_Version(c), 0, "cancel NO publica");

    /* determinismo: mismo orden de Fulfill = mismas versiones (x2) */
    uint64_t firma[2] = {0, 0};
    for (int run = 0; run < 2; run++) {
        GA_Shutdown();
        GA_Init(&cfg);
        int x = GA_Id("x"), y = GA_Id("y");
        GA_Request(x);
        GA_Request(y);
        GA_Fulfill(y, "Y", 1);
        GA_Fulfill(x, "X", 1);
        firma[run] = (uint64_t)GA_Version(x) * 10 + GA_Version(y);
    }
    GT_CheckEqU64(t, firma[0], firma[1], "mismo orden = mismas versiones");
    GT_CheckEqU64(t, firma[0], 11, "x=1, y=1 (orden determinista)");
    GA_Shutdown();
    return 0;
}

/* ---- fuzz 20k: modelo espejo de refs/pendientes + roundtrip -------------- */

static const char* nombres_fuzz(int i) {
    static const char* N[8] = {"a", "b", "c", "d", "e", "f", "g", "h"};
    return N[i];
}

typedef struct {
    int ids[8];
    uint32_t refs[8];
    uint32_t version[8];
    bool pending[8];
    GA_Handle handle[8]; /* último handle vivo por asset (0 = ninguno) */
    uint8_t buf[BUF_CAP];
    uint32_t nb;
} FuzzCtx;

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    FuzzCtx* c = (FuzzCtx*)ud;
    int idx = (int)(a % 8);
    int id = c->ids[idx];
    switch (caso % 9) {
    case 0: {
        GA_Handle h = GA_Acquire(id);
        if (!h) return 10;
        c->handle[idx] = h;
        c->refs[idx]++;
        break;
    }
    case 1:
        if (c->refs[idx]) {
            if (GA_Release(c->handle[idx]) < 0) return 11;
            c->refs[idx]--;
            if (!c->refs[idx]) c->handle[idx] = 0;
        }
        break;
    case 2: {
        char datos[8] = "v0";
        datos[1] = (char)('0' + (b % 10));
        if (GA_Publish(id, datos, 4) != GA_OK) return 12;
        c->version[idx]++;
        break;
    }
    case 3:
        if (GA_Request(id) != GA_OK) return 13;
        c->pending[idx] = true;
        break;
    case 4:
        if (c->pending[idx]) {
            if (GA_Fulfill(id, "F", 1) != GA_OK) return 14;
            c->pending[idx] = false;
            c->version[idx]++;
        }
        break;
    case 5:
        if (c->pending[idx]) {
            if (GA_Cancel(id) != GA_OK) return 15;
            c->pending[idx] = false;
        }
        break;
    case 6: {
        /* roundtrip EN EL MISMO mundo: serialize -> load (nombres vivos)
         * -> re-serialize byte a byte; versiones exactas del bundle */
        int duo[2] = {c->ids[0], c->ids[7]};
        uint32_t nb = GA_BundleSerialize(duo, 2, c->buf, BUF_CAP);
        if (!nb) return 16;
        if (GA_BundleLoad(c->buf, nb) != 2) return 17;
        uint32_t nb2 = GA_BundleSerialize(duo, 2, c->buf + nb, BUF_CAP - nb);
        if (nb2 != nb || memcmp(c->buf, c->buf + nb, nb) != 0) return 18;
        break;
    }
    case 7:
        if (a % 4 == 0) {
            GA_Shutdown();
            GAConfig cfg = {0};
            GA_Init(&cfg);
            for (int i = 0; i < 8; i++) c->ids[i] = GA_Id(nombres_fuzz(i));
            memset(c->refs, 0, sizeof c->refs);
            memset(c->pending, 0, sizeof c->pending);
            memset(c->version, 0, sizeof c->version);
            memset(c->handle, 0, sizeof c->handle);
        }
        break;
    default:
        if (GA_Depend(c->ids[idx], c->ids[b % 8]) < GA_OK)
            return 19;
        break;
    }
    /* invariantes por iteración: el espejo y el núcleo de acuerdo */
    uint32_t vivas = 0;
    for (int i = 0; i < 8; i++) {
        if (GA_Refs(c->ids[i]) != c->refs[i]) return 1;
        if (GA_Pending(c->ids[i]) != c->pending[i]) return 2;
        if ((uint32_t)GA_Version(c->ids[i]) != c->version[i]) return 3;
        vivas += c->refs[i];
        if (c->handle[i]) {
            uint32_t sz;
            const void* bb = GA_HandleBytes(c->handle[i], &sz);
            if (!bb && c->version[i] > 0 && GA_GetErrorCode() != GA_ERR_STALE)
                return 4; /* publicado y vivo: NULL solo puede ser STALE */
            if (bb && c->version[i] == 0) return 7; /* sin publicar: nada */
        }
    }
    if (GA_Stats()->handlesLive != vivas) return 5;
    uint32_t pend = 0;
    for (int i = 0; i < 8; i++) pend += c->pending[i] ? 1 : 0;
    if (GA_Stats()->pendingNow != pend) return 6;
    return 0;
}

static int fase_fuzz(GTTester* t) {
    GAConfig cfg = {0};
    GA_Init(&cfg);
    FuzzCtx* c = calloc(1, sizeof(FuzzCtx));
    for (int i = 0; i < 8; i++) c->ids[i] = GA_Id(nombres_fuzz(i));
    GA_Publish(c->ids[0], "A", 1);
    c->version[0] = 1;
    GT_Fuzz(t, "gassets-f0-fuzz", 0x67414231u, 20000u, fuzz_op, c);
    /* golden del estado final: bundle de los 8 assets */
    int todos[8];
    for (int i = 0; i < 8; i++) todos[i] = c->ids[i];
    uint32_t nb = GA_BundleSerialize(todos, 8, c->buf, BUF_CAP);
    GT_Check(t, nb > 0, "bundle final del fuzz");
    GT_Golden(t, "../../test/gassets/golden/gab1_fuzz_final_v1.bin", c->buf, nb);
    free(c);
    GA_Shutdown();
    return 0;
}

/* ---- presupuesto (DISENO-F0 §4) ------------------------------------------ */

static int fase_presupuesto(GTTester* t) {
    GAConfig cfg = {0};
    GA_Init(&cfg);
    int ids[64];
    char nombre[32];
    char datos[32];
    for (int i = 0; i < 64; i++) {
        snprintf(nombre, sizeof nombre, "asset_%02d", i);
        ids[i] = GA_Id(nombre);
        snprintf(datos, sizeof datos, "DATOS-%02d", i);
        GA_Publish(ids[i], datos, (uint32_t)strlen(datos) + 1);
        if (i) GA_Depend(ids[i], ids[i - 1]);
    }
    uint8_t buf[BUF_CAP];
    uint32_t nb = GA_BundleSerialize(ids, 64, buf, sizeof buf);
    GT_Check(t, nb > 0, "bundle de 64 assets");

    const int N = 2000;
    double t0 = GT_NowMs();
    for (int i = 0; i < N; i++) GA_BundleSerialize(ids, 64, buf, sizeof buf);
    double serMs = (GT_NowMs() - t0) / N;
#ifdef __SANITIZE_ADDRESS__
    const double factor = 4.0; /* ASan+UBSan -O1: el muro es la
                                  instrumentación, no el núcleo */
#else
    const double factor = 1.0;
#endif
    printf("presupuesto: BundleSerialize 64 assets = %.5f ms (<= %.2f)\n",
           serMs, 0.05 * factor);
    GT_Budget(t, "BundleSerialize 64 assets", serMs, 0.05 * factor);

    t0 = GT_NowMs();
    for (int i = 0; i < N; i++) {
        GA_Shutdown();
        GA_Init(&cfg);
        GA_BundleLoad(buf, nb);
    }
    double loadMs = (GT_NowMs() - t0) / N;
    printf("presupuesto: BundleLoad 64 assets (c/Shutdown+Init) = %.5f ms "
           "(<= %.2f)\n",
           loadMs, 0.10 * factor);
    GT_Budget(t, "BundleLoad 64 assets", loadMs, 0.10 * factor);

    GA_Handle hs[64];
    t0 = GT_NowMs();
    for (int i = 0; i < N; i++) {
        for (int k = 0; k < 64; k++) hs[k] = GA_Acquire(ids[k]);
        for (int k = 0; k < 64; k++) GA_Release(hs[k]);
    }
    double arMs = (GT_NowMs() - t0) / N / 64;
    printf("presupuesto: Acquire+Release = %.7f ms (<= 0.0001)\n", arMs);
    GT_Budget(t, "Acquire/Release", arMs, 0.0001);
    GA_Shutdown();
    return 0;
}

int main(void) {
    GTTester* t = GT_New("gassets-f0");
    fase_refcount(t);
    fase_bundle(t);
    fase_bundle_robusto(t);
    fase_async(t);
    fase_fuzz(t);
    fase_presupuesto(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
