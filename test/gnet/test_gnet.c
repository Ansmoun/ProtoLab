/* gnet — ORÁCULO del módulo 15 (F0: bajo gtest).
 *
 * Todo determinista: las pérdidas y la corrupción del cable son contadores,
 * no azar. Cobertura: ciclo de vida, presupuesto, fiable con ACK y
 * retransmisión, rápido último-gana, integridad CRC, corte/reconexión,
 * eventos, lockstep determinista (misma semilla + mismos comandos = mismos
 * números), transporte custom y presupuesto de coste (GT_Budget).
 */
#include "gnet.h"
#include "../../modules/gtest/src/gtest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GTTester* g_t;

#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

static void tick_n(GNETPeer* a, GNETPeer* b, int n) {
    for (int i = 0; i < n; i++) {
        GNET_PeerTick(a);
        GNET_PeerTick(b);
    }
}

static void test_ciclo(void) {
    GNETPeer* huerfano = GNET_PeerNew(NULL);
    CHECK(huerfano != NULL);
    GNETConfig cfg = {0};
    cfg.maxMsg = 100;
    GNETPeer* p = GNET_PeerNew(&cfg);
    CHECK(p != NULL);
    CHECK(GNET_SendReliable(NULL, "x", 1) == GNET_ERR_ARG);
    CHECK(GNET_SendReliable(p, "x", 0) == GNET_ERR_ARG);
    CHECK(GNET_SendReliable(p, "x", 101) == GNET_ERR_ARG);
    CHECK(GNET_SendReliable(p, "x", 1) == GNET_ERR_LINK); /* sin cable */
    GNET_PeerFree(p);
    GNET_PeerFree(NULL);

    /* presupuesto: pendientes agotados = FULL honesto, sin colgarse */
    GNETConfig c2 = {0};
    c2.maxPending = 2;
    c2.maxQueued = 8;
    GNETPeer* a = GNET_PeerNew(&c2);
    GNETPeer* b = GNET_PeerNew(&c2);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(a, b, &w) == GNET_OK);
    CHECK(GNET_Link(a, a, &w) == GNET_ERR_ARG);
    CHECK(GNET_SendReliable(a, "1", 1) == GNET_OK);
    CHECK(GNET_SendReliable(a, "2", 1) == GNET_OK);
    CHECK(GNET_SendReliable(a, "3", 1) == GNET_ERR_FULL);
    tick_n(a, b, 1);
    char buf[64];
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 1 && buf[0] == '1');
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 1 && buf[0] == '2');
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 0);
    tick_n(a, b, 2); /* los ACK de b vuelven a a y liberan los pendientes */
    /* cap menor que el mensaje: el mensaje ESPERA (no se pierde) */
    CHECK(GNET_SendReliable(a, "12345", 5) == GNET_OK);
    tick_n(a, b, 1);
    CHECK(GNET_ReceiveReliable(b, buf, 2) == -1);
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 5);
    GNET_PeerFree(a);
    GNET_PeerFree(b);
    GNET_PeerFree(huerfano);
}

static void test_fiable_y_rapido(void) {
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(a, b, &w) == GNET_OK);
    CHECK(GNET_LinkUp(a) && GNET_LinkUp(b));

    /* fiable en orden, varios seguidos */
    char msg[64];
    for (int i = 0; i < 5; i++) {
        snprintf(msg, sizeof msg, "msg%d", i);
        CHECK(GNET_SendReliable(a, msg, (uint32_t)strlen(msg) + 1) ==
              GNET_OK);
    }
    tick_n(a, b, 1);
    for (int i = 0; i < 5; i++) {
        char esperado[64];
        snprintf(esperado, sizeof esperado, "msg%d", i);
        char buf[64];
        int n = GNET_ReceiveReliable(b, buf, sizeof buf);
        CHECK(n > 0 && strcmp(buf, esperado) == 0);
    }
    CHECK(GNET_ReceiveReliable(b, msg, sizeof msg) == 0);

    /* rápido: último gana (solo el 3 sobrevive) */
    CHECK(GNET_SendFast(a, "snap1", 5) == GNET_OK);
    CHECK(GNET_SendFast(a, "snap2", 5) == GNET_OK);
    CHECK(GNET_SendFast(a, "snap3", 5) == GNET_OK);
    tick_n(a, b, 1);
    char buf[64];
    int n = GNET_ReceiveFast(b, buf, sizeof buf);
    CHECK(n == 5 && memcmp(buf, "snap3", 5) == 0);
    CHECK(GNET_ReceiveFast(b, buf, sizeof buf) == 0);

    GNET_PeerFree(a);
    GNET_PeerFree(b);
}

