/* gnet — núcleo del módulo 15. Diseño: docs/ENGINE.md.
 *
 * Sin hilos y sin reloj del sistema: el tiempo es el tick lógico del peer.
 * El canal fiable es estrictamente ordenado; la pérdida se recupera por
 * retransmisión del primer no reconocido (rápido, determinista, suficiente
 * para loopback y para latencias FIFO). Presupuestos fijos: cero malloc
 * por tick. Los defectos del cable de loopback son deterministas (contadores,
 * nada de azar): el oráculo reproduce cada pérdida.
 */
#include "gnet.h"

#include <stdlib.h>
#include <string.h>

/* ---------------- CRC32 (integridad, poly estándar) ------------------------ */

static uint32_t crc32(const uint8_t* d, uint32_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < n; i++) {
        c ^= d[i];
        for (int k = 0; k < 8; k++)
            c = (c >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(c & 1)));
    }
    return ~c;
}

/* ---------------- estructura del peer --------------------------------------- */

#define GNET_DEF_PENDING 64
#define GNET_DEF_MSG 512
#define GNET_DEF_CMDCAP 64
#define GNET_DEF_QUEUED 64
#define GNET_DEF_ACKT 8
#define GNET_DEF_LINKT 20
#define GNET_DEF_RECORD 1024
#define GNET_MAX_PLAYERS 8
#define GNET_MAX_EVTS 32

enum { PK_REL = 1, PK_ACK = 2, PK_FAST = 3, PK_EVT = 4, PK_PING = 5,
       PK_PONG = 6, PK_SNAP = 7, PK_SNAPREQ = 8 };
enum { REL_APP = 0, REL_LSCMD = 1, REL_EVT = 2 };

typedef struct {
    uint16_t seq;
    uint32_t len;
    uint32_t sendTick;
    uint32_t timeout;
    uint8_t tries;
    bool inUse;
    uint8_t* data;
} Pend;

typedef struct {
    uint32_t len;
    uint8_t* data;
} Slot;

typedef struct {
    uint16_t id;
    uint32_t len;
    uint8_t* data;
} Evt;

typedef struct {
    uint32_t deliverAt;
    uint32_t len;
    bool corrupt;
    uint8_t* data;
} Dgram;

typedef struct {
    uint8_t player;
    uint32_t len;
    uint8_t* bytes;
} JournalEntry;

struct GNETPeer {
    GNETConfig cfg;
    GNETWireCfg wireCfg;
    uint32_t ticks;
    uint32_t lastNews;
    bool cut;
    bool linked;

    GNETTransport out;
    GNETPeer* loopPeer; /* loopback: el otro extremo */

    /* fiable: envío (pendientes sin ACK) y recepción (ordenado) */
    Pend* pend;
    uint16_t nextSeq;
    uint16_t wantSeq;
    Slot* relIn;
    uint32_t relInCount, relInHead, relInTail;
    /* rápido: último gana */
    Slot fastIn;
    bool fastNew;
    /* snapshot (A4): canal propio último-gana en ambos sentidos */
    Slot snapIn;  /* cliente: snapshot del host */
    bool snapNew;
    Slot snapReq; /* host: petición de resync del cliente */
    bool snapReqNew;
    /* snapshot (A4): estado autoritativo */
    bool snapHost, snapClient;
    GNETSnapCfg snap;
    int32_t* snapState;    /* host: staging del tick en curso */
    int32_t* snapLast;     /* host: último estado emitido */
    uint32_t snapCount;    /* host: ticks publicados */
    uint32_t snapSeq;      /* host: seq del último snapshot emitido */
    uint32_t snapLastSeq;  /* host: seq del estado que refleja snapLast */
    bool snapPendFull;     /* host: resync pedido → próximo tick FULL */
    int32_t* snapApplied;  /* cliente: estado replicado */
    uint32_t snapAppSeq;   /* cliente: seq del último snapshot aplicado */
    bool snapReady;        /* cliente: aplicó al menos un FULL */
    bool snapResync;       /* cliente: hueco detectado, pidiendo FULL */
    uint32_t snapReqAt;    /* cliente: tick para repetir la petición */
    /* eventos fiables */
    Evt* evts;
    uint32_t evtCount, evtHead, evtTail;

    /* cable: datagramas que llegan a ESTE peer */
    Dgram* wire;
    uint32_t wireCount, wireHead, wireTail;
    uint32_t outCount; /* contador determinista de defectos de salida */

    /* lockstep */
    bool lsActive;
    uint32_t lsSeed, lsTick, lsRng;
    uint8_t lsPlayers, lsMy, lsDelayLeft;
    Slot* lsCmd;       /* comandos del tick en curso, por jugador */
    uint8_t lsGotMask;
    JournalEntry* journal;
    uint32_t journalCount;

    GNETStats stats;
    uint32_t rtt;
    uint8_t* scratch;   /* paquete de salida, tamaño maxMsg+72 */
    uint32_t scratchCap;
};

/* ---------------- ciclo de vida --------------------------------------------- */

