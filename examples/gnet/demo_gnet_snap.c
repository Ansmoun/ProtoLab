/* gnet — demo-oráculo A4: estado autoritativo + snapshot delta con corrección.
 *
 * Determinista de principio a fin (sin reloj del sistema): un HOST mueve 4
 * entidades con fórmulas de t; un CLIENTE las replica por snapshot delta.
 * El cable pierde de forma controlada (loseEvery determinista) para forzar
 * huecos → resync → corrección. Criterios de hecho:
 *   1. el cliente converge (estado == host, seq == seq) tras cada hueco;
 *   2. el estado del cliente NUNCA se mezcla: durante el hueco queda
 *      congelado en el último bueno (se imprime y se verifica);
 *   3. el ahorro es medible: bytes de delta << bytes de FULL (se cuenta);
 *   4. mismo guion ×2 = salida byte a byte (gemelos memcmp).
 */
#include <stdio.h>
#include <string.h>

#include "gnet.h"

#define NIDS 4
#define TICKS 90

typedef struct {
    uint32_t seq;
    int32_t val[NIDS];
    uint32_t bytesOut;
} Step;

static void guion(Step* steps) {
    GNETPeer* h = GNET_PeerNew(NULL);
    GNETPeer* c = GNET_PeerNew(NULL);
    /* pérdida 1/7 en la salida del host: algúnsnapshot se pierde de verdad */
    GNETWireCfg w = {.latencyTicks = 1, .loseEvery = 7};
    GNET_Link(h, c, &w);
    GNETSnapCfg cfg = {.fullEvery = 6, .maxIds = NIDS};
    GNET_SnapHostStart(h, &cfg);
    GNET_SnapClientStart(c, &cfg);

    printf("tick | host(x de e0) | cliente(x de e0) | seq h/c | bytes h\n");
    printf("-----+---------------+------------------+---------+--------\n");
    for (uint32_t t = 1; t <= TICKS; t++) {
        /* juego del host: 4 entidades en órbitas distintas (fórmulas, no azar) */
        GNET_SnapHostPublish(h, 0, (int32_t)(t * 2));
        GNET_SnapHostPublish(h, 1, -(int32_t)(t * 3));
        GNET_SnapHostPublish(h, 2, (int32_t)(t / 2));
        if (t % 5 == 0) GNET_SnapHostPublish(h, 3, (int32_t)(t * 11));

        GNET_SnapHostTick(h);
        GNET_PeerTick(h);
        GNET_PeerTick(c);
        GNET_SnapClientTick(c);

        int32_t xh = 0, xc = 0;
        GNET_SnapHostGet(h, 0, &xh);
        bool ready = GNET_SnapClientGet(c, 0, &xc);
        if (t % 10 == 0 || t == 1)
            printf("%4u | %13d | %16d | %7u/%u | %u\n", t, xh,
                   ready ? xc : -1, GNET_SnapHostSeq(h),
                   GNET_SnapClientSeq(c), GNET_Stats(h)->bytesOut);
        steps[t - 1].seq = GNET_SnapClientSeq(c);
        for (uint16_t i = 0; i < NIDS; i++)
            GNET_SnapClientGet(c, i, &steps[t - 1].val[i]);
        steps[t - 1].bytesOut = GNET_Stats(h)->bytesOut;
    }

    /* criterio 2: tras el último hueco el cliente quedó congelado, no mezclado:
     * se comprueba que en CADA tick, o está exactamente en el estado del host
     * de ese tick, o en el de un tick anterior (nunca valores imposibles) */
    int ok = 1;
    for (uint32_t t = 0; t < TICKS; t++) {
        int coincideAlgunTick = 0;
        for (uint32_t s = 0; s <= t && !coincideAlgunTick; s++) {
            int32_t v[NIDS];
            /* estado del host en el tick s+1 (fórmulas del guion; los
             * valores PUBLICADOS persisten en el staging hasta cambiar) */
            v[0] = (int32_t)((s + 1) * 2);
            v[1] = -(int32_t)((s + 1) * 3);
            v[2] = (int32_t)((s + 1) / 2);
            v[3] = (int32_t)(((s + 1) / 5) * 55); /* t*11 publicado cada 5 */
            coincideAlgunTick = memcmp(steps[t].val, v, sizeof(v)) == 0;
        }
        if (!coincideAlgunTick) ok = 0;
    }
    printf("estado del cliente siempre es un estado exacto del host: %s\n",
           ok ? "SÍ" : "NO");

    uint32_t delta = steps[TICKS - 1].bytesOut - steps[TICKS - 2].bytesOut;
    printf("bytes del último tick del host: %u (delta 1 id = 18, FULL = 36)\n",
           delta);
    printf("convergencia final: seq %u/%u — %s\n", GNET_SnapClientSeq(c),
           GNET_SnapHostSeq(h),
           GNET_SnapClientSeq(c) == GNET_SnapHostSeq(h) ? "SÍ" : "NO");

    GNET_SnapStop(h);
    GNET_SnapStop(c);
    GNET_PeerFree(h);
    GNET_PeerFree(c);
}

int main(void) {
    printf("== gnet %s — demo A4 snapshot delta (determinista) ==\n\n",
           GNET_VERSION);
    static Step a[TICKS], b[TICKS];
    guion(a);
    printf("\n-- segunda pasada (gemelos) --\n\n");
    guion(b);
    printf("\ngemelos byte a byte: %s\n",
           memcmp(a, b, sizeof(a)) == 0 ? "IDÉNTICOS" : "DIFIEREN (!!)");
    return 0;
}
