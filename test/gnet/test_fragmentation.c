/* gnet — verificación de fragmentación sobre el canal fiable (receta de
 * capa de proyecto, README "payloads mayores se fragmentan").
 *
 * NO forma parte del oráculo headless: es la receta convertida a código
 * verificado, con dependencia CERO (solo gnet). El núcleo no fragmentation:
 * la capa de proyecto parte el payload en trozos <= maxMsg con una
 * cabecera (id, idx, total, len) y reensambla del otro lado. El canal
 * fiable es ordenado, así que los fragmentos llegan en orden.
 *
 * Uso: make fragmentation
 */
#define _POSIX_C_SOURCE 199309L

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "gnet.h"
#include "../../modules/gtest/src/gtest.h"

static GTTester* g_t;

#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

#define MAX_MSG 512 /* defecto del núcleo */
/* Cabecera de la capa de proyecto: el PRIMER byte del body es REL_APP (0):
 * sin él, un id 1/2 colisiona con los marcadores internos del protocolo
 * (REL_LSCMD/REL_EVT) y el núcleo descarta el paquete como "evento miente".
 * Luego: id u16 + idx u16 + total u16 + len u16. */
#define HDR 9
#define FRAG_PAYLOAD (MAX_MSG - HDR)

static void tick_n(GNETPeer* a, GNETPeer* b, int n) {
    for (int i = 0; i < n; i++) {
        GNET_PeerTick(a);
        GNET_PeerTick(b);
    }
}

/* transporte loopback por vtable (el núcleo no sabe qué es el cable) */
static void eco_send(void* ctx, const uint8_t* data, uint32_t len) {
    GNET_Inject((GNETPeer*)ctx, data, len);
}

/* cabecita little-endian de la capa de proyecto */
static void put_u16(uint8_t* p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

static uint16_t get_u16(const uint8_t* p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

/* envía un payload arbitrario troceado; devuelve fragmentos emitidos */
static uint32_t send_fragmented(GNETPeer* p, uint16_t id,
                                   const uint8_t* data, uint32_t len) {
    uint16_t total = (uint16_t)((len + FRAG_PAYLOAD - 1) / FRAG_PAYLOAD);
    for (uint16_t i = 0; i < total; i++) {
        uint32_t off = (uint32_t)i * FRAG_PAYLOAD;
        uint16_t trozo = (len - off) > FRAG_PAYLOAD ? FRAG_PAYLOAD
                                                    : (uint16_t)(len - off);
        uint8_t package[MAX_MSG];
        package[0] = 0; /* REL_APP: esto es payload de aplicación */
        put_u16(package + 1, id);
        put_u16(package + 3, i);
        put_u16(package + 5, total);
        put_u16(package + 7, trozo);
        memcpy(package + HDR, data + off, trozo);
        if (GNET_SendReliable(p, package, (uint32_t)HDR + trozo) != GNET_OK)
            return i; /* presupuesto fiable agotado: honesto */
    }
    return total;
}

int main(void) {
    g_t = GT_New("gnet fragmentation");
    printf("fragmentación sobre el canal fiable (receta de proyecto):\n");

    GNETPeer* a = GNET_PeerNew(NULL);
    GNETPeer* b = GNET_PeerNew(NULL);
    CHECK(a && b);
    GNETTransport ta = {b, eco_send};
    GNETTransport tb = {a, eco_send};
    GNET_SetTransport(a, ta);
    GNET_SetTransport(b, tb);
    CHECK(GNET_LinkUp(a) && GNET_LinkUp(b));

    /* tres payloads: justo un fragmento, justo dos, y uno grande impar */
    static uint8_t origin[1500];
    for (uint32_t i = 0; i < sizeof origin; i++)
        origin[i] = (uint8_t)(i * 7 + 3);

    CHECK(send_fragmented(a, 10, origin, FRAG_PAYLOAD) == 1);
    CHECK(send_fragmented(a, 11, origin, FRAG_PAYLOAD + 1) == 2);
    CHECK(send_fragmented(a, 12, origin, sizeof origin) == 3);

    tick_n(a, b, 1);

    /* reensamblado en el receptor: cabecera + trozos EN ORDEN (el canal
     * fiable lo garantiza); al completar cada payload, verificación. La
     * entrega progresa por ticks: drenar y tacar hasta completar. */
    static uint8_t ensamblado[sizeof origin];
    uint16_t curId = 0, curIdx = 0, curTotal = 0;
    uint32_t received = 0;
    for (int round = 0; round < 12 && received < 6; round++) {
        for (;;) {
            uint8_t package[MAX_MSG];
            int n = GNET_ReceiveReliable(b, package, sizeof package);
            if (n <= 0) break;
            CHECK(n >= HDR);
            CHECK(package[0] == 0); /* REL_APP */
            uint16_t id = get_u16(package + 1);
            uint16_t idx = get_u16(package + 3);
            uint16_t total = get_u16(package + 5);
            uint16_t len = get_u16(package + 7);
            CHECK(len <= FRAG_PAYLOAD);
            if (id != curId) { /* payload nuevo: empieza en 0 */
                CHECK(idx == 0);
                curId = id;
                curIdx = 0;
                curTotal = total;
            }
            CHECK(id == curId && idx == curIdx && total == curTotal);
            memcpy(ensamblado + (uint32_t)idx * FRAG_PAYLOAD, package + HDR,
                   len);
            curIdx++;
            received++;
            if (curIdx == curTotal) { /* payload completo: byte a byte */
                uint32_t esperadoLen = curId == 10 ? FRAG_PAYLOAD
                                       : curId == 11 ? FRAG_PAYLOAD + 1
                                                     : sizeof origin;
                int ok = memcmp(ensamblado, origin, esperadoLen) == 0;
                if (!ok) {
                    uint32_t k = 0;
                    while (k < esperadoLen && ensamblado[k] == origin[k]) k++;
                    printf("     payload %u DIFIERE en byte %u/%u "
                           "(got %u want %u)\n",
                           (unsigned)curId, (unsigned)k,
                           (unsigned)esperadoLen,
                           (unsigned)ensamblado[k], (unsigned)origin[k]);
                }
                GT_Check(g_t, ok, "payload fragmentado íntegro");
                memset(ensamblado, 0, sizeof ensamblado);
            }
        }
        tick_n(a, b, 1);
    }
    CHECK(received == 6); /* 1 + 2 + 3 fragmentos */
    CHECK(GNET_ReceiveReliable(b, (uint8_t*)ensamblado, 1) == 0); /* nada más */

    GNET_Unlink(a);
    GNET_Unlink(b);
    GNET_PeerFree(a);
    GNET_PeerFree(b);

    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