GNETPeer* GNET_PeerNew(const GNETConfig* cfg) {
    GNETPeer* p = calloc(1, sizeof(GNETPeer));
    if (!p) return NULL;
    p->cfg.maxPending = cfg && cfg->maxPending ? cfg->maxPending
                                               : GNET_DEF_PENDING;
    p->cfg.maxMsg = cfg && cfg->maxMsg ? cfg->maxMsg : GNET_DEF_MSG;
    p->cfg.cmdCap = cfg && cfg->cmdCap ? cfg->cmdCap : GNET_DEF_CMDCAP;
    p->cfg.maxQueued = cfg && cfg->maxQueued ? cfg->maxQueued
                                             : GNET_DEF_QUEUED;
    p->cfg.ackTimeout = cfg && cfg->ackTimeout ? cfg->ackTimeout
                                               : GNET_DEF_ACKT;
    p->cfg.linkTimeout = cfg && cfg->linkTimeout ? cfg->linkTimeout
                                                 : GNET_DEF_LINKT;
    uint32_t mp = p->cfg.maxPending, mm = p->cfg.maxMsg, mq = p->cfg.maxQueued,
             cc = p->cfg.cmdCap;
    p->pend = calloc(mp, sizeof(Pend));
    p->relIn = calloc(mp, sizeof(Slot));
    p->evts = calloc(GNET_MAX_EVTS, sizeof(Evt));
    p->wire = calloc(mq, sizeof(Dgram));
    p->lsCmd = calloc(GNET_MAX_PLAYERS, sizeof(Slot));
    p->journal = calloc(GNET_DEF_RECORD, sizeof(JournalEntry));
    uint32_t pendStride = mm + 8; /* body REL etiquetado: tag+payload o 5+len */
    uint8_t* pendBytes = malloc(mp * pendStride);
    uint8_t* relBytes = malloc(mp * mm);
    uint8_t* evtBytes = malloc(GNET_MAX_EVTS * mm);
    uint8_t* wireBytes = malloc(mq * (mm + 64));
    uint8_t* lsBytes = malloc(GNET_MAX_PLAYERS * cc);
    uint8_t* jrnlBytes = malloc(GNET_DEF_RECORD * (1 + 4 + cc));
    uint8_t* fastBytes = malloc(mm);
    uint8_t* snapInBytes = malloc(mm);
    uint8_t* snapReqBytes = malloc(16);
    uint8_t* scratch = malloc(mm + 72);
    if (!p->pend || !p->relIn || !p->evts || !p->wire || !p->lsCmd ||
        !p->journal || !pendBytes || !relBytes || !evtBytes || !wireBytes ||
        !lsBytes || !jrnlBytes || !fastBytes || !snapInBytes ||
        !snapReqBytes || !scratch) {
        free(p->pend);
        free(p->relIn);
        free(p->evts);
        free(p->wire);
        free(p->lsCmd);
        free(p->journal);
        free(pendBytes);
        free(relBytes);
        free(evtBytes);
        free(wireBytes);
        free(lsBytes);
        free(jrnlBytes);
        free(fastBytes);
        free(snapInBytes);
        free(snapReqBytes);
        free(scratch);
        free(p);
        return NULL;
    }
    p->fastIn.data = fastBytes;
    p->snapIn.data = snapInBytes;
    p->snapReq.data = snapReqBytes;
    p->scratch = scratch;
    p->scratchCap = mm + 72;
    for (uint32_t i = 0; i < mp; i++)
        p->pend[i].data = pendBytes + i * pendStride;
    for (uint32_t i = 0; i < mp; i++) p->relIn[i].data = relBytes + i * mm;
    for (uint32_t i = 0; i < GNET_MAX_EVTS; i++)
        p->evts[i].data = evtBytes + i * mm;
    for (uint32_t i = 0; i < mq; i++)
        p->wire[i].data = wireBytes + i * (mm + 64);
    for (uint32_t i = 0; i < GNET_MAX_PLAYERS; i++)
        p->lsCmd[i].data = lsBytes + i * cc;
    for (uint32_t i = 0; i < GNET_DEF_RECORD; i++)
        p->journal[i].bytes = jrnlBytes + i * (1 + 4 + cc) + 5;
    p->journal[0].bytes -= 5; /* base del bloque completo, para free */
    return p;
}

void GNET_PeerFree(GNETPeer* p) {
    if (!p) return;
    if (p->loopPeer) p->loopPeer->loopPeer = NULL;
    free(p->pend ? p->pend[0].data : NULL);
    free(p->relIn ? p->relIn[0].data : NULL);
    free(p->evts ? p->evts[0].data : NULL);
    free(p->wire ? p->wire[0].data : NULL);
    free(p->lsCmd ? p->lsCmd[0].data : NULL);
    free(p->journal ? p->journal[0].bytes : NULL);
    free(p->scratch);
    free(p->fastIn.data);
    free(p->snapIn.data);
    free(p->snapReq.data);
    free(p->snapState);
    free(p->snapLast);
    free(p->snapApplied);
    free(p->pend);
    free(p->relIn);
    free(p->evts);
    free(p->wire);
    free(p->lsCmd);
    free(p->journal);
    free(p);
}

static void handle_datagram(GNETPeer* p, const uint8_t* d, uint32_t len,
                            bool corrupt);

