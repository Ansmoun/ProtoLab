/* gnet — ProtoLab módulo 15: Red y NetCode (BRAVO).
 *
 * Transferencia estable y segura entre proyectos: transporte INTERCAMBIABLE
 * (vtable; loopback incluido, socket después), canal fiable-ordenado con
 * ACK/retransmisión por ticks, canal rápido "último gana", eventos y
 * sesiones lockstep deterministas (semilla + comandos = mismo estado).
 * C99 puro, sin hilos: todo avanza con GNET_PeerTick — el tiempo es el tick
 * del juego. Presupuestos fijos: cero malloc por tick tras New.
 *
 * Diseño: docs/ENGINE.md. Dependencia declarada: gsave (13, solo API
 * pública, para grabar la sesión como semilla+comandos).
 */
#ifndef GNET_H
#define GNET_H

#include <stdbool.h>
#include <stdint.h>

#define GNET_VERSION "gnet v0.2.0"

typedef enum GNETResult {
    GNET_OK = 0,
    GNET_ERR_ARG,     /* argumento inválido */
    GNET_ERR_FULL,    /* presupuesto agotado (pendientes, tamaño, eventos) */
    GNET_ERR_LINK,    /* enlace caído: no se puede enviar ahora */
    GNET_ERR_STATE,   /* operación no válida en el estado actual */
    GNET_ERR_NOMEM    /* sin memoria para la configuración pedida */
} GNETResult;

/* ---------------- presupuestos (0 = defecto) ------------------------------ */

typedef struct GNETConfig {
    uint32_t maxPending; /* 0 = 64 mensajes fiables sin ACK por peer */
    uint32_t maxMsg;     /* 0 = 512 bytes por mensaje/evento */
    uint32_t cmdCap;     /* 0 = 64 bytes por comando lockstep */
    uint32_t maxQueued;  /* 0 = 64 datagramas en el aire por dirección */
    uint32_t ackTimeout; /* 0 = 8 ticks sin ACK antes de retransmitir */
    uint32_t linkTimeout;/* 0 = 20 ticks sin noticias = enlace caído */
} GNETConfig;

/* ---------------- transporte: vtable inyectable ---------------------------- */

typedef struct GNETPeer GNETPeer;

typedef struct {
    void* ctx; /* contexto del transporte (p. ej. el peer remoto del loopback) */
    /* mete un datagrama "en el aire"; el transporte decide su destino */
    void (*send)(void* ctx, const uint8_t* data, uint32_t len);
} GNETTransport;

/* cable de loopback: defectos controlados y DETERMINISTAS (nada de azar:
 * el oráculo debe poder reproducir cada pérdida) */
typedef struct GNETWireCfg {
    uint8_t latencyTicks; /* 0 = entrega inmediata; N = llega N ticks después */
    uint8_t loseEvery;    /* 0 = sin pérdidas; N = cae cada N-ésimo datagrama */
    uint8_t corruptEvery; /* 0 = íntegro; N = corrompe un byte cada N-ésimo */
} GNETWireCfg;

/* ---------------- ciclo de vida ------------------------------------------- */

GNETPeer* GNET_PeerNew(const GNETConfig* cfg);
void GNET_PeerFree(GNETPeer* p);

/* cable de loopback simétrico entre dos peers (transporte por defecto).
 * Conexiones personalizadas: GNET_SetTransport antes de Link. */
GNETResult GNET_Link(GNETPeer* a, GNETPeer* b, const GNETWireCfg* wire);
void GNET_SetTransport(GNETPeer* p, GNETTransport t);
void GNET_Unlink(GNETPeer* p);

/* entrada de un datagrama desde un transporte externo (el loopback no lo
 * necesita; un socket propio sí). Integra por CRC y entrega en cola. */
void GNET_Inject(GNETPeer* p, const uint8_t* data, uint32_t len);

/* corte/retorno del cable (reconexión): los fiables pendientes se
 * retransmiten solos cuando el cable vuelve */
void GNET_WireCut(GNETPeer* p);
void GNET_WireRestore(GNETPeer* p);
bool GNET_LinkUp(const GNETPeer* p); /* noticias del otro lado recientes */

/* ---------------- envío ----------------------------------------------------- */

GNETResult GNET_SendReliable(GNETPeer* p, const void* data, uint32_t len);
GNETResult GNET_SendFast(GNETPeer* p, const void* data, uint32_t len);
GNETResult GNET_SendEvent(GNETPeer* p, uint16_t eventId, const void* data,
                          uint32_t len);

/* ---------------- tick (UNA llamada por frame del dueño del bucle) --------- */

void GNET_PeerTick(GNETPeer* p);

/* ---------------- recepción (polling, determinista) ------------------------ */

