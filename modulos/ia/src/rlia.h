/* rlia.h — IA (11): agentes por prioridades, percepcion, steering.
 * Nucleo puro (headless, determinista, sin malloc). La capa raylib
 * (rlia_raylib.h) solo DIBUJA lo que este nucleo decide.
 *
 * Compile-out:  -DRLIA_DISABLED  (stubs vacios, cero coste).
 *
 * Modelo (ver docs/MOTOR.md):
 *   - Agente = dato + lista fija de instintos por prioridad:
 *       HUIR > PERSEGUIR > ERRAR > quieto
 *   - Cada Tick se ELIGE el instinto de mayor prioridad que dispara
 *     (no se suman fuerzas).
 *   - Steering de epoca: giro limitado (turnRate rad/s) + arrive.
 */
#ifndef RLIA_H
#define RLIA_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLIA_MAX_AGENTS
#define RLIA_MAX_AGENTS 128
#endif

typedef enum RLIA_Plane {
    RLIA_PLANE_2D = 0,   /* usa X,Y; Z ignorado */
    RLIA_PLANE_3D  = 1   /* usa X,Y,Z */
} RLIA_Plane;

typedef enum RLIA_State {
    RLIA_IDLE   = 0,
    RLIA_WANDER = 1,
    RLIA_SEEK   = 2,
    RLIA_FLEE   = 3
} RLIA_State;

typedef struct RLIA_AgentCfg {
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
    RLIA_Plane plane;
} RLIA_AgentCfg;

/* ---- ciclo de vida ------------------------------------------------ */
int      RLIA_Init(uint32_t seed);              /* 0 = ok */
void     RLIA_Shutdown(void);
int      RLIA_AddAgent(const RLIA_AgentCfg *cfg); /* >=0, -1 si lleno */
int      RLIA_AgentCount(void);

/* ---- configuracion por agente ------------------------------------- */
void     RLIA_SetTarget(int id, const float pos[3]);
void     RLIA_SetThreat(int id, const float pos[3]);
void     RLIA_SetThreatActive(int id, bool active);
void     RLIA_SetParams(int id, const RLIA_AgentCfg *cfg); /* re-parametrizar */
/* Colocar el agente en pos (teleport) y anular su velocidad y separacion
 * pendiente. Para reposicionar tras un reset o nacimiento: sin esto, el
 * agente conserva la velocidad vieja y el consumidor ve un salto. */
void     RLIA_SetPos(int id, const float pos[3]);
void     RLIA_SetQuality(int q);                /* 0..3: decide cada 1,2,4,8 ticks */

/* ---- tick ---------------------------------------------------------- */
void     RLIA_Tick(float dt);                   /* dt en segundos */

/* ---- consulta ------------------------------------------------------ */
const float *RLIA_GetPos(int id);
const float *RLIA_GetVel(int id);
RLIA_State  RLIA_GetState(int id);
const char *RLIA_StateName(int id);

/* ---- percepcion pura (utilizable sin Tick) -------------------------- */
/* true si targetPos esta a <= range Y dentro del cono FOV medido desde
 * la direccion actual de movimiento del agente (2D: plano XY). */
bool     RLIA_CanSee(int id, const float targetPos[3], float range, float fovDeg);

/* Percepcion multi-objetivo: de una LISTA de posiciones candidatas
 * devuelve el INDICE de la mas cercana que el agente ve (CanSee con su
 * rango/FOV); -1 si no ve ninguna. Epoca: el target mas cercano de los
 * shooters de los 90 (linear scan honesto). Moderno: igual — para n
 * pequeno el escaneo lineal gana a cualquier estructura. O(n), sin
 * malloc; lista NULL o n<=0 = -1. */
int      RLIA_NearestVisible(int id, const float *positions, int n);

/* Separacion local (v0.3): empuje para NO solaparse con otros agentes.
 * Calcula la repulsion de los agentes de la lista a distancia < radius
 * (kernel 1-d/radius, direccion desde el vecino; empate exacto se
 * resuelve con ruido determinista) y la ACUMULA en el agente: el
 * siguiente Tick la aplica como empuje de velocidad (con clamp a
 * strength*maxSpeed) y la limpia. Los otrosIds son indices de agentes
 * de ESTE modulo; el consumidor la llama antes de Tick (patron:
 * para cada agente, Separate(...); Tick global). O(n) por llamada,
 * sin malloc. radius<=0 o strength<=0 = limpia el empuje. */