/* ---------------- cable: emitir un datagrama -------------------------------- */

static void peer_emit(GNETPeer* p, uint8_t* pkt, uint32_t len) {
    p->stats.sent++;
    p->stats.bytesOut += len;
    if (p->cut) return; /* corte: no sale nada */
    p->outCount++;
    if (p->wireCfg.loseEvery && p->outCount % p->wireCfg.loseEvery == 0) {
        p->stats.droppedLost++;
        return;
    }
    /* CRC32 del paquete completo (integridad antes que velocidad) */
    uint32_t crc = crc32(pkt, len);
    memcpy(pkt + len, &crc, 4);
    len += 4;
    GNETPeer* d = p->loopPeer;
    if (d) {
        if (d->wireCount == d->cfg.maxQueued) return; /* cable saturado */
        Dgram* g = &d->wire[d->wireTail];
        memcpy(g->data, pkt, len);
        g->len = len;
        g->deliverAt = d->ticks + p->wireCfg.latencyTicks;
        g->corrupt = p->wireCfg.corruptEvery &&
                     p->outCount % p->wireCfg.corruptEvery == 0;
        d->wireTail = (d->wireTail + 1) % d->cfg.maxQueued;
        d->wireCount++;
    } else if (p->out.send) {
        p->out.send(p->out.ctx, pkt, len);
    }
}

static uint8_t* put16(uint8_t* q, uint16_t v) {
    q[0] = (uint8_t)v;
    q[1] = (uint8_t)(v >> 8);
    return q + 2;
}

static uint8_t* put32(uint8_t* q, uint32_t v) {
    q[0] = (uint8_t)v;
    q[1] = (uint8_t)(v >> 8);
    q[2] = (uint8_t)(v >> 16);
    q[3] = (uint8_t)(v >> 24);
    return q + 4;
}

/* ---------------- envío ------------------------------------------------------ */

GNETResult GNET_SendReliable(GNETPeer* p, const void* data, uint32_t len) {
    if (!p || !data || len == 0 || len > p->cfg.maxMsg) return GNET_ERR_ARG;
    if (!p->linked) return GNET_ERR_LINK;
    Pend* s = NULL;
    for (uint32_t i = 0; i < p->cfg.maxPending; i++)
        if (!p->pend[i].inUse) {
            s = &p->pend[i];
            break;
        }
    if (!s) return GNET_ERR_FULL;
    s->seq = p->nextSeq++;
    s->len = len + 1; /* body etiquetado: [REL_APP][payload] */
    s->data[0] = REL_APP;
    memcpy(s->data + 1, data, len);
    s->sendTick = p->ticks;
    s->timeout = p->cfg.ackTimeout + (s->seq & 7);
    s->tries = 1;
    s->inUse = true;
    uint8_t* pkt = p->scratch;
    uint8_t* q = pkt;
    *q++ = PK_REL;
    q = put16(q, s->seq);
    q = put16(q, (uint16_t)(len + 1));
    *q++ = REL_APP;
    memcpy(q, data, len);
    q += len;
    peer_emit(p, pkt, (uint32_t)(q - pkt));
    return GNET_OK;
}

GNETResult GNET_SendFast(GNETPeer* p, const void* data, uint32_t len) {
    if (!p || (len > 0 && !data) || len > p->cfg.maxMsg)
        return GNET_ERR_ARG;
    if (!p->linked) return GNET_ERR_LINK;
    uint8_t* pkt = p->scratch;
    uint8_t* q = pkt;
    *q++ = PK_FAST;
    q = put16(q, (uint16_t)len);
    if (len) memcpy(q, data, len);
    q += len;
    peer_emit(p, pkt, (uint32_t)(q - pkt));
    return GNET_OK;
}

GNETResult GNET_SendEvent(GNETPeer* p, uint16_t eventId, const void* data,
                          uint32_t len) {
    if (!p || (len > 0 && !data) || len > p->cfg.maxMsg)
        return GNET_ERR_ARG;
    if (!p->linked) return GNET_ERR_LINK;
    /* los eventos viajan por el canal fiable (ordenados, retransmitidos):
     * payload REL = [kind 2][eventId u16][len u16][bytes] */
    uint8_t* pkt = p->scratch;
    uint8_t* q = pkt;
    *q++ = PK_REL;
    q = put16(q, p->nextSeq++);
    uint16_t body = 5 + len;
    q = put16(q, body);
    *q++ = REL_EVT;
    q = put16(q, eventId);
    q = put16(q, (uint16_t)len);
    if (len) memcpy(q, data, len);
    q += len;
    Pend* s = NULL;
    for (uint32_t i = 0; i < p->cfg.maxPending; i++)
        if (!p->pend[i].inUse) {
            s = &p->pend[i];
            break;
        }
    if (!s) return GNET_ERR_FULL;
    s->seq = (uint16_t)(p->nextSeq - 1);
    s->len = body;
    memcpy(s->data, pkt + 5, body);
    s->sendTick = p->ticks;
    s->timeout = p->cfg.ackTimeout + (s->seq & 7);
    s->tries = 1;
    s->inUse = true;
    peer_emit(p, pkt, (uint32_t)(q - pkt));
    return GNET_OK;
}

