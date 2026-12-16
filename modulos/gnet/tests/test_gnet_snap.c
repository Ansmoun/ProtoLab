/* gnet — oráculo A4: estado autoritativo + snapshot delta con corrección.
 *
 * Todo determinista (el cable de loopback no deja de serlo: pérdidas por
 * contador). Cobertura: contrato y presupuestos, convergencia cliente==host,
 * cadencia FULL/DELTA con medida de bytes, hueco por corte → resync →
 * recuperación con estado viejo intacto, resync repetido bajo corte
 * prolongado, y gemelos byte a byte (mismo guion = mismo estado replicado).
 */
#include <stdio.h>
#include <string.h>

#include "gnet.h"

static int g_pass, g_fail;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (cond) {                                                    \
            g_pass++;                                                  \
        } else {                                                       \
            g_fail++;                                                  \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);    \
        }                                                              \
    } while (0)

#define NIDS 8

typedef struct {
    uint32_t seq;
    int32_t val[NIDS];
} SnapPaso;

static void ambos_tick(GNETPeer* h, GNETPeer* c, int n) {
    for (int i = 0; i < n; i++) {
        GNET_SnapHostTick(h);
        GNET_PeerTick(h);
        GNET_PeerTick(c); /* entrega del cable (snapNew) */
        GNET_SnapClientTick(c); /* aplicación en el mismo tick */
    }
}

static bool iguales(GNETPeer* h, GNETPeer* c) {
    for (uint16_t i = 0; i < NIDS; i++) {
        int32_t vh = 0, vc = 0;
        if (!GNET_SnapHostGet(h, i, &vh)) return false;
        if (!GNET_SnapClientGet(c, i, &vc)) return false;
        if (vh != vc) return false;
    }
    return true;
}

static void test_contrato(void) {
    GNETSnapCfg cfg = {0};
    GNETPeer* p = GNET_PeerNew(NULL);
    CHECK(GNET_SnapHostStart(NULL, &cfg) == GNET_ERR_ARG);
    CHECK(GNET_SnapHostStart(p, &cfg) == GNET_OK); /* defectos: 64 ids */
    CHECK(GNET_SnapClientStart(p, &cfg) == GNET_ERR_ARG); /* un rol por peer */
    CHECK(GNET_SnapHostPublish(p, 64, 1) == GNET_ERR_ARG); /* fuera de rango */
    int32_t v = 123;
    CHECK(!GNET_SnapClientGet(p, 0, &v)); /* cliente no iniciado */
    CHECK(GNET_SnapHostGet(p, 0, &v) && v == 0);
    GNET_SnapStop(p);
    GNET_PeerFree(p);

    /* presupuesto: un FULL debe caber en un datagrama */
    GNETConfig c2 = {0};
    c2.maxMsg = 100;
    GNETPeer* q = GNET_PeerNew(&c2);
    GNETSnapCfg malo = {.maxIds = 50}; /* 11 + 6*50 = 311 > 100 */
    CHECK(GNET_SnapHostStart(q, &malo) == GNET_ERR_ARG);
    CHECK(GNET_SnapClientStart(q, &malo) == GNET_ERR_ARG);
    /* frontera exacta: (100-11)/6 = 14 ids caben */
    GNETSnapCfg justo = {.maxIds = 14};
    CHECK(GNET_SnapHostStart(q, &justo) == GNET_OK);
    GNETSnapCfg unoMas = {.maxIds = 15};
    GNETPeer* r = GNET_PeerNew(&c2);
    CHECK(GNET_SnapClientStart(r, &unoMas) == GNET_ERR_ARG);
    GNET_SnapStop(q);
    GNET_SnapStop(r);
    GNET_PeerFree(q);
    GNET_PeerFree(r);
}

