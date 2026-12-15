/* gnet — verificación de fragmentación sobre el canal fiable (receta de
 * capa de proyecto, README "payloads mayores se fragmentan").
 *
 * NO forma parte del oráculo headless: es la receta convertida a código
 * verificado, con dependencia CERO (solo gnet). El núcleo no fragmenta:
 * la capa de proyecto parte el payload en trozos <= maxMsg con una
 * cabecera (id, idx, total, len) y reensambla del otro lado. El canal
 * fiable es ordenado, así que los fragmentos llegan en orden.
 *
 * Uso: make fragmenta
 */
#define _POSIX_C_SOURCE 199309L

#include <stdint.h>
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
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);     \
        }                                                              \
    } while (0)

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
static uint32_t enviar_fragmentado(GNETPeer* p, uint16_t id,
                                   const uint8_t* data, uint32_t len) {
    uint16_t total = (uint16_t)((len + FRAG_PAYLOAD - 1) / FRAG_PAYLOAD);
    for (uint16_t i = 0; i < total; i++) {
        uint32_t off = (uint32_t)i * FRAG_PAYLOAD;
        uint16_t trozo = (len - off) > FRAG_PAYLOAD ? FRAG_PAYLOAD
                                                    : (uint16_t)(len - off);
        uint8_t paquete[MAX_MSG];
        paquete[0] = 0; /* REL_APP: esto es payload de aplicación */
        put_u16(paquete + 1, id);
        put_u16(paquete + 3, i);
        put_u16(paquete + 5, total);
        put_u16(paquete + 7, trozo);
        memcpy(paquete + HDR, data + off, trozo);
        if (GNET_SendReliable(p, paquete, (uint32_t)HDR + trozo) != GNET_OK)
            return i; /* presupuesto fiable agotado: honesto */
    }
    return total;
}

int main(void) {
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
    static uint8_t origen[1500];
    for (uint32_t i = 0; i < sizeof origen; i++)
        origen[i] = (uint8_t)(i * 7 + 3);

    CHECK(enviar_fragmentado(a, 10, origen, FRAG_PAYLOAD) == 1);
    CHECK(enviar_fragmentado(a, 11, origen, FRAG_PAYLOAD + 1) == 2);
    CHECK(enviar_fragmentado(a, 12, origen, sizeof origen) == 3);

    tick_n(a, b, 1);

    /* reensamblado en el receptor: cabecera + trozos EN ORDEN (el canal
     * fiable lo garantiza); al completar cada payload, verificación. La
     * entrega progresa por ticks: drenar y tacar hasta completar. */
    static uint8_t ensamblado[sizeof origen];
    uint16_t curId = 0, curIdx = 0, curTotal = 0;
    uint32_t recibidos = 0;
    for (int ronda = 0; ronda < 12 && recibidos < 6; ronda++) {
        for (;;) {
            uint8_t paquete[MAX_MSG];
            int n = GNET_ReceiveReliable(b, paquete, sizeof paquete);
            if (n <= 0) break;
            CHECK(n >= HDR);
            CHECK(paquete[0] == 0); /* REL_APP */
            uint16_t id = get_u16(paquete + 1);
            uint16_t idx = get_u16(paquete + 3);
            uint16_t total = get_u16(paquete + 5);
            uint16_t len = get_u16(paquete + 7);
            CHECK(len <= FRAG_PAYLOAD);
            if (id != curId) { /* payload nuevo: empieza en 0 */
                CHECK(idx == 0);
                curId = id;
                curIdx = 0;
                curTotal = total;
            }
            CHECK(id == curId && idx == curIdx && total == curTotal);
            memcpy(ensamblado + (uint32_t)idx * FRAG_PAYLOAD, paquete + HDR,
                   len);
            curIdx++;
            recibidos++;
            if (curIdx == curTotal) { /* payload completo: byte a byte */
                uint32_t esperadoLen = curId == 10 ? FRAG_PAYLOAD
                                       : curId == 11 ? FRAG_PAYLOAD + 1
                                                     : sizeof origen;
                if (memcmp(ensamblado, origen, esperadoLen) != 0) {
                    uint32_t k = 0;
                    while (k < esperadoLen && ensamblado[k] == origen[k]) k++;
                    printf("     payload %u DIFIERE en byte %u/%u "
                           "(got %u want %u)\n",
                           (unsigned)curId, (unsigned)k,
                           (unsigned)esperadoLen,
                           (unsigned)ensamblado[k], (unsigned)origen[k]);
                    g_fail++; /* contado a mano: diagnóstico */
                } else {
                    g_pass++;
                }
                memset(ensamblado, 0, sizeof ensamblado);
            }
        }
        tick_n(a, b, 1);
    }
    CHECK(recibidos == 6); /* 1 + 2 + 3 fragmentos */
    CHECK(GNET_ReceiveReliable(b, (uint8_t*)ensamblado, 1) == 0); /* nada más */

    GNET_Unlink(a);
    GNET_Unlink(b);
    GNET_PeerFree(a);
    GNET_PeerFree(b);

    printf("fragmentación: %d/%d checks ok\n", g_pass, g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