void     RLIA_Separate(int id, const int *otherIds, int n,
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
void     RLIA_SetAlarm(int originId, const int *hearerIds, int n,
                       float radius, float seconds);

/* ---- pase F0 v0.5.0: GOAP/utilidad + pathfinding + oido + spawns ----- */

/* GOAP como CONSULTA PURA (la decision de instintos sigue siendo la
 * jerarquia HUIR > PERSEGUIR > ERRAR; el plan dice QUE hecho perseguir).
 * Hechos = bits de un uint32_t; acciones con precondiciones/efectos como
 * mascaras y coste ENTERO (sin coste 0: ciclos). Planificador A* con
 * dominancia por mascara, expansion por slot ascendente, profundidad y
 * nodos acotados, cero malloc (arrays fijos del nucleo). */
#define RLIA_GOAP_MAX_FACTS   32
#define RLIA_GOAP_MAX_ACTIONS 8
#define RLIA_GOAP_MAX_DEPTH   6
#define RLIA_GOAP_MAX_NODES   256

typedef struct RLIA_GoapStep {
    int      slot;   /* accion a ejecutar                         */
    uint32_t pre;    /* precondiciones (eco de la definicion)     */
    uint32_t post;   /* efectos: bits que SE ANADEN al mundo      */
    int      cost;   /* coste acumulado hasta este paso inclusive */
} RLIA_GoapStep;

/* Registra/reescribe la accion del slot: 1 ok; 0 si slot fuera de
 * [0, RLIA_GOAP_MAX_ACTIONS) o cost < 1. */
int  RLIA_GoapDefine(int slot, uint32_t pre, uint32_t post, int cost);

/* Plan de start -> goal (mascaras). Devuelve el NUMERO de pasos
 * escritos en out (<= RLIA_GOAP_MAX_DEPTH), 0 si start ya cumple goal,
 * -1 inalcanzable o presupuesto de nodos agotado, -2 args mal
 * (out == NULL o maxOut menor que los pasos del plan). */
int  RLIA_GoapPlan(uint32_t start, uint32_t goal,
                   RLIA_GoapStep *out, int maxOut);

/* Pathfinding: ia CONSUME waypoints (gnav produce). xy = pares int16
 * intercalados EXACTAMENTE como los escribe GNAV_Path (sin origen, con
 * destino); n = numero de PARES. El agente persigue el waypoint actual
 * con el steering de la casa y avanza al entrar en arriveDist (plano
 * del rumbo: XY en 2D, XZ en 3D). HUIR cancela el camino (la prioridad
 * manda) y no se recupera solo. */
#define RLIA_MAX_WAYPOINTS 32
int  RLIA_SetPath(int id, const int16_t *xy, int n, float arriveDist);
int  RLIA_PathLeft(int id);      /* restantes; -1 sin camino */
void RLIA_ClearPath(int id);

/* Oido de la epoca: radial, SIN cono y sin oclusion (distancia del
 * plano del agente: XY en 2D; XYZ completo en 3D — se oyen alturas).
 * Consulta pura usable sin Tick; la REACCION sigue siendo SetAlarm. */
bool RLIA_CanHear(int id, const float pos[3], float range);

/* Spawns estilo pool (D11): cola FIFO deferida al Tick, tope declarado,
 * error tipado visible (dropped), free-list de indices (los ids de los
 * demas NUNCA cambian: sin swap-with-last). */
#define RLIA_MAX_SPAWNS 16
int  RLIA_QueueSpawn(const RLIA_AgentCfg *cfg);  /* 1 encolado, 0 lleno/NULL */
bool RLIA_Despawn(int id);                       /* libera el slot del id    */
int  RLIA_SpawnPending(void);                    /* encolados sin materializar */
int  RLIA_DroppedSpawns(void);                   /* descartados por tope     */
/* RLIA_AgentCount: semantica v0.5 = agentes VIVOS. */

#ifdef RLIA_DISABLED
/* ---- stubs vacios (compile-out) ------------------------------------ */
#define RLIAStubFn(...) do {} while (0)
#endif

#ifdef __cplusplus
}
#endif
#endif /* RLIA_H */