static void test_perdida_y_retransmision(void) {
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    /* el 2º datagrama que sale de a se cae (determinista) */
    GNETWireCfg w = {0};
    w.loseEvery = 2;
    CHECK(GNET_Link(a, b, &w) == GNET_OK);

    CHECK(GNET_SendReliable(a, "AAAA", 4) == GNET_OK);
    CHECK(GNET_SendReliable(a, "BBBB", 4) == GNET_OK);
    tick_n(a, b, 1);
    char buf[64];
    /* AAAA llegó (1º no cae); BBBB se perdió y NO hay entrega desordenada */
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 4);
    CHECK(memcmp(buf, "AAAA", 4) == 0);
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 0);

    /* sin avanzar el timeout no hay retransmisión: sigue sin llegar */
    tick_n(a, b, 3);
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 0);

    /* al pasar el timeout (8 ticks), retransmite y llega */
    tick_n(a, b, 8);
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 4);
    CHECK(memcmp(buf, "BBBB", 4) == 0);
    const GNETStats* st = GNET_Stats(a);
    CHECK(st->retransmits >= 1);
    CHECK(st->droppedLost >= 1);

    /* integridad: inyectar un paquete con CRC podrido se descarta */
    uint8_t basura[16];
    memset(basura, 0xAB, sizeof basura);
    uint32_t antes = GNET_Stats(b)->droppedCorrupt;
    GNET_Inject(b, basura, sizeof basura);
    CHECK(GNET_Stats(b)->droppedCorrupt == antes + 1);

    GNET_PeerFree(a);
    GNET_PeerFree(b);
}

static void test_corte_y_reconexion(void) {
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(a, b, &w) == GNET_OK);
    tick_n(a, b, 1);

    GNET_WireCut(a);
    CHECK(GNET_SendReliable(a, "durante", 8) == GNET_OK);
    tick_n(a, b, 12);
    char buf[64];
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 0); /* no llegó */
    CHECK(GNET_SendReliable(b, "respuesta", 10) == GNET_OK);
    tick_n(a, b, 1);
    CHECK(GNET_ReceiveReliable(a, buf, sizeof buf) == 0); /* el corte también
                                                             entra */
    tick_n(a, b, 30); /* sin noticias: el enlace se cae en a */
    CHECK(!GNET_LinkUp(a));

    GNET_WireRestore(a);
    /* el fiable pendiente se retransmite SOLO cuando el cable vuelve */
    tick_n(a, b, 10);
    int n = GNET_ReceiveReliable(b, buf, sizeof buf);
    CHECK(n == 8 && strcmp(buf, "durante") == 0);
    CHECK(GNET_LinkUp(a)); /* el ping vuelve a dar noticias */
    /* y la respuesta de b, enviada durante el corte, también recae */
    tick_n(a, b, 10);
    CHECK(GNET_ReceiveReliable(a, buf, sizeof buf) == 10);

    GNET_PeerFree(a);
    GNET_PeerFree(b);
}

static void test_eventos(void) {
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(a, b, &w) == GNET_OK);
    CHECK(GNET_SendEvent(a, 7, "hola", 5) == GNET_OK);
    CHECK(GNET_SendEvent(a, 9, "", 0) == GNET_OK);
    tick_n(a, b, 1);
    uint16_t id = 0;
    char buf[64];
    CHECK(GNET_ReceiveEvent(b, &id, buf, sizeof buf) == 5 && id == 7 &&
          strcmp(buf, "hola") == 0);
    CHECK(GNET_ReceiveEvent(b, &id, buf, sizeof buf) == 0 && id == 9);
    CHECK(GNET_ReceiveEvent(b, &id, buf, sizeof buf) == 0);
    GNET_PeerFree(a);
    GNET_PeerFree(b);
}

/* lockstep: dos peers, 2 jugadores, semilla compartida; el "juego" de la
 * prueba es acumular GNET_Rand + comandos en un hash */
