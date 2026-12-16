/* fps_core.h — núcleo determinista del prototipo FPS (carril OMEGA)
 *
 * Prototipo de `prototipos/fps/`: NO es un módulo. Todo corre sobre la
 * fachada del motor según el Manifiesto de Paridad; lo que aquí se
 * implementa a mano con STUB documentado son capacidades del motor que
 * aún no existen (gnav/F3, raycast masivo), pedidas a ALFA/BRAVO.
 *
 * C99 puro, sin raylib, sin malloc tras Init, DETERMINISTA: misma
 * semilla y mismos inputs → misma traza byte a byte (oráculo ×2).
 *
 * Unidad O-F1: IA base de bot — navegación por el mapa (A* sobre grid),
 * persecución y strafe en combate, disparo sobre un jugador en un mapa
 * de bloques. Estados y percepción (O-F2) incluidos como base.
 */
#ifndef FPS_CORE_H
#define FPS_CORE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FPS_VERSION "fps prototipo O-F1 v0.1.0"

/* ---------------- mapa de bloques (grid) ---------------------------- */

#define FP_MAP_MAX 64
#define FP_PATH_MAX 256
#define FP_BOTS_MAX 8

typedef struct FP_Vec2 { float x, y; } FP_Vec2;

typedef struct FP_Map {
    int w, h;                            /* celdas */
    float cell;                          /* lado de celda en unidades */
    uint8_t solid[FP_MAP_MAX * FP_MAP_MAX];
} FP_Map;

/* Mapa rectangular con interior libre y borde sólido. */
void FP_MapBox(FP_Map* m, int w, int h, float cell);
void FP_MapWallBox(FP_Map* m, int x0, int y0, int x1, int y1);
bool FP_MapSolid(const FP_Map* m, int cx, int cy);
void FP_MapWorldToCell(const FP_Map* m, float wx, float wy, int* cx, int* cy);
FP_Vec2 FP_MapCellCenter(const FP_Map* m, int cx, int cy);

/* Línea de visión por DDA sobre el grid (STUB: espera raycast del motor,
 * capacidad F2; el núcleo necesita percepción YA para la demo). */
bool FP_MapLos(const FP_Map* m, FP_Vec2 a, FP_Vec2 b);

/* ---------------- navegación A* sobre grid -------------------------- */
/* STUB: espera gnav (capacidad F3 del Manifiesto, A* sobre grid).
 * Mientras no llegue, la IA del prototipo usa esta versión local;
 * contrato propuesto enviado a ALFA/BRAVO por el buzón. */

typedef struct FP_Nav {
    const FP_Map* map;
    uint32_t stamp[FP_MAP_MAX * FP_MAP_MAX]; /* generación por nodo */
    uint32_t gen;
    float g[FP_MAP_MAX * FP_MAP_MAX];
    int32_t parent[FP_MAP_MAX * FP_MAP_MAX];
    int32_t heap[FP_MAP_MAX * FP_MAP_MAX + 1]; /* open set, min-heap */
    int heapN;
} FP_Nav;

void FP_NavInit(FP_Nav* n, const FP_Map* m);

/* Camino de centros de celda de `from` a `to` (ambos en mundo).
 * Devuelve el número de puntos (>=1 si hay camino; 0 = inalcanzable).
 * El primer punto es el centro de la celda de origen. */
int FP_NavPath(FP_Nav* n, FP_Vec2 from, FP_Vec2 to, FP_Vec2 path[FP_PATH_MAX]);

/* ---------------- rng determinista ---------------------------------- */

typedef struct FP_Rng { uint32_t s; } FP_Rng;
void FP_RngSeed(FP_Rng* r, uint32_t seed);
uint32_t FP_RngNext(FP_Rng* r);          /* xorshift32 */
float FP_RngRange(FP_Rng* r, float lo, float hi);

/* ---------------- simulación ---------------------------------------- */

typedef enum FP_Diff {
    FP_DIFF_EASY = 0,
    FP_DIFF_NORMAL = 1,
    FP_DIFF_HARD = 2
} FP_Diff;

typedef enum FP_Mode {
    FP_MODE_DM = 0,   /* Deathmatch: todos contra todos */
    FP_MODE_TDM = 1,  /* Team Deathmatch: equipos A (jugador) vs B */
    FP_MODE_ARMS = 2, /* Arms Race / Gun Game: arma nueva por baja */
    FP_MODE_DEMO = 3  /* Demolición: bomba, plantar/desactivar por rondas */
} FP_Mode;

typedef enum FP_BotState {
    FP_PATRULLA = 0,
    FP_BUSCAR = 1,
    FP_COMBATE = 2,
    FP_REPOS = 3
} FP_BotState;

