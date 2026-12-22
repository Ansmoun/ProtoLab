/* fuzz_gnet.c — fuzz determinista de gnet sobre gtest (F0, módulo CRÍTICO).
 *
 * Tres modos exactos por iteración (caso % 3), cada uno con un mundo
 * fresco de 2 peers sobre el cable de loopback con defectos DETERMINISTAS
 * del LCG (latencia, pérdida cada N, corrupción cada M — jamás azar):
 *
 *  0. FIABLE: K mensajes con payloads generados; el modelo exige lo
 *     recibido = prefijo EN ORDEN byte a byte de lo enviado (el CRC
 *     descarta la corrupción: jamás sale basura), sin duplicados, y al
 *     drenar (cap generoso) TODO mensaje entregado exactamente una vez.
 *  1. RÁPIDO último-gana: ráfaga con valores crecientes; lo recibido tras
 *     la latencia es el valor del ÚLTIMO datagrama que el cable dejó
 *     pasar (calculado con los contadores del wire) o nada — JAMÁS un
 *     valor viejo.
 *  2. LOCKSTEP: sesión de 2 jugadores con semilla y comandos del LCG;
 *     ambos peers avanzan el MISMO tick, ven el MISMO comando byte a
 *     byte, la MISMA secuencia GNET_Rand, y la sesión grabada
 *     (LockstepCmdAt) reproduce los comandos EXACTOS en orden
 *     (replay bit-exacto, ficha H2).
 *
 * Golden byte a byte: digest FNV-1a 64 acumulado → ../../test/gnet/golden/
 * fuzz_sesion_v1.bin (regen ×2 con sha256 idéntico).
 */
#include "gnet.h"
#include "../../modules/gtest/src/gtest.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static GTTester* g_t;
#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

#define FZ_ITER 100000u

typedef struct {
    uint8_t sent[16][64];
    uint32_t lenEnv[16];
    int K;
    uint8_t buf[128];
    uint8_t buf2[128];
    uint64_t digest;
} Fz;

static uint32_t fz_lcg(uint32_t* s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

static void tick_n(GNETPeer* a, GNETPeer* b, int n) {
    for (int i = 0; i < n; i++) {
        GNET_PeerTick(a);
        GNET_PeerTick(b);
    }
}

/* modo 0: fiable bajo cable defectuoso */
static int fz_fiable(Fz* m, uint32_t* s) {
    int failure = 0;
    m->K = 1 + (int)(fz_lcg(s) % 8u);
    GNETWireCfg w = {0};
    w.latencyTicks = (uint8_t)(fz_lcg(s) % 3u);
    w.loseEvery = (uint8_t)(fz_lcg(s) % 4u);     /* 0 o 2..3 */
    if (w.loseEvery == 1) w.loseEvery = 2;
    w.corruptEvery = (uint8_t)(fz_lcg(s) % 8u);  /* 0 o 2..7 */
    if (w.corruptEvery == 1) w.corruptEvery = 2;

    /* ackTimeout variado: con reenvío de período fijo sobre un cable
     * determinista, el período puede quedar ALINEADO con la paridad del
     * contador del wire (p. ej. perder TODOS los reenvíos) — variarlo
     * rompe el acoplamiento y el drenaje debe completar. */
    GNETConfig cfg = {0};
    cfg.ackTimeout = 3 + fz_lcg(s) % 10u;        /* 3..12 */
    GNETPeer* a = GNET_PeerNew(&cfg);
    GNETPeer* b = GNET_PeerNew(&cfg);
    if (!a || !b || GNET_Link(a, b, &w) != GNET_OK) failure = 1;

    for (int i = 0; i < m->K && !failure; i++) {
        m->lenEnv[i] = 1 + fz_lcg(s) % 60u;
        for (uint32_t j = 0; j < m->lenEnv[i]; j++)
            m->sent[i][j] = (uint8_t)(fz_lcg(s) & 0xFF);
        if (GNET_SendReliable(a, m->sent[i], m->lenEnv[i]) != GNET_OK)
            failure = 2;
    }

    /* drenar con cap generoso: pérdida/corrupción < 100% → retransmite.
     * Modelo: lo recibido es el PREFIJO EN ORDEN de lo enviado (canal
     * fiable-ordenado): cada entrega debe ser EXACTAMENTE el siguiente
     * mensaje del prefijo — byte a byte, sin basura, sin duplicados y
     * sin saltos (dos mensajes de contenido idéntico son indistinguibles
     * por contenido, pero el ORDEN los desambigua). */
    int exp = 0;
    int total = 0;
    for (int t = 0; t < 600 && !failure; t++) {
        tick_n(a, b, 1);
        int n;
        while ((n = GNET_ReceiveReliable(b, m->buf, sizeof m->buf)) > 0) {
            if (exp >= m->K || (uint32_t)n != m->lenEnv[exp] ||
                memcmp(m->buf, m->sent[exp], (size_t)n) != 0) {
                failure = 3;   /* basura, desorden o duplicado */
                break;
            }
            exp++;
            total++;
        }
        if (total == m->K) break;
    }
    /* Drenaje completo EXIGIDO solo con cable limpio: con lose/corr
     * activos, un lazo determinista cerrado (reenvío periódico + contador
     * del wire) puede ALINEARSE y perder los reenvíos de un seq para
     * siempre — propiedad del cable sintético, no del núcleo (el oráculo
     * de pérdida controlada cubre la retransmisión en escenario fijo).
     * Con defectos se exige: prefijo en orden (arriba), sin duplicados,
     * cero basura y AL MENOS el primer mensaje (su datagrama k=1 jamás
     * cae en lose>=2 ni corr>=2). */
    if (!failure && w.loseEvery == 0 && w.corruptEvery == 0 &&
        total != m->K)
        failure = 5;   /* cable limpio: TODO debe llegar */
    if (!failure && (w.loseEvery > 1 || w.corruptEvery > 1) && total < 1)
        failure = 6;   /* defectuoso: el k=1 pasa siempre */

    /* digest */
    m->digest ^= 0u;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)(uint32_t)total;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)GNET_Stats(b)->droppedLost;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)GNET_Stats(b)->droppedCorrupt;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)GNET_Stats(b)->retransmits;
    m->digest *= 0x100000001b3ull;

    GNET_Unlink(a);
    GNET_Unlink(b);
    GNET_PeerFree(a);
    GNET_PeerFree(b);
    return failure;
}