/* ---------------- lockstep ---------------------------------------------------- */

static GNETResult ls_send_cmd(GNETPeer* p, uint8_t player, uint32_t tick,
                              const void* cmd, uint32_t len) {
    /* los comandos de lockstep viajan por el canal fiable:
     * payload REL = [kind 1][tick u32][player u8][len u16][bytes] */
    uint8_t* pkt = p->scratch;
    uint8_t* q = pkt;
    *q++ = PK_REL;
    q = put16(q, p->nextSeq++);
    uint16_t body = 8 + len;
    q = put16(q, body);
    *q++ = REL_LSCMD;
    q = put32(q, tick);
    *q++ = player;
    q = put16(q, (uint16_t)len);
    if (len) memcpy(q, cmd, len);
    q += len;
    /* reserva pendiente igual que SendReliable */
    Pend* s = NULL;
    for (uint32_t i = 0; i < p->cfg.maxPending; i++)
        if (!p->pend[i].inUse) {
            s = &p->pend[i];
            break;
        }
    if (!s) return GNET_ERR_FULL;
    s->seq = (uint16_t)(p->nextSeq - 1);
    s->len = body;
    memcpy(s->data, pkt + 5, body);
    s->sendTick = p->ticks;
    s->timeout = p->cfg.ackTimeout + (s->seq & 7);
    s->tries = 1;
    s->inUse = true;
    peer_emit(p, pkt, (uint32_t)(q - pkt));
    return GNET_OK;
}

GNETResult GNET_LockstepStart(GNETPeer* p, uint32_t seed, uint8_t players,
                              uint8_t myPlayer, uint8_t delay) {
    if (!p || players == 0 || players > GNET_MAX_PLAYERS ||
        myPlayer >= players || delay > 32)
        return GNET_ERR_ARG;
    p->lsActive = true;
    p->lsSeed = seed;
    p->lsRng = seed ? seed : 0x9E3779B9u;
    p->lsTick = 0;
    p->lsPlayers = players;
    p->lsMy = myPlayer;
    p->lsDelayLeft = delay;
    p->lsGotMask = 0;
    p->journalCount = 0;
    return GNET_OK;
}

GNETResult GNET_LockstepSubmit(GNETPeer* p, uint8_t player, const void* cmd,
                               uint32_t len) {
    if (!p || !p->lsActive || player >= p->lsPlayers ||
        (len > 0 && !cmd) || len > p->cfg.cmdCap)
        return GNET_ERR_ARG;
    if (p->lsGotMask & (1u << player)) return GNET_ERR_FULL;
    if (len) memcpy(p->lsCmd[player].data, cmd, len);
    p->lsCmd[player].len = len;
    p->lsGotMask |= (uint8_t)(1u << player);
    if (player == p->lsMy && p->loopPeer)
        return ls_send_cmd(p, player, p->lsTick, cmd, len);
    return GNET_OK;
}

bool GNET_LockstepCanAdvance(const GNETPeer* p) {
    if (!p || !p->lsActive || p->lsDelayLeft > 0) return false;
    uint8_t mask = (uint8_t)((1u << p->lsPlayers) - 1);
    return p->lsGotMask == mask;
}

uint32_t GNET_LockstepAdvance(GNETPeer* p) {
    if (!GNET_LockstepCanAdvance(p)) return 0;
    /* grabar la sesión: seed + comandos en orden = replay exacto */
    if (p->journalCount < GNET_DEF_RECORD) {
        for (uint8_t pl = 0; pl < p->lsPlayers; pl++) {
            JournalEntry* e = &p->journal[p->journalCount];
            e->player = pl;
            e->len = p->lsCmd[pl].len;
            if (e->len) memcpy(e->bytes, p->lsCmd[pl].data, e->len);
            p->journalCount++;
        }
    }
    p->lsTick++;
    p->lsGotMask = 0;
    return p->lsTick; /* ticks ejecutados; 0 = no se avanzó */
}

const void* GNET_LockstepCmd(const GNETPeer* p, uint8_t player,
                             uint32_t* len) {
    if (!p || !p->lsActive || player >= p->lsPlayers) return NULL;
    if (len) *len = p->lsCmd[player].len;
    return p->lsCmd[player].data;
}

uint32_t GNET_Rand(GNETPeer* p) {
    if (!p) return 0;
    uint32_t x = p->lsRng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    p->lsRng = x;
    return x;
}

uint32_t GNET_LockstepSeed(const GNETPeer* p) {
    return p ? p->lsSeed : 0;
}

uint32_t GNET_LockstepRecorded(const GNETPeer* p) {
    return p ? p->journalCount : 0;
}

GNETResult GNET_LockstepCmdAt(const GNETPeer* p, uint32_t i, uint8_t* player,
                              void* buf, uint32_t cap, uint32_t* len) {
    if (!p || i >= p->journalCount || !player || !len) return GNET_ERR_ARG;
    const JournalEntry* e = &p->journal[i];
    *player = e->player;
    *len = e->len;
    if (e->len) {
        if (!buf || cap < e->len) return GNET_ERR_FULL;
        memcpy(buf, e->bytes, e->len);
    }
    return GNET_OK;
}