typedef struct FP_BotCfg {
    float maxSpeed;       /* unidades/s */
    float seeRange;       /* unidades */
    float seeFovDeg;      /* cono de visión */
    float hearRange;      /* radio de oído de disparos del jugador */
    float memSec;         /* memoria de última posición vista */
    float idealRange;     /* distancia de combate preferida */
    float strafeSec;      /* segundos por tramo de strafe */
    float aimErrorDeg;    /* error humano de apuntado (desvío) */
    float reactSec;       /* tiempo de reacción al adquirir objetivo */
    float fireSec;        /* cadencia: segundos entre disparos */
    float dmg;            /* daño por bala */
    float hitProb;        /* prob. de acierto base a corta distancia */
    bool stealthy;        /* no emite pasos (personalidad cautelosa) */
} FP_BotCfg;

/* Parámetros por dificultad (O-F6 será la calibración fina con tabla). */
void FP_BotCfgDefault(FP_BotCfg* c, FP_Diff d);
/* personalidad por bot (O-F2): variación determinista sobre la base.
 * variant 0..n: rango de combate, strafe y fov distintos por bot. */
void FP_BotCfgPersonality(FP_BotCfg* c, FP_Diff d, int variant);

typedef struct FP_Bot {
    FP_BotCfg cfg;
    FP_Vec2 pos;
    float yaw;                 /* rad, mirada */
    int hp;
    int team;                  /* TDM: 0=equipo del jugador, 1=rival; DM: 1..n */
    bool alive;
    float respawnLeft;
    float protLeft;            /* >0: protección de spawn (no recibe daño) */
    int score;                 /* bajas del bot */
    FP_BotState state;
    float stateSec;            /* tiempo en el estado actual */
    FP_Vec2 lastSeen;          /* última posición vista del objetivo */
    float memLeft;             /* >0 mientras recuerda */
    float reactLeft;           /* reacción pendiente antes de disparar */
    float fireLeft;            /* cadencia */
    float strafeDir;           /* +1/-1 */
    float strafeLeft;          /* fin del tramo de strafe actual */
    FP_Vec2 goal;              /* objetivo de navegación actual */
    FP_Vec2 path[FP_PATH_MAX];
    int pathLen, pathIdx;
    int patrolCell;            /* celda de patrulla actual (índice) */
    bool shooting;             /* disparó este tick (para trazas) */
    int target;                /* -1 nada, 0 jugador, >0 índice del bot objetivo */
    int tier;                  /* Arms Race: escalón de arma actual */
    float hurtLeft;            /* >0 poco después de recibir daño */
    int searchLeft;            /* puntos de búsqueda pendientes en BUSCAR */
} FP_Bot;

typedef struct FP_Input {
    float moveFwd;             /* -1..1 */
    float moveSide;            /* -1..1 */
    float turn;                /* rad/s aplicado este tick */
    bool fire;                 /* disparo del jugador (daña y hace ruido) */
    bool walk;                 /* caminar lento y silencioso (sin pasos) */
} FP_Input;

/* arma del jugador (hitscan con cono; O-F6 calibrará la tabla) */
typedef struct FP_Gun {
    float dmg;
    float fireSec;             /* cadencia */
    float range;               /* alcance máximo */
    float hitAngleDeg;         /* semi-cono de acierto */
} FP_Gun;

#define FP_SPAWNS_MAX 512
#define FP_TEAM_SCORE_MAX 2
#define FP_LADDER_MAX 8

/* registro de eventos para la capa visual (kill feed, DEMO). */
typedef enum FP_EventType {
    FP_EV_KILL = 0,  /* actor mata a victim (0=jugador, 1..n=bot) */
    FP_EV_PLANT,     /* bomba plantada (actor = equipo atacante) */
    FP_EV_DEFUSE,    /* bomba desactivada (actor = equipo defensor) */
    FP_EV_ROUND_END, /* fin de ronda (actor = equipo ganador) */
    FP_EV_MATCH_END  /* fin de partida (actor = winner) */
} FP_EventType;

typedef struct FP_Event {
    uint32_t tick;
    int type;
    int actor;
    int victim; /* -1 si no aplica */
} FP_Event;