static uint64_t simular(GNETPeer* local, GNETPeer* remoto, uint32_t seed,
                        int nTicks) {
    uint64_t hash = 1469598103934665603ull;
    GNET_LockstepStart(local, seed, 2, 0, 1);
    GNET_LockstepStart(remoto, seed, 2, 1, 1);
    for (int t = 0; t < nTicks; t++) {
        uint32_t cmdLocal = GNET_Rand(local) % 1000; /* el juego decide */
        uint32_t cmdRemoto = GNET_Rand(remoto) % 1000;
        tick_n(local, remoto, 1); /* los pings/delay corren */
        GNET_LockstepSubmit(local, 0, &cmdLocal, sizeof cmdLocal);
        GNET_LockstepSubmit(remoto, 1, &cmdRemoto, sizeof cmdRemoto);
        /* los comandos viajan por el canal fiable */
        tick_n(local, remoto, 2);
        int guardia = 0;
        while ((!GNET_LockstepCanAdvance(local) ||
                !GNET_LockstepCanAdvance(remoto)) &&
               guardia++ < 20)
            tick_n(local, remoto, 1);
        uint32_t tl = GNET_LockstepAdvance(local);
        uint32_t tr = GNET_LockstepAdvance(remoto);
        if (tl == 0 || tr == 0 || tl != tr) return 0; /* desincronizado */
        uint32_t cl = 9999, cr = 9999;
        uint32_t ll = 4, lr = 4;
        memcpy(&cl, GNET_LockstepCmd(local, 0, &ll), 4);
        memcpy(&cr, GNET_LockstepCmd(remoto, 1, &lr), 4);
        hash = (hash ^ cl) * 1099511628211ull;
        hash = (hash ^ cr) * 1099511628211ull;
    }
    return hash;
}

static void test_lockstep(void) {
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(a, b, &w) == GNET_OK);

    CHECK(GNET_LockstepStart(a, 42, 0, 0, 0) == GNET_ERR_ARG);
    CHECK(GNET_LockstepStart(a, 42, 2, 5, 0) == GNET_ERR_ARG);

    uint64_t h1 = simular(a, b, 1234, 10);
    CHECK(h1 != 0);

    /* MISMA semilla + MISMOS comandos = MISMO estado (determinismo) */
    uint64_t h2 = simular(a, b, 1234, 10);
    CHECK(h1 == h2);

    /* la sesión grabada permite replay EXACTO sin red: semilla + comandos
     * de la primera sesión en una sesión local de 1 jugador */
    GNETPeer* r = GNET_PeerNew(NULL);
    uint32_t seed = GNET_LockstepSeed(a);
    CHECK(seed == 1234);
    CHECK(GNET_LockstepRecorded(a) == 20); /* 10 ticks x 2 jugadores */
    CHECK(GNET_LockstepStart(r, seed, 2, 0, 0) == GNET_OK);
    uint8_t jugador;
    uint32_t cmd, len;
    uint64_t hr = 1469598103934665603ull;
    for (uint32_t t = 0; t < 10; t++) {
        /* el diario guarda los 2 comandos de cada tick en orden */
        CHECK(GNET_LockstepCmdAt(a, t * 2, &jugador, &cmd, sizeof cmd,
                                 &len) == GNET_OK);
        CHECK(jugador == 0 && len == 4);
        CHECK(GNET_LockstepSubmit(r, jugador, &cmd, len) == GNET_OK);
        CHECK(GNET_LockstepCmdAt(a, t * 2 + 1, &jugador, &cmd, sizeof cmd,
                                 &len) == GNET_OK);
        CHECK(jugador == 1 && len == 4);
        CHECK(GNET_LockstepSubmit(r, jugador, &cmd, len) == GNET_OK);
        CHECK(GNET_LockstepAdvance(r) == t + 1);
        /* el hash se acumula tras CADA avance: los slots del tick en curso
         * guardan el tick recién ejecutado */
        uint32_t cl = 9999, cr = 9999, l = 4;
        memcpy(&cl, GNET_LockstepCmd(r, 0, &l), 4);
        memcpy(&cr, GNET_LockstepCmd(r, 1, &l), 4);
        hr = (hr ^ cl) * 1099511628211ull;
        hr = (hr ^ cr) * 1099511628211ull;
    }
    CHECK(hr == h1); /* el replay reconstruye el MISMO estado */

    /* otra semilla = otro estado */
    uint64_t h3 = simular(a, b, 4321, 10);
    CHECK(h3 != h1);

    /* presupuesto: doble submit del mismo jugador en el mismo tick = FULL */
    CHECK(GNET_LockstepStart(r, 1, 2, 0, 0) == GNET_OK);
    uint32_t c = 1;
    CHECK(GNET_LockstepSubmit(r, 0, &c, 4) == GNET_OK);
    CHECK(GNET_LockstepSubmit(r, 0, &c, 4) == GNET_ERR_FULL);
    CHECK(!GNET_LockstepCanAdvance(r)); /* falta el jugador 1 */

    GNET_PeerFree(a);
    GNET_PeerFree(b);
    GNET_PeerFree(r);
}