/* ---------------- transporte ------------------------------------------------ */

void GNET_SetTransport(GNETPeer* p, GNETTransport t) {
    if (!p) return;
    p->out = t;
    p->loopPeer = NULL;
    p->linked = true;
}

void GNET_Inject(GNETPeer* p, const uint8_t* data, uint32_t len) {
    if (!p || !data || len < 5) return;
    handle_datagram(p, data, len, false);
}

GNETResult GNET_Link(GNETPeer* a, GNETPeer* b, const GNETWireCfg* wire) {
    if (!a || !b || a == b) return GNET_ERR_ARG;
    GNETWireCfg w = wire ? *wire : (GNETWireCfg){0};
    a->loopPeer = b;
    b->loopPeer = a;
    a->wireCfg = w;
    b->wireCfg = w;
    a->linked = true;
    b->linked = true;
    a->lastNews = a->ticks;
    b->lastNews = b->ticks;
    return GNET_OK;
}

void GNET_Unlink(GNETPeer* p) {
    if (!p) return;
    if (p->loopPeer) {
        p->loopPeer->loopPeer = NULL;
        p->loopPeer->linked = false;
    }
    p->loopPeer = NULL;
    p->linked = false;
}

void GNET_WireCut(GNETPeer* p) {
    if (p) p->cut = true;
}

void GNET_WireRestore(GNETPeer* p) {
    if (p) p->cut = false;
}

bool GNET_LinkUp(const GNETPeer* p) {
    if (!p || !p->linked) return false;
    return p->ticks - p->lastNews <= p->cfg.linkTimeout;
}

/* ---------------- recepción ---------------------------------------------------- */

static void handle_datagram(GNETPeer* p, const uint8_t* d, uint32_t len,
                            bool corrupt) {
    if (len < 5) return;
    if (corrupt) {
        /* el cable dañó el paquete: el receptor lo descarta por CRC
         * (el oráculo además inyecta paquetes dañados de verdad) */
        p->stats.droppedCorrupt++;
        return;
    }
    uint32_t crc;
    memcpy(&crc, d + len - 4, 4);
    if (crc32(d, len - 4) != crc) {
        p->stats.droppedCorrupt++;
        return;
    }
    p->lastNews = p->ticks;
    p->stats.bytesIn += len;
    uint8_t type = d[0];
    const uint8_t* b = d + 1;
    switch (type) {
        case PK_REL: {
            if (len < 9) return;
            uint16_t seq = (uint16_t)(b[0] | (b[1] << 8));
            uint16_t blen = (uint16_t)(b[2] | (b[3] << 8));
            const uint8_t* body = b + 4;
            if ((uint32_t)blen + 9 > len) return; /* paquete mentiroso */
            if (seq == p->wantSeq) {
                bool aceptado = true;
                if (blen >= 1 && body[0] == REL_APP) {
                    /* APP etiquetado: el payload NUNCA se interpreta */
                    if (p->relInCount < p->cfg.maxPending) {
                        Slot* s = &p->relIn[p->relInTail];
                        memcpy(s->data, body + 1, blen - 1);
                        s->len = blen - 1;
                        p->relInTail =
                            (p->relInTail + 1) % p->cfg.maxPending;
                        p->relInCount++;
                    } else {
                        aceptado = false; /* sin hueco: retransmite */
                    }
                } else if (blen >= 9 && body[0] == REL_LSCMD &&
                           p->lsActive) {
                    uint32_t tick = body[1] | (body[2] << 8) |
                                    ((uint32_t)body[3] << 16) |
                                    ((uint32_t)body[4] << 24);
                    uint8_t player = body[5];
                    uint16_t clen = (uint16_t)(body[6] | (body[7] << 8));
                    if (tick == p->lsTick && player < p->lsPlayers &&
                        !(p->lsGotMask & (1u << player))) {
                        if (clen) memcpy(p->lsCmd[player].data, body + 8, clen);
                        p->lsCmd[player].len = clen;
                        p->lsGotMask |= (uint8_t)(1u << player);
                    }
                    /* un comando de un tick FUTURO no se reconoce: si el
                     * receptor aún no llegó a ese tick, el emisor debe
                     * retransmitir cuando él alcance (si no, deadlock) */
                    aceptado = tick <= p->lsTick;
                } else if (blen >= 4 && body[0] == REL_EVT) {
                    uint16_t eid = body[1] | (body[2] << 8);
                    uint16_t elen = (uint16_t)(body[3] | (body[4] << 8));
                    if ((uint32_t)elen + 5 != blen) return; /* miente */
                    if (p->evtCount >= GNET_MAX_EVTS) {
                        aceptado = false; /* sin hueco: el emisor retransmite */
                    } else {
                        Evt* e = &p->evts[p->evtTail];
                        e->id = eid;
                        e->len = elen;
                        if (elen) memcpy(e->data, body + 5, elen);
                        p->evtTail = (p->evtTail + 1) % GNET_MAX_EVTS;
                        p->evtCount++;
                    }
                }
                /* tag desconocido: se ignora sin ACK (paquete mentiroso) */
                if (aceptado) {
                    p->wantSeq++;
                    uint8_t ack[9];
                    ack[0] = PK_ACK;
                    put32(ack + 1, p->wantSeq);
                    peer_emit(p, ack, 5);
                }
            } else if ((uint16_t)(seq - p->wantSeq) > 0x8000u) {
                /* duplicado viejo: re-ACK para que el emisor no espere */
                uint8_t ack[9];
                ack[0] = PK_ACK;
                put32(ack + 1, p->wantSeq);
                peer_emit(p, ack, 5);
            }
            /* seq futuro: se ignora sin ACK; la retransmisión lo cubre */
            break;
        }
        case PK_ACK: {
            if (len < 9) return;
            uint32_t acked = b[0] | (b[1] << 8) | ((uint32_t)b[2] << 16) |
                             ((uint32_t)b[3] << 24);
            for (uint32_t i = 0; i < p->cfg.maxPending; i++)
                if (p->pend[i].inUse &&
                    (uint16_t)(p->pend[i].seq - acked) > 0x8000u)
                    p->pend[i].inUse = false;
            break;
        }
        case PK_FAST:
            if (len < 7) return;
            p->fastIn.len = (uint16_t)(b[0] | (b[1] << 8));
            memcpy(p->fastIn.data, b + 2, p->fastIn.len);
            p->fastNew = true; /* último gana: sobreescribe */
            break;
        case PK_EVT: {
            if (len < 9) return;
            if (p->evtCount >= GNET_MAX_EVTS) {
                p->stats.droppedLost++; /* desborde honesto */
                return;
            }
            Evt* e = &p->evts[p->evtTail];
            e->id = (uint16_t)(b[0] | (b[1] << 8));
            e->len = (uint16_t)(b[2] | (b[3] << 8));
            memcpy(e->data, b + 4, e->len);
            p->evtTail = (p->evtTail + 1) % GNET_MAX_EVTS;
            p->evtCount++;
            break;
        }
        case PK_SNAP: {
            if (len < 6) return;
            uint32_t blen = len - 5;
            if (blen > p->cfg.maxMsg) return;
            memcpy(p->snapIn.data, d + 1, blen);
            p->snapIn.len = blen;
            p->snapNew = true; /* último gana: el estado que caduca no se acumula */
            break;
        }
        case PK_SNAPREQ: {
            if (len < 9) return;
            uint32_t blen = len - 5;
            memcpy(p->snapReq.data, d + 1, blen);
            p->snapReq.len = blen;
            p->snapReqNew = true; /* último gana: una petición viva basta */
            break;
        }
        case PK_PING:
            if (len < 9) return;
            {
                uint32_t t = b[0] | (b[1] << 8) | ((uint32_t)b[2] << 16) |
                             ((uint32_t)b[3] << 24);
                uint8_t* pong = p->scratch;
                pong[0] = PK_PONG;
                put32(pong + 1, t);
                peer_emit(p, pong, 9);
            }
            break;
        case PK_PONG:
            if (len < 9) return;
            {
                uint32_t t = b[0] | (b[1] << 8) | ((uint32_t)b[2] << 16) |
                             ((uint32_t)b[3] << 24);
                if (p->ticks >= t) p->rtt = p->ticks - t;
            }
            break;
        default:
            break;
    }
}