#define FP_EVENTS_MAX 32
typedef struct FP_Sim {
    FP_Map map;
    FP_Nav nav;
    FP_Mode mode;
    int scoreLimit;            /* DM/TDM/ARMS: puntos; DEMO: rondas; 0 = sin fin */
    FP_Vec2 playerPos;
    float playerYaw;
    float playerHp;
    float playerRadius;
    bool playerAlive;
    float playerRespawnLeft;
    float playerProt;          /* >0: protección de spawn (no recibe daño) */
    int playerScore, playerDeaths;
    int playerTier;            /* Arms Race: escalón del jugador */
    int teamScore[FP_TEAM_SCORE_MAX];
    FP_Gun gun;
    FP_Gun ladder[FP_LADDER_MAX]; /* Arms Race: escalera de armas */
    int ladderN;
    FP_Bot bots[FP_BOTS_MAX];
    int nBots;
    FP_Rng rng;
    double tSec;
    uint64_t tick;
    uint32_t noiseTick;        /* tick del último disparo (cualquiera) */
    FP_Vec2 noisePos;          /* posición del último disparo */
    int noiseTeam;             /* equipo del tirador (-1 = nadie aún) */
    uint32_t stepTick;         /* tick del último paso (jugador o bot) */
    FP_Vec2 stepPos;           /* posición del último paso */
    int stepTeam;              /* equipo del que corre (-1 = nadie aún) */
    float playerGunCd;         /* cadencia del arma del jugador */
    int matchDone;
    int winner;                /* 0=jugador, 1..n=bot; por equipos: 0/1 */
    int spawns[FP_SPAWNS_MAX]; /* celdas libres (índice y*w+x) */
    int nSpawns;
    /* Demolición: equipo 0 ataca (planta), 1 defiende */
    FP_Vec2 bombPos;
    float bombRadius;
    bool bombPlanted;
    float bombTimer;           /* segundos para explotar tras plantar */
    float plantProg;           /* 0..1 */
    float defuseProg;          /* 0..1 */
    bool roundEnd;
    float roundEndLeft;
    /* espectador de muerte */
    FP_Vec2 deathPos;
    float deathYaw;
    int deathKiller;           /* 0 sin dato, 1..n = bot asesino */
    uint64_t deathTick;
    /* registro de eventos (kill feed, DEMO) */
    FP_Event events[FP_EVENTS_MAX];
    int nEvents;
    bool matchEndLogged;
    /* disparos de bots del tick en curso: se aplican al final del loop
       para que el intercambio sea simultáneo (sin ventaja de orden) */
    int pendBot[FP_BOTS_MAX];
    int pendTgt[FP_BOTS_MAX];
    float pendDist[FP_BOTS_MAX];
    int nPend;
} FP_Sim;

#define FP_PLAYER_HP 100.0f
#define FP_SPAWN_PROT 1.0f /* segundos de protección tras (re)aparecer */

void FP_SimInit(FP_Sim* s, uint32_t seed);
/* mapa por código: 0 = plaza (default), 1 = "dust" (mid + cajas),
 * 2 = "oficina" (dos salas + pasillo central), 3 = "cruce" (plaza en
 * cruz), 4 = "tuneles" (3 carriles + 2 conectores).
 * Llamar ANTES de FP_SimAddBot (recoloca spawns y nav). */
void FP_SimMap(FP_Sim* s, int layout);

/* espectador de muerte (headless): posición y asesino de la última
 * muerte del jugador; killer = 0 sin dato, 1..n = bot. */
void FP_SimDeathCam(const FP_Sim* s, FP_Vec2* pos, float* yaw, int* killer);

/* marcador final (al llegar a matchDone). */
typedef struct FP_Summary {
    FP_Mode mode;
    int done, winner;
    int playerScore, playerDeaths;
    int teamScore[FP_TEAM_SCORE_MAX];
    int botScore[FP_BOTS_MAX];
    int botAlive[FP_BOTS_MAX];
    double tEnd;
} FP_Summary;
void FP_SimSummaryGet(const FP_Sim* s, FP_Summary* out);
/* partida completa: modo + límite de puntos (O-F3). 0 = sandbox sin fin. */
void FP_SimSetup(FP_Sim* s, uint32_t seed, FP_Mode mode, int scoreLimit);
/* team: DM → índice único (todos rivales); TDM → 0 (jugador) o 1 (rival). */
int FP_SimAddBot(FP_Sim* s, FP_Vec2 pos, const FP_BotCfg* cfg, int hp, int team);
void FP_SimTick(FP_Sim* s, float dt, const FP_Input* in);

/* hash FNV-1a de todo el estado observable (oráculo de determinismo). */
uint32_t FP_SimHash(const FP_Sim* s);

/* sondeo: distancia del bot i al jugador y estado actual. */
FP_BotState FP_SimBotState(const FP_Sim* s, int i);
bool FP_SimBotAlive(const FP_Sim* s, int i);

/* últimos eventos (máximo FP_EVENTS_MAX; se descartan los más viejos) */
int FP_SimEvents(const FP_Sim* s, FP_Event* out, int max);

#ifdef __cplusplus
}
#endif
#endif