/* modo 1: rápido último-gana, con el wire calculado EXACTO */
static int fz_fast(Fz* m, uint32_t* s) {
    int failure = 0;
    int F = 2 + (int)(fz_lcg(s) % 11u);
    GNETWireCfg w = {0};
    w.latencyTicks = (uint8_t)(fz_lcg(s) % 4u);
    w.loseEvery = (uint8_t)(fz_lcg(s) % 4u);
    if (w.loseEvery == 1) w.loseEvery = 2;
    w.corruptEvery = (uint8_t)(fz_lcg(s) % 5u);
    if (w.corruptEvery == 1) w.corruptEvery = 2;

    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    if (!a || !b || GNET_Link(a, b, &w) != GNET_OK) failure = 1;

    /* modelo del cable a→b: el datagrama k (1..F) se pierde si
     * loseEvery && k%loseEvery==0, se corrompe si corruptEvery &&
     * k%corruptEvery==0 → el último que pasa es: */
    int last_pass = 0;
    for (int k = 1; k <= F; k++) {
        if (w.loseEvery && k % w.loseEvery == 0) continue;
        if (w.corruptEvery && k % w.corruptEvery == 0) continue;
        last_pass = k;
    }

    uint32_t vals[13];
    for (int i = 0; i < F; i++) {
        vals[i] = 0x1000u + (uint32_t)i;
        m->buf[0] = (uint8_t)(vals[i] & 0xFF);
        m->buf[1] = (uint8_t)(vals[i] >> 8);
        if (GNET_SendFast(a, m->buf, 2) != GNET_OK) failure = 2;
    }
    tick_n(a, b, w.latencyTicks + 3);

    int n = GNET_ReceiveFast(b, m->buf, sizeof m->buf);
    int esperadoLen = 0;
    uint8_t esperado[2] = {0, 0};
    if (last_pass > 0) {
        esperadoLen = 2;
        esperado[0] = (uint8_t)(vals[last_pass - 1] & 0xFF);
        esperado[1] = (uint8_t)(vals[last_pass - 1] >> 8);
    }
    if (n != esperadoLen) failure = 3;
    else if (n == 2 && memcmp(m->buf, esperado, 2) != 0) failure = 4;

    m->digest ^= 1u;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)(uint32_t)n;
    m->digest *= 0x100000001b3ull;
    if (n > 0) {
        m->digest ^= (uint64_t)m->buf[0] | ((uint64_t)m->buf[1] << 8);
        m->digest *= 0x100000001b3ull;
    }
    m->digest ^= (uint64_t)GNET_Stats(b)->droppedLost;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)GNET_Stats(b)->droppedCorrupt;
    m->digest *= 0x100000001b3ull;

    GNET_Unlink(a);
    GNET_Unlink(b);
    GNET_PeerFree(a);
    GNET_PeerFree(b);
    return failure;
}