void GNET_PeerTick(GNETPeer* p) {
    if (!p) return;
    p->ticks++;
    p->stats.ticks++;

    if (p->lsActive && p->lsDelayLeft > 0) p->lsDelayLeft--;

    /* ping periódico: el enlace se vigila con el propio tick */
    if (p->linked && (p->ticks % 4) == 0) {
        uint8_t* ping = p->scratch;
        ping[0] = PK_PING;
        put32(ping + 1, p->ticks);
        peer_emit(p, ping, 9);
    }

    /* retransmisión de fiables no reconocidos */
    for (uint32_t i = 0; i < p->cfg.maxPending; i++) {
        Pend* s = &p->pend[i];
        if (!s->inUse) continue;
        if (p->ticks - s->sendTick >= s->timeout) {
            if (s->tries < 255) {
                s->tries++;
                p->stats.retransmits++;
                uint8_t* pkt = p->scratch;
                uint8_t* q = pkt;
                *q++ = PK_REL;
                q = put16(q, s->seq);
                q = put16(q, (uint16_t)s->len);
                memcpy(q, s->data, s->len);
                q += s->len;
                peer_emit(p, pkt, (uint32_t)(q - pkt));
            }
        }
    }

    /* entrega del cable */
    while (p->wireCount) {
        Dgram* g = &p->wire[p->wireHead];
        if (g->deliverAt > p->ticks) break;
        if (!p->cut) handle_datagram(p, g->data, g->len, g->corrupt);
        p->wireHead = (p->wireHead + 1) % p->cfg.maxQueued;
        p->wireCount--;
    }
}

int GNET_ReceiveReliable(GNETPeer* p, void* buf, uint32_t cap) {
    if (!p || (p->relInCount && !buf)) return -1;
    if (p->relInCount == 0) return 0;
    Slot* s = &p->relIn[p->relInHead];
    if (s->len > cap) return -1; /* el mensaje ESPERA: vuelve con más cap */
    memcpy(buf, s->data, s->len);
    p->relInHead = (p->relInHead + 1) % p->cfg.maxPending;
    p->relInCount--;
    p->stats.delivered++;
    return (int)s->len;
}

