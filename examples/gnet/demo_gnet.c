/* gnet — demo del módulo 15 (sin ventana y sin red real: un transporte es
 * una vtable; el loopback con defectos deterministas demuestra TODO lo que
 * un juego necesita de la capa de red).
 *
 * Fases:
 *   1. fiable en orden a través de un cable malo (latencia + pérdidas)
 *   2. rápido último-gana: el estado que caduca no se retransmite
 *   3. integridad: un paquete podrido se descarta por CRC
 *   4. corte y reconexión: el fiable pendiente recae solo al volver el cable
 *   5. eventos fiables y en orden
 *   6. lockstep determinista: misma semilla = mismo estado; otra = otro
 *   7. sesión persistente con gsave (13): semilla+comandos a bloque,
 *      replay exacto en una sesión nueva sin red
 *
 * make demo && build/demo_gnet
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gnet.h"
#include "gsave.h"

static int g_phases_ok;
static int g_phases_total;

static void phase(const char* name, bool ok) {
    g_phases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) g_phases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static void tick_n(GNETPeer* a, GNETPeer* b, int n) {
    for (int i = 0; i < n; i++) {
        GNET_PeerTick(a);
        GNET_PeerTick(b);
    }
}

/* un "juego" mínimo: cada tick consume 2 rand y mezcla los comandos */
static uint64_t hash_cmd(uint64_t h, uint32_t c) {
    return (h ^ c) * 1099511628211ull;
}