static void test_convergencia(void) {
    GNETPeer* h = GNET_PeerNew(NULL);
    GNETPeer* c = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(h, c, &w) == GNET_OK);
    GNETSnapCfg cfg = {.fullEvery = 4, .maxIds = NIDS};
    CHECK(GNET_SnapHostStart(h, &cfg) == GNET_OK);
    CHECK(GNET_SnapClientStart(c, &cfg) == GNET_OK);
    CHECK(!GNET_SnapClientReady(c)); /* sin FULL aún */

    for (uint32_t t = 1; t <= 24; t++) {
        for (uint16_t i = 0; i < NIDS; i++)
            CHECK(GNET_SnapHostPublish(h, i, (int32_t)(t * 10 + i)) == GNET_OK);
        ambos_tick(h, c, 1);
    }
    CHECK(GNET_SnapClientReady(c));
    CHECK(GNET_SnapClientSeq(c) == GNET_SnapHostSeq(h));
    CHECK(iguales(h, c));
    CHECK(GNET_SnapClientGet(c, NIDS, NULL) == false);
    GNET_SnapStop(h);
    GNET_SnapStop(c);
    GNET_PeerFree(h);
    GNET_PeerFree(c);
}

static void test_cadencia_y_delta(void) {
    GNETPeer* h = GNET_PeerNew(NULL);
    GNETPeer* c = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(h, c, &w) == GNET_OK);
    GNETSnapCfg cfg = {.fullEvery = 4, .maxIds = NIDS};
    CHECK(GNET_SnapHostStart(h, &cfg) == GNET_OK);
    CHECK(GNET_SnapClientStart(c, &cfg) == GNET_OK);

    /* arranque: primer tick = FULL inicial (aunque no toque cadencia) */
    for (uint16_t i = 0; i < NIDS; i++) GNET_SnapHostPublish(h, i, (int32_t)i);
    ambos_tick(h, c, 1);
    uint32_t bytesFull = GNET_Stats(h)->bytesOut; /* ping no: tick 1 */
    CHECK(GNET_SnapClientReady(c));
    CHECK(iguales(h, c));

    /* delta de UN id: 12 + 6*1 = 18 bytes en el cable < FULL (12 + 6*8 = 60) */
    for (uint16_t i = 0; i < NIDS; i++) GNET_SnapHostPublish(h, i, (int32_t)i);
    GNET_SnapHostPublish(h, 3, 777);
    uint32_t antes = GNET_Stats(h)->bytesOut;
    GNET_SnapHostTick(h);
    uint32_t bytesDelta = GNET_Stats(h)->bytesOut - antes;
    GNET_PeerTick(h);
    GNET_PeerTick(c);
    GNET_SnapClientTick(c);
    CHECK(bytesDelta == 18);
    CHECK(bytesDelta < bytesFull);
    int32_t v = 0;
    CHECK(GNET_SnapClientGet(c, 3, &v) && v == 777);
    CHECK(GNET_SnapClientGet(c, 5, &v) && v == 5); /* intacto por el delta */

    /* tick sin cambios y sin cadencia (tick 3 de 4): 0 bytes */
    antes = GNET_Stats(h)->bytesOut;
    GNET_SnapHostTick(h);
    CHECK(GNET_Stats(h)->bytesOut == antes);

    GNET_SnapStop(h);
    GNET_SnapStop(c);
    GNET_PeerFree(h);
    GNET_PeerFree(c);
}

static void test_resync(void) {
    GNETPeer* h = GNET_PeerNew(NULL);
    GNETPeer* c = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(h, c, &w) == GNET_OK);
    GNETSnapCfg cfg = {.fullEvery = 8, .maxIds = NIDS};
    CHECK(GNET_SnapHostStart(h, &cfg) == GNET_OK);
    CHECK(GNET_SnapClientStart(c, &cfg) == GNET_OK);

    for (uint16_t i = 0; i < NIDS; i++) GNET_SnapHostPublish(h, i, (int32_t)i);
    ambos_tick(h, c, 2); /* FULL inicial */
    CHECK(GNET_SnapClientReady(c) && iguales(h, c));
    uint32_t seqVieja = GNET_SnapClientSeq(c);
    int32_t viejo5 = 0;
    CHECK(GNET_SnapClientGet(c, 5, &viejo5));

    /* corte: el host no emite ni escucha; el cliente se queda CONGELADO */
    GNET_WireCut(h);
    for (uint16_t i = 0; i < NIDS; i++)
        GNET_SnapHostPublish(h, i, 9999 + (int32_t)i);
    ambos_tick(h, c, 10);
    CHECK(GNET_SnapClientSeq(c) == seqVieja); /* sin aplicar basura */
    int32_t congelado = 0;
    CHECK(GNET_SnapClientGet(c, 5, &congelado) && congelado == viejo5);
    GNET_WireRestore(h);

    /* al volver: los deltas tienen base != aplicado → resync → FULL */
    for (int t = 0; t < 8; t++) {
        for (uint16_t i = 0; i < NIDS; i++)
            GNET_SnapHostPublish(h, i, 500 + (int32_t)i);
        ambos_tick(h, c, 1);
    }
    CHECK(GNET_SnapClientSeq(c) == GNET_SnapHostSeq(h));
    CHECK(iguales(h, c));
    int32_t v = 0;
    CHECK(GNET_SnapClientGet(c, 5, &v) && v == 505);

    GNET_SnapStop(h);
    GNET_SnapStop(c);
    GNET_PeerFree(h);
    GNET_PeerFree(c);
}