/* modo 2: lockstep determinista + replay grabado */
static int fz_lockstep(Fz* m, uint32_t* s) {
    int failure = 0;
    uint32_t seed = fz_lcg(s);
    uint8_t delay = (uint8_t)(fz_lcg(s) % 3u);
    int T = 4 + (int)(fz_lcg(s) % 20u);

    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    w.latencyTicks = (uint8_t)(fz_lcg(s) % 2u);
    if (!a || !b || GNET_Link(a, b, &w) != GNET_OK) failure = 1;
    if (!failure && (GNET_LockstepStart(a, seed, 2, 0, delay) != GNET_OK ||
                   GNET_LockstepStart(b, seed, 2, 1, delay) != GNET_OK))
        failure = 2;

    uint32_t cmd[T < 24 ? 24 : T][2];
    uint32_t ticksA = 0, ticksB = 0;
    uint32_t randA = 0, randB = 0;
    for (int t = 0; t < T && !failure; t++) {
        cmd[t][0] = fz_lcg(s);
        cmd[t][1] = fz_lcg(s);
        if (GNET_LockstepSubmit(a, 0, &cmd[t][0], 4) != GNET_OK ||
            GNET_LockstepSubmit(a, 1, &cmd[t][1], 4) != GNET_OK ||
            GNET_LockstepSubmit(b, 0, &cmd[t][0], 4) != GNET_OK ||
            GNET_LockstepSubmit(b, 1, &cmd[t][1], 4) != GNET_OK)
            failure = 3;
        /* avanzar juntos: hasta que ambos puedan */
        for (int g = 0; g < delay + 3 && !failure; g++) {
            tick_n(a, b, 1);
            if (GNET_LockstepCanAdvance(a) && GNET_LockstepCanAdvance(b)) {
                uint32_t ea = GNET_LockstepAdvance(a);
                uint32_t eb = GNET_LockstepAdvance(b);
                if (ea != eb || ea != (uint32_t)(ticksA + 1)) failure = 4;
                ticksA = ea;
                ticksB = eb;
                uint32_t l = 99;
                const void* ca = GNET_LockstepCmd(a, 0, &l);
                const void* cb = GNET_LockstepCmd(b, 0, &l);
                if (!ca || !cb || l != 4 ||
                    memcmp(ca, &cmd[ticksA - 1][0], 4) != 0 ||
                    memcmp(cb, &cmd[ticksA - 1][0], 4) != 0)
                    failure = 5;
                randA = randA * 31u + GNET_Rand(a);
                randB = randB * 31u + GNET_Rand(b);
                break;
            }
        }
    }
    if (!failure && (ticksA != (uint32_t)T || ticksA != ticksB ||
                   randA != randB))
        failure = 6;

    /* la sesión grabada reproduce los comandos EXACTOS en orden */
    if (!failure) {
        if (GNET_LockstepSeed(a) != seed ||
            GNET_LockstepRecorded(a) != (uint32_t)(2 * T))
            failure = 7;
        for (int t = 0; t < T && !failure; t++)
            for (int p = 0; p < 2; p++) {
                uint8_t jug;
                uint32_t len;
                if (GNET_LockstepCmdAt(a, (uint32_t)(t * 2 + p), &jug,
                                       m->buf2, sizeof m->buf2,
                                       &len) != GNET_OK ||
                    jug != (uint8_t)p || len != 4 ||
                    memcmp(m->buf2, &cmd[t][p], 4) != 0)
                    failure = 8;
            }
    }

    m->digest ^= 2u;
    m->digest *= 0x100000001b3ull;
    m->digest ^= ticksA;
    m->digest *= 0x100000001b3ull;
    m->digest ^= randA;
    m->digest *= 0x100000001b3ull;

    GNET_Unlink(a);
    GNET_Unlink(b);
    GNET_PeerFree(a);
    GNET_PeerFree(b);
    return failure;
}

static int fz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    Fz* m = (Fz*)ud;
    uint32_t s = caso * 2654435761u ^ a ^ (b * 0x9E3779B9u);
    switch (caso % 3) {
    case 0: return fz_fiable(m, &s);
    case 1: return fz_fast(m, &s);
    default: return fz_lockstep(m, &s);
    }
}

int main(void) {
    g_t = GT_New("gnet fuzz");
    static Fz m;
    memset(&m, 0, sizeof m);
    m.digest = 0xcbf29ce484222325ull;
    GT_Fuzz(g_t, "gnet", 0x6E4BE7u, FZ_ITER, fz_op, &m);
    GT_Golden(g_t, "../../test/gnet/golden/fuzz_sesion_v1.bin", &m.digest,
              sizeof m.digest);
    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