int GNET_ReceiveFast(GNETPeer* p, void* buf, uint32_t cap) {
    if (!p || !p->fastNew) return 0;
    if (p->fastIn.len > cap) return -1;
    memcpy(buf, p->fastIn.data, p->fastIn.len);
    p->fastNew = false;
    p->stats.delivered++;
    return (int)p->fastIn.len;
}

int GNET_ReceiveEvent(GNETPeer* p, uint16_t* eventId, void* buf,
                      uint32_t cap) {
    if (!p || p->evtCount == 0) return 0;
    Evt* e = &p->evts[p->evtHead];
    if (e->len > cap) return -1;
    if (eventId) *eventId = e->id;
    memcpy(buf, e->data, e->len);
    p->evtHead = (p->evtHead + 1) % GNET_MAX_EVTS;
    p->evtCount--;
    p->stats.delivered++;
    return (int)e->len;
}

const GNETStats* GNET_Stats(const GNETPeer* p) {
    return p ? &p->stats : NULL;
}

/* ---------------- snapshot: estado autoritativo (A4) ----------------------- */

#define GNET_SNAP_DEF_IDS 64
#define GNET_SNAP_DEF_FULL 8
#define GNET_SNAP_HDR 12   /* en el aire: type + seq u32 + base u32 + flags u8 + count u16 */
#define GNET_SNAP_BODY 11  /* en el receptor, tras quitar el type */
#define GNET_SNAP_ENTRY 6  /* id u16 + valor i32 */
#define GNET_SNAP_RETRY 4  /* ticks entre peticiones de resync */

static bool snap_cfg_valid(const GNETPeer* p, uint32_t ids) {
    return ids > 0 && GNET_SNAP_HDR + GNET_SNAP_ENTRY * ids <= p->cfg.maxMsg;
}

GNETResult GNET_SnapHostStart(GNETPeer* p, const GNETSnapCfg* cfg) {
    if (!p || p->snapClient) return GNET_ERR_ARG;
    uint32_t ids = cfg && cfg->maxIds ? cfg->maxIds : GNET_SNAP_DEF_IDS;
    if (!snap_cfg_valid(p, ids)) return GNET_ERR_ARG;
    p->snap.fullEvery =
        cfg && cfg->fullEvery ? cfg->fullEvery : GNET_SNAP_DEF_FULL;
    p->snap.maxIds = (uint16_t)ids;
    p->snapState = calloc(ids, sizeof(int32_t));
    p->snapLast = calloc(ids, sizeof(int32_t));
    if (!p->snapState || !p->snapLast) {
        free(p->snapState);
        free(p->snapLast);
        p->snapState = NULL;
        p->snapLast = NULL;
        return GNET_ERR_NOMEM;
    }
    p->snapHost = true;
    p->snapCount = 0;
    p->snapSeq = 0;
    p->snapLastSeq = 0;
    p->snapPendFull = false;
    return GNET_OK;
}

GNETResult GNET_SnapClientStart(GNETPeer* p, const GNETSnapCfg* cfg) {
    if (!p || p->snapHost) return GNET_ERR_ARG;
    uint32_t ids = cfg && cfg->maxIds ? cfg->maxIds : GNET_SNAP_DEF_IDS;
    if (!snap_cfg_valid(p, ids)) return GNET_ERR_ARG;
    p->snap.fullEvery =
        cfg && cfg->fullEvery ? cfg->fullEvery : GNET_SNAP_DEF_FULL;
    p->snap.maxIds = (uint16_t)ids;
    p->snapApplied = calloc(ids, sizeof(int32_t));
    if (!p->snapApplied) return GNET_ERR_NOMEM;
    p->snapClient = true;
    p->snapAppSeq = 0;
    p->snapReady = false;
    p->snapResync = false;
    p->snapReqAt = 0;
    return GNET_OK;
}

void GNET_SnapStop(GNETPeer* p) {
    if (!p) return;
    free(p->snapState);
    free(p->snapLast);
    free(p->snapApplied);
    p->snapState = NULL;
    p->snapLast = NULL;
    p->snapApplied = NULL;
    p->snapHost = false;
    p->snapClient = false;
    p->snapReady = false;
    p->snapResync = false;
    p->snapPendFull = false;
    p->snapNew = false;
    p->snapReqNew = false;
}

GNETResult GNET_SnapHostPublish(GNETPeer* p, uint16_t id, int32_t value) {
    if (!p || !p->snapHost || id >= p->snap.maxIds) return GNET_ERR_ARG;
    p->snapState[id] = value;
    return GNET_OK;
}

static void snap_put_val(uint8_t** qq, uint16_t id, int32_t v) {
    *qq = put16(*qq, id);
    *qq = put32(*qq, (uint32_t)v);
}