static void test_coste(void) {
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(a, b, &w) == GNET_OK);
    char grande[400];
    memset(grande, 'x', sizeof grande);
    /* 64 fiables en vuelo (presupuesto por defecto) */
    for (int i = 0; i < 64; i++)
        CHECK(GNET_SendReliable(a, grande, sizeof grande) == GNET_OK);
    const int REPS = 2000;
    tick_n(a, b, 1); /* calentar */
    double t0 = GT_NowMs();
    for (int i = 0; i < REPS; i++) {
        GNET_PeerTick(a);
        GNET_PeerTick(b);
    }
    double ms = (GT_NowMs() - t0) / REPS;
    /* Bajo ASan/UBSan (-O1 instrumentado) el presupuesto se certifica a
     * -O2 (método de la casa): el target asan exporta GT_ASAN=1 y aquí
     * solo se REPORTA la medición. */
    if (getenv("GT_ASAN")) {
        printf("coste (ASan, SOLO reporte): Tick 2 peers con 64 fiables = "
               "%.4f ms (certificado a -O2 <= 0.05)\n", ms);
    } else {
        printf("coste: Tick 2 peers con 64 fiables = %.4f ms (<= 0.05)\n", ms);
        GT_Budget(g_t, "Tick 2 peers 64 fiables", ms, 0.05);
    }
    /* todo llegó, en orden, íntegro */
    int n = 0;
    char buf[512];
    while (GNET_ReceiveReliable(b, buf, sizeof buf) > 0) n++;
    CHECK(n == 64);
    GNET_PeerFree(a);
    GNET_PeerFree(b);
}

/* REGRESIÓN F0 (fuzz, semilla 0x6E4BE7): el payload APP viaja ETIQUETADO.
 * Antes del fix, un payload cuyo PRIMER byte era 2 (REL_EVT) se
 * interpretaba como evento: si (elen+5 != blen) se descartaba sin ACK
 * (retransmisión eterna, entrega imposible); si coincidía, se entregaba
 * como evento y jamás por ReceiveReliable. Ahora el tag es explícito y
 * el payload NUNCA se interpreta. */
static void test_regresion_tag(void) {
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    CHECK(GNET_Link(a, b, &w) == GNET_OK);
    uint8_t payload[8] = {2, 0xEE, 0xFF, 0x01, 'x', 'y', 'z', 0x7F};
    CHECK(GNET_SendReliable(a, payload, sizeof payload) == GNET_OK);
    uint8_t payload2[4] = {1, 0x00, 0x02, 0x03}; /* también 1 = REL_LSCMD */
    CHECK(GNET_SendReliable(a, payload2, sizeof payload2) == GNET_OK);
    tick_n(a, b, 3);
    uint8_t buf[32];
    int n = GNET_ReceiveReliable(b, buf, sizeof buf);
    CHECK(n == (int)sizeof payload &&
          memcmp(buf, payload, sizeof payload) == 0);
    n = GNET_ReceiveReliable(b, buf, sizeof buf);
    CHECK(n == (int)sizeof payload2 &&
          memcmp(buf, payload2, sizeof payload2) == 0);
    CHECK(GNET_ReceiveReliable(b, buf, sizeof buf) == 0);
    uint16_t eid = 999;
    CHECK(GNET_ReceiveEvent(b, &eid, buf, sizeof buf) == 0); /* nada-falso */
    GNET_PeerFree(a);
    GNET_PeerFree(b);
}

/* transporte custom por vtable: el núcleo no sabe qué es el cable */
static void custom_send(void* ctx, const uint8_t* data, uint32_t len) {
    GNET_Inject((GNETPeer*)ctx, data, len);
}

static void test_transporte_custom(void) {
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    CHECK(a && b);
    GNETTransport ta = {b, custom_send};
    GNETTransport tb = {a, custom_send};
    GNET_SetTransport(a, ta);
    GNET_SetTransport(b, tb);
    CHECK(GNET_LinkUp(a) && GNET_LinkUp(b));
    CHECK(GNET_SendReliable(a, "hola", 5) == GNET_OK);
    tick_n(a, b, 3);
    uint8_t buf[32];
    int n = GNET_ReceiveReliable(b, buf, sizeof buf);
    CHECK(n == 5 && memcmp(buf, "hola", 5) == 0);

    GNET_Unlink(a);
    GNET_Unlink(b);
    CHECK(!GNET_LinkUp(a));
    CHECK(GNET_SendReliable(a, "x", 1) == GNET_ERR_LINK);
    GNET_PeerFree(a);
    GNET_PeerFree(b);
}

int main(void) {
    g_t = GT_New("gnet oráculo");
    test_ciclo();
    test_fiable_y_rapido();
    test_perdida_y_retransmision();
    test_corte_y_reconexion();
    test_eventos();
    test_lockstep();
    test_regresion_tag();
    test_transporte_custom();
    test_coste();
    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