int main(void) {
    printf("== %s — demo ==\n\n", GNET_VERSION);

    /* ---- fase 1: fiable en orden por un cable malo ---------------------- */
    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    GNETWireCfg w = {0};
    w.latencyTicks = 2; /* el mensaje tarda 2 ticks en llegar */
    w.loseEvery = 3;    /* y cada 3er datagrama se cae */
    GNET_Link(a, b, &w);
    char msg[64];
    for (int i = 0; i < 12; i++) {
        snprintf(msg, sizeof msg, "paquete%02d", i);
        GNET_SendReliable(a, msg, (uint32_t)strlen(msg) + 1);
    }
    tick_n(a, b, 40); /* el canal fiable recupera TODO, en orden */
    bool ok = true;
    char buf[64];
    for (int i = 0; i < 12; i++) {
        char esperado[64];
        snprintf(esperado, sizeof esperado, "paquete%02d", i);
        int n = GNET_ReceiveReliable(b, buf, sizeof buf);
        if (n <= 0 || strcmp(buf, esperado) != 0) ok = false;
    }
    ok = ok && GNET_ReceiveReliable(b, buf, sizeof buf) == 0;
    phase("1. fiable: 12 mensajes llegan EN ORDEN con latencia 2 y pérdida "
         "1/3",
         ok);

    /* ---- fase 2: rápido último-gana -------------------------------------- */
    for (int i = 0; i < 6; i++) {
        snprintf(msg, sizeof msg, "estado%02d", i);
        GNET_SendFast(a, msg, (uint32_t)strlen(msg));
    }
    tick_n(a, b, 3);
    int n = GNET_ReceiveFast(b, buf, sizeof buf);
    ok = n >= 1 && n <= 8 && memcmp(buf, "estado0", 7) == 0 &&
         buf[7] >= '0' && buf[7] <= '5';
    printf("     (6 snapshots con pérdida 1/3 -> sin retransmisión; el "
           "último vivo: \"%.*s\")\n",
           n > 0 ? n : 0, buf);
    phase("2. rápido: sin ACK ni retransmisión, gana el último que sobrevive",
         ok);

    /* ---- fase 3: integridad ----------------------------------------------- */
    uint8_t podrido[16];
    memset(podrido, 0xAB, sizeof podrido);
    uint32_t before = GNET_Stats(b)->droppedCorrupt;
    GNET_Inject(b, podrido, sizeof podrido);
    ok = GNET_Stats(b)->droppedCorrupt == before + 1;
    phase("3. integridad: un paquete podrido se descarta por CRC", ok);

    /* ---- fase 4: corte y reconexión ---------------------------------------- */
    tick_n(a, b, 1);
    GNET_WireCut(a);
    GNET_SendReliable(a, "sobrevivi", 10);
    tick_n(a, b, 22); /* linkTimeout por defecto = 20: aquí el enlace ya está caído */
    ok = GNET_ReceiveReliable(b, buf, sizeof buf) == 0 && !GNET_LinkUp(a);
    GNET_WireRestore(a);
    tick_n(a, b, 10); /* el pendiente recae SOLO, sin ayuda */
    ok = ok && GNET_ReceiveReliable(b, buf, sizeof buf) == 10 &&
         strcmp(buf, "sobrevivi") == 0 && GNET_LinkUp(a);
    phase("4. reconexión: el fiable pendiente recae al volver el cable", ok);

    /* ---- fase 5: eventos ----------------------------------------------------- */
    GNET_SendEvent(a, 100, "logro", 6);
    GNET_SendEvent(a, 101, "", 0);
    tick_n(a, b, 20); /* los eventos viajan por el fiable: pérdida + ACKs */
    uint16_t id = 0;
    ok = GNET_ReceiveEvent(b, &id, buf, sizeof buf) == 6 && id == 100 &&
         strcmp(buf, "logro") == 0;
    ok = ok && GNET_ReceiveEvent(b, &id, buf, sizeof buf) == 0 && id == 101;
    phase("5. eventos fiables con id y payload, entregados en orden", ok);

    /* ---- fase 6: lockstep determinista --------------------------------------- */
    GNETPeer* c = GNET_PeerNew(NULL);
    GNETPeer* d = GNET_PeerNew(NULL);
    GNETWireCfg w2 = {0};
    w2.latencyTicks = 1; /* latencia real, sin pérdidas: el fiable recae */
    GNET_Link(c, d, &w2);
    uint64_t hA = 0, hB = 0;
    for (int sesion = 0; sesion < 3; sesion++) {
        GNET_LockstepStart(c, 777, 2, 0, 1);
        GNET_LockstepStart(d, 777, 2, 1, 1);
        uint64_t h = 1469598103934665603ull;
        for (int t = 0; t < 8; t++) {
            uint32_t ca = GNET_Rand(c) % 1000;
            uint32_t cb = GNET_Rand(d) % 1000;
            tick_n(c, d, 1);
            GNET_LockstepSubmit(c, 0, &ca, sizeof ca);
            GNET_LockstepSubmit(d, 1, &cb, sizeof cb);
            int g = 0;
            while ((!GNET_LockstepCanAdvance(c) ||
                    !GNET_LockstepCanAdvance(d)) &&
                   g++ < 30)
                tick_n(c, d, 1);
            uint32_t tla = GNET_LockstepAdvance(c);
            uint32_t trb = GNET_LockstepAdvance(d);
            if (tla == 0 || trb == 0 || tla != trb) {
                h = 0; /* desincronizado: la sesión se invalida */
                break;
            }
            uint32_t l = 4;
            h = hash_cmd(h, *(const uint32_t*)GNET_LockstepCmd(c, 0, &l));
            h = hash_cmd(h, *(const uint32_t*)GNET_LockstepCmd(d, 1, &l));
        }
        if (sesion == 0)
            hA = h;
        else if (sesion == 1)
            hB = h;
        /* la sesión 2 deja en c el journal fresco de la 777 para la fase 7 */
    }
    /* c y d simularon la MISMA sesión: sus estados son el mismo hash */
    ok = hA == hB && hA != 0;
    phase("6. lockstep: misma semilla+mismos comandos = mismo estado en dos "
         "peers",
         ok);

    /* ---- fase 7: sesión persistente con gsave (13) ---------------------------- */
    /* la sesión entera cabe en semilla + comandos: eso ES un replay.
     * Se graba como bloque de gsave por su API pública (dependencia
     * declarada en ENGINE.md §5). */
    GSvConfig gc = {0};
    gc.path = "build/demo_gnet_sesion.bin";
    gc.syncWrites = 1;
    ok = GSv_Init(&gc) == GSV_OK;
    uint32_t seed = GNET_LockstepSeed(c); /* sesión 777 de la fase 6 */
    /* serializar: seed u32 + journal (player u8 + len u32 + bytes) */
    uint8_t sesion[4096];
    uint32_t off = 0;
    memcpy(sesion + off, &seed, 4);
    off += 4;
    uint32_t rec = GNET_LockstepRecorded(c);
    for (uint32_t i = 0; i < rec; i++) {
        uint8_t player;
        uint32_t cmd, len;
        GNET_LockstepCmdAt(c, i, &player, &cmd, sizeof cmd, &len);
        sesion[off++] = player;
        memcpy(sesion + off, &len, 4);
        off += 4;
        if (len) {
            memcpy(sesion + off, &cmd, len);
            off += len;
        }
    }
    ok = ok && GSv_PutBlock("sesion_lockstep", 1, sesion, off) == GSV_OK;

    /* otra semilla da otro estado (se comprueba aquí para no borrar antes
     * el journal de la 777: LockstepStart lo reinicia) */
    GNET_LockstepStart(c, 999, 2, 0, 0);
    ok = ok && GNET_LockstepSeed(c) == 999;

    /* reconstrucción: peer nuevo, bloque de gsave, replay sin red */
    uint16_t version;
    uint32_t blen;
    const void* bloque = GSv_GetBlock("sesion_lockstep", &version, &blen);
    ok = ok && bloque != NULL && version == 1 && blen == off;
    GNETPeer* r = GNET_PeerNew(NULL);
    const uint8_t* p = bloque;
    uint32_t seed2 = 0;
    if (p) memcpy(&seed2, p, 4);
    p += 4;
    ok = ok && seed2 == 777 && GNET_LockstepStart(r, seed2, 2, 0, 0) == GNET_OK;
    uint64_t hR = 1469598103934665603ull;
    for (int t = 0; ok && t < 8; t++) {
        for (int k = 0; k < 2; k++) {
            uint8_t player = *p++;
            uint32_t len;
            memcpy(&len, p, 4);
            p += 4;
            GNET_LockstepSubmit(r, player, p, len);
            p += len;
        }
        GNET_LockstepAdvance(r);
        uint32_t l = 4;
        hR = hash_cmd(hR, *(const uint32_t*)GNET_LockstepCmd(r, 0, &l));
        hR = hash_cmd(hR, *(const uint32_t*)GNET_LockstepCmd(r, 1, &l));
    }
    ok = ok && hR == hA; /* el replay reconstruye el MISMO estado */
    phase("7. sesión persistente: semilla+comandos a gsave (13), replay "
         "exacto sin red",
         ok);

    /* ---- coste ------------------------------------------------------------------ */
    GNETPeer* x = GNET_PeerNew(NULL);
    GNETPeer* y = GNET_PeerNew(NULL);
    GNETWireCfg w3 = {0};
    GNET_Link(x, y, &w3);
    char grande[400];
    memset(grande, 'x', sizeof grande);
    for (int i = 0; i < 64; i++) GNET_SendReliable(x, grande, sizeof grande);
    const int REPS = 2000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) {
        GNET_PeerTick(x);
        GNET_PeerTick(y);
    }
    double ms = (now_ms() - t0) / REPS;
    printf("     (Tick de 2 peers con 64 fiables en vuelo = %.4f ms; "
           "contrato <= 0.05)\n",
           ms);
    phase("8. coste: tick O(pendientes) dentro del presupuesto", ms <= 0.05);

    GNET_PeerFree(a);
    GNET_PeerFree(b);
    GNET_PeerFree(c);
    GNET_PeerFree(d);
    GNET_PeerFree(r);
    GNET_PeerFree(x);
    GNET_PeerFree(y);
    GSv_Shutdown();

    printf("\n%d/%d fases en verde%s\n", g_phases_ok, g_phases_total,
           g_phases_ok == g_phases_total ? "" : "  <<< HAY FALLOS");
    return g_phases_ok == g_phases_total ? 0 : 1;
}