static void test_resync_corte_largo(void) {
    GNETPeer* h = GNET_PeerNew(NULL);
    GNETPeer* c = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(h, c, &w) == GNET_OK);
    GNETSnapCfg cfg = {.fullEvery = 4, .maxIds = NIDS};
    CHECK(GNET_SnapHostStart(h, &cfg) == GNET_OK);
    CHECK(GNET_SnapClientStart(c, &cfg) == GNET_OK);
    for (uint16_t i = 0; i < NIDS; i++) GNET_SnapHostPublish(h, i, (int32_t)i);
    ambos_tick(h, c, 2);
    CHECK(GNET_SnapClientReady(c));

    /* corte largo: el resync del cliente también se pierde (el host cortado
     * descarta lo que ENTRA); el cliente repite cada 4 ticks hasta lograrlo */
    GNET_WireCut(h);
    for (uint16_t i = 0; i < NIDS; i++)
        GNET_SnapHostPublish(h, i, 1234 + (int32_t)i);
    ambos_tick(h, c, 20);
    CHECK(GNET_SnapClientReady(c)); /* su estado viejo sigue aplicado */
    GNET_WireRestore(h);
    ambos_tick(h, c, 8);
    CHECK(GNET_SnapClientSeq(c) == GNET_SnapHostSeq(h));
    CHECK(iguales(h, c));
    int32_t v = 0;
    CHECK(GNET_SnapClientGet(c, 0, &v) && v == 1234);

    GNET_SnapStop(h);
    GNET_SnapStop(c);
    GNET_PeerFree(h);
    GNET_PeerFree(c);
}

static void guion(SnapPaso* pasos, int nPasos) {
    GNETPeer* h = GNET_PeerNew(NULL);
    GNETPeer* c = GNET_PeerNew(NULL);
    GNETWireCfg w = {.latencyTicks = 2, .loseEvery = 13};
    CHECK(GNET_Link(h, c, &w) == GNET_OK);
    GNETSnapCfg cfg = {.fullEvery = 5, .maxIds = NIDS};
    CHECK(GNET_SnapHostStart(h, &cfg) == GNET_OK);
    CHECK(GNET_SnapClientStart(c, &cfg) == GNET_OK);
    int paso = 0;
    for (uint32_t t = 1; t <= 120 && paso < nPasos; t++) {
        /* publicación determinista (sin azar: fórmulas de t) */
        GNET_SnapHostPublish(h, 0, (int32_t)(t * 3));
        if (t % 7 == 0) GNET_SnapHostPublish(h, 4, (int32_t)(t * t));
        if (t % 11 == 0) GNET_SnapHostPublish(h, 2, -(int32_t)t);
        ambos_tick(h, c, 1);
        pasos[paso].seq = GNET_SnapClientSeq(c);
        for (uint16_t i = 0; i < NIDS; i++)
            GNET_SnapClientGet(c, i, &pasos[paso].val[i]);
        paso++;
    }
    GNET_SnapStop(h);
    GNET_SnapStop(c);
    GNET_PeerFree(h);
    GNET_PeerFree(c);
}

static void test_gemelos(void) {
    enum { MAX = 120 };
    static SnapPaso a[MAX], b[MAX];
    guion(a, MAX);
    guion(b, MAX);
    CHECK(memcmp(a, b, sizeof(a)) == 0); /* mismo guion = misma réplica */
}

int main(void) {
    printf("== gnet %s — oráculo A4 snapshot ==\n\n", GNET_VERSION);
    test_contrato();
    test_convergencia();
    test_cadencia_y_delta();
    test_resync();
    test_resync_corte_largo();
    test_gemelos();
    printf("\ngnet A4 oráculo: %d pasan, %d fallan\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