void GNET_SnapHostTick(GNETPeer* p) {
    if (!p || !p->snapHost) return;
    if (p->snapReqNew) {
        p->snapReqNew = false;
        p->snapPendFull = true; /* corrección: FULL el mismo tick */
    }
    p->snapCount++;
    uint32_t ids = p->snap.maxIds;
    uint32_t changed = 0;
    for (uint32_t i = 0; i < ids; i++)
        if (p->snapState[i] != p->snapLast[i]) changed++;
    uint32_t budget = (p->cfg.maxMsg - GNET_SNAP_HDR) / GNET_SNAP_ENTRY;
    bool cadence = (p->snapCount % p->snap.fullEvery) == 0;
    if (!p->snapPendFull && !cadence && changed == 0)
        return; /* nada que emitir: 0 bytes en el cable */
    bool full = p->snapPendFull || cadence || changed > budget ||
                p->snapSeq == 0; /* primer estado: siempre FULL */
    uint8_t* q = p->scratch;
    *q++ = PK_SNAP;
    q = put32(q, p->snapSeq + 1);
    q = put32(q, p->snapLastSeq);
    *q++ = full ? 1u : 0u;
    q = put16(q, (uint16_t)(full ? ids : changed));
    if (full) {
        for (uint32_t i = 0; i < ids; i++)
            snap_put_val(&q, (uint16_t)i, p->snapState[i]);
    } else {
        for (uint32_t i = 0; i < ids; i++) {
            if (p->snapState[i] == p->snapLast[i]) continue;
            snap_put_val(&q, (uint16_t)i, p->snapState[i]);
        }
    }
    peer_emit(p, p->scratch, (uint32_t)(q - p->scratch));
    p->snapSeq++;
    p->snapLastSeq = p->snapSeq;
    memcpy(p->snapLast, p->snapState, ids * sizeof(int32_t));
    p->snapPendFull = false;
}

static void snap_client_req(GNETPeer* p) {
    uint8_t* q = p->scratch;
    *q++ = PK_SNAPREQ;
    q = put32(q, p->snapAppSeq);
    peer_emit(p, p->scratch, 5);
    p->snapResync = true;
    p->snapReqAt = p->ticks + GNET_SNAP_RETRY;
}

void GNET_SnapClientTick(GNETPeer* p) {
    if (!p || !p->snapClient) return;
    if (!p->snapNew) {
        if (p->snapResync && p->linked && p->ticks >= p->snapReqAt)
            snap_client_req(p); /* último gana: se repite hasta el FULL */
        return;
    }
    p->snapNew = false;
    const uint8_t* b = p->snapIn.data;
    uint32_t seq = (uint32_t)b[0] | ((uint32_t)b[1] << 8) |
                   ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    uint32_t base = (uint32_t)b[4] | ((uint32_t)b[5] << 8) |
                    ((uint32_t)b[6] << 16) | ((uint32_t)b[7] << 24);
    bool full = b[8] != 0;
    uint16_t count = (uint16_t)(b[9] | (b[10] << 8));
    const uint8_t* e = b + GNET_SNAP_BODY;
    if (full) {
        for (uint16_t k = 0; k < count; k++) {
            uint16_t id = (uint16_t)(e[0] | (e[1] << 8));
            int32_t v = (int32_t)((uint32_t)e[2] | ((uint32_t)e[3] << 8) |
                                  ((uint32_t)e[4] << 16) |
                                  ((uint32_t)e[5] << 24));
            if (id < p->snap.maxIds) p->snapApplied[id] = v;
            e += GNET_SNAP_ENTRY;
        }
        p->snapAppSeq = seq;
        p->snapReady = true;
        p->snapResync = false;
        return;
    }
    if (!p->snapReady)
        return; /* sin estado todavía: se espera el primer FULL (cadencia) */
    if (base != p->snapAppSeq) {
        /* hueco: el eslabón que hace aplicable este delta se perdió
         * (FAST último gana) — estado viejo intacto, se pide corrección */
        if (!p->snapResync || p->ticks >= p->snapReqAt) snap_client_req(p);
        return;
    }
    for (uint16_t k = 0; k < count; k++) {
        uint16_t id = (uint16_t)(e[0] | (e[1] << 8));
        int32_t v = (int32_t)((uint32_t)e[2] | ((uint32_t)e[3] << 8) |
                              ((uint32_t)e[4] << 16) | ((uint32_t)e[5] << 24));
        if (id < p->snap.maxIds) p->snapApplied[id] = v;
        e += GNET_SNAP_ENTRY;
    }
    p->snapAppSeq = seq;
}

bool GNET_SnapClientReady(const GNETPeer* p) {
    return p && p->snapReady;
}

uint32_t GNET_SnapClientSeq(const GNETPeer* p) {
    return p ? p->snapAppSeq : 0;
}

uint32_t GNET_SnapHostSeq(const GNETPeer* p) {
    return p ? p->snapSeq : 0;
}

bool GNET_SnapClientGet(const GNETPeer* p, uint16_t id, int32_t* value) {
    if (!p || !p->snapReady || id >= p->snap.maxIds) return false;
    if (value) *value = p->snapApplied[id];
    return true;
}

bool GNET_SnapHostGet(const GNETPeer* p, uint16_t id, int32_t* value) {
    if (!p || !p->snapHost || id >= p->snap.maxIds) return false;
    if (value) *value = p->snapState[id];
    return true;
}