/* fiable-ordenado: devuelve len (>0), 0 si no hay nada, -1 en error */
int GNET_ReceiveReliable(GNETPeer* p, void* buf, uint32_t cap);
/* rápido: solo el más reciente sobrevive (0 = nada) */
int GNET_ReceiveFast(GNETPeer* p, void* buf, uint32_t cap);
/* evento fiable: devuelve len, pone eventId; 0 = nada */
int GNET_ReceiveEvent(GNETPeer* p, uint16_t* eventId, void* buf, uint32_t cap);

/* ---------------- lockstep determinista ------------------------------------ */

/* semilla + comandos = estado. delay = retardo de input en ticks (GGPO). */
GNETResult GNET_LockstepStart(GNETPeer* p, uint32_t seed, uint8_t players,
                              uint8_t myPlayer, uint8_t delay);
GNETResult GNET_LockstepSubmit(GNETPeer* p, uint8_t player, const void* cmd,
                               uint32_t len);
bool GNET_LockstepCanAdvance(const GNETPeer* p);
uint32_t GNET_LockstepAdvance(GNETPeer* p); /* ticks ejecutados; 0 = no se avanzó */
/* comando del tick actual para un jugador (tras Advance); NULL si no hay */
const void* GNET_LockstepCmd(const GNETPeer* p, uint8_t player,
                             uint32_t* len);
/* PRNG determinista de la sesión (xorshift32, semilla de la sesión) */
uint32_t GNET_Rand(GNETPeer* p);

/* la sesión grabada: seed + comandos en orden = replay exacto (gsave) */
uint32_t GNET_LockstepSeed(const GNETPeer* p);
uint32_t GNET_LockstepRecorded(const GNETPeer* p);
GNETResult GNET_LockstepCmdAt(const GNETPeer* p, uint32_t i, uint8_t* player,
                              void* buf, uint32_t cap, uint32_t* len);

/* ---------------- snapshot: estado autoritativo (A4) ----------------------- */

/* El HOST publica estado (i32 por id, índices densos 0..maxIds-1) y lo emite:
 * FULL (todos los ids) cada fullEvery ticks del host, DELTA (solo ids
 * cambiados contra el último emitido) entre medias. Los snapshots viajan por
 * un canal propio "último gana" (PK_SNAP): si se pierde un eslabón, el
 * CLIENTE detecta el hueco (base != tick aplicado) y pide resync (PK_SNAPREQ,
 * fiable no hace falta: último gana y se repite hasta el FULL) — el host
 * responde con un FULL inmediato (corrección). Presupuestos fijos: cero
 * malloc por tick tras Start; un FULL completo cabe en un datagrama o la
 * configuración se rechaza (11 + 6*maxIds <= maxMsg). */
typedef struct GNETSnapCfg {
    uint8_t fullEvery; /* 0 = 8: FULL cada N ticks publicados del host */
    uint16_t maxIds;   /* 0 = 64: número de ids del estado (índices densos) */
} GNETSnapCfg;

GNETResult GNET_SnapHostStart(GNETPeer* p, const GNETSnapCfg* cfg);
GNETResult GNET_SnapClientStart(GNETPeer* p, const GNETSnapCfg* cfg);
void GNET_SnapStop(GNETPeer* p);

/* host: fija el valor del id (staging; sale con el próximo SnapHostTick) */
GNETResult GNET_SnapHostPublish(GNETPeer* p, uint16_t id, int32_t value);
/* host: UNA llamada por tick del dueño de la verdad — atiende resyncs
 * (responde FULL el mismo tick) y emite FULL por cadencia o DELTA si algo
 * cambió; sin cambios y sin cadencia no gastan bytes */
void GNET_SnapHostTick(GNETPeer* p);
/* cliente: UNA llamada por tick — aplica el snapshot más reciente: FULL
 * siempre; DELTA solo si su base coincide con el tick aplicado; con hueco
 * marca resync y espera el FULL de corrección (estado viejo intacto) */
void GNET_SnapClientTick(GNETPeer* p);

bool GNET_SnapClientReady(const GNETPeer* p); /* aplicó al menos un FULL */
uint32_t GNET_SnapClientSeq(const GNETPeer* p); /* seq del último aplicado */
uint32_t GNET_SnapHostSeq(const GNETPeer* p);   /* seq del último emitido */
/* lectura del estado replicado; false si el id no cabe o aún sin FULL */
bool GNET_SnapClientGet(const GNETPeer* p, uint16_t id, int32_t* value);
/* host: valor publicado en el staging actual (para oráculos y depuración) */
bool GNET_SnapHostGet(const GNETPeer* p, uint16_t id, int32_t* value);

/* ---------------- diagnóstico ---------------------------------------------- */

typedef struct GNETStats {
    uint32_t sent, delivered, retransmits, droppedLost, droppedCorrupt;
    uint32_t bytesOut, bytesIn;
    uint32_t ticks;
} GNETStats;

const GNETStats* GNET_Stats(const GNETPeer* p);

#endif
