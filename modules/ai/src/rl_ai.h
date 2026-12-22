/* rl_ai.h — IA (11): agentes por prioridades, percepcion, steering.
 * Nucleo puro (headless, determinista, sin malloc). La capa raylib
 * (rl_ai_raylib.h) solo DIBUJA lo que este nucleo decide.
 *
 * Compile-out:  -DRL_AI_DISABLED  (stubs vacios, cero coste).
 *
 * Modelo (ver docs/ENGINE.md):
 *   - Agente = dato + lista fija de instintos por prioridad:
 *       HUIR > PERSEGUIR > ERRAR > quieto
 *   - Cada Tick se ELIGE el instinto de mayor prioridad que dispara
 *     (no se suman fuerzas).
 *   - Steering de epoca: giro limitado (turnRate rad/s) + arrive.
 */
#ifndef RL_AI_H
#define RL_AI_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RL_AI_MAX_AGENTS
#define RL_AI_MAX_AGENTS 128
#endif

typedef enum RL_AI_Plane {
    RL_AI_PLANE_2D = 0,   /* usa X,Y; Z ignorado */
    RL_AI_PLANE_3D  = 1   /* usa X,Y,Z */
} RL_AI_Plane;

typedef enum RL_AI_State {
    RL_AI_IDLE   = 0,
    RL_AI_WANDER = 1,
    RL_AI_SEEK   = 2,
    RL_AI_FLEE   = 3
} RL_AI_State;

typedef struct RL_AI_AgentCfg {
    float pos[3];
    float maxSpeed;      /* unidades/seg                */
    float turnRate;      /* rad/seg, giro maximo        */
    float arriveRadius;  /* <= esto del objetivo: parar */
    /* percepcion (busqueda y miedo) */
    float seeRange;      /* distancia maxima de vision  */
    float seeFovDeg;     /* cono de vision (180 = omnidireccional) */
    float panicRange;    /* amenaza a <= esto: huir     */
    /* errar */
    float wanderAmp;     /* rad, amplitud del zigzag    */
    float wanderFreq;    /* Hz                           */
    /* instintos activos */
    bool seekEnabled;
    bool fleeEnabled;
    bool wanderEnabled;
    /* personalidad */
    RL_AI_Plane plane;
} RL_AI_AgentCfg;

/* ---- ciclo de vida ------------------------------------------------ */
int      RL_AI_Init(uint32_t seed);              /* 0 = ok */
void     RL_AI_Shutdown(void);
int      RL_AI_AddAgent(const RL_AI_AgentCfg *cfg); /* >=0, -1 si lleno */
int      RL_AI_AgentCount(void);

/* ---- configuracion por agente ------------------------------------- */
void     RL_AI_SetTarget(int id, const float pos[3]);
void     RL_AI_SetThreat(int id, const float pos[3]);
void     RL_AI_SetThreatActive(int id, bool active);
void     RL_AI_SetParams(int id, const RL_AI_AgentCfg *cfg); /* re-parametrizar */
/* Colocar el agente en pos (teleport) y anular su velocidad y separacion
 * pendiente. Para reposicionar tras un reset o nacimiento: sin esto, el
 * agente conserva la velocidad vieja y el consumidor ve un salto. */
void     RL_AI_SetPos(int id, const float pos[3]);
void     RL_AI_SetQuality(int q);                /* 0..3: decide cada 1,2,4,8 ticks */

/* ---- tick ---------------------------------------------------------- */
void     RL_AI_Tick(float dt);                   /* dt en segundos */

/* ---- consulta ------------------------------------------------------ */
const float *RL_AI_GetPos(int id);
const float *RL_AI_GetVel(int id);
RL_AI_State  RL_AI_GetState(int id);
const char *RL_AI_StateName(int id);

/* ---- percepcion pura (utilizable sin Tick) -------------------------- */
/* true si targetPos esta a <= range Y dentro del cono FOV medido desde
 * la direccion actual de movimiento del agente (2D: plano XY). */
bool     RL_AI_CanSee(int id, const float targetPos[3], float range, float fovDeg);

/* Percepcion multi-objetivo: de una LISTA de posiciones candidatas
 * devuelve el INDICE de la mas cercana que el agente ve (CanSee con su
 * rango/FOV); -1 si no ve ninguna. Epoca: el target mas cercano de los
 * shooters de los 90 (linear scan honesto). Moderno: igual — para n
 * pequeno el escaneo lineal gana a cualquier estructura. O(n), sin
 * malloc; lista NULL o n<=0 = -1. */
int      RL_AI_NearestVisible(int id, const float *positions, int n);

/* Separacion local (v0.3): empuje para NO solaparse con otros agentes.
 * Calcula la repulsion de los agentes de la lista a distancia < radius
 * (kernel 1-d/radius, direccion desde el vecino; empate exacto se
 * resuelve con ruido determinista) y la ACUMULA en el agente: el
 * siguiente Tick la aplica como empuje de velocidad (con clamp a
 * strength*maxSpeed) y la limpia. Los otrosIds son indices de agentes
 * de ESTE modulo; el consumidor la llama antes de Tick (patron:
 * para cada agente, Separate(...); Tick global). O(n) por llamada,
 * sin malloc. radius<=0 o strength<=0 = limpia el empuje. */
void     RL_AI_Separate(int id, const int *otherIds, int n,
                       float radius, float strength);

/* Alarma propagada (v0.4): el agente origin (en panico REAL:
 * threatActive) "grita" y contagia panico a los agentes de hearerIds que
 * estan a distancia < radius de origin Y lo VEN (CanSee con el rango y el
 * FOV del hearer, desde su rumbo). Un hearer contagiado HUYE de la
 * amenaza del origin durante `seconds` (bypassa su propio panicRange: el
 * panico se contagia aunque el depredador este fuera de su alcance
 * personal); al expirar, su decision vuelve a la normal. Llamar ANTES de
 * Tick (mismo patron que Separate). O(n) por llamada, sin malloc.
 * origin sin amenaza activa, listas invalidas, radius<=0 o seconds<=0 =
 * no-op. */
void     RL_AI_SetAlarm(int originId, const int *hearerIds, int n,
                       float radius, float seconds);

#ifdef RL_AI_DISABLED
/* ---- stubs vacios (compile-out) ------------------------------------ */
#define RL_AIStubFn(...) do {} while (0)
#endif

#ifdef __cplusplus
}
#endif
#endif /* RL_AI_H */
