/* pong_core — núcleo del Pong Neón (demo de integración de ProtoLab).
 * C99 puro, sin raylib: decide TODO consumiendo APIs públicas de los
 * módulos; las demos solo aplican el render y el audio.
 */
#ifndef PONG_CORE_H
#define PONG_CORE_H

#include <stdbool.h>
#include <stdint.h>

/* dimensiones del campo en unidades de mundo (px en 2D) */
#define PONG_FIELD_W 1280.0f
#define PONG_FIELD_H 800.0f

/* límites de los sistemas del estadio */
#define PONG_MAX_WALLS 8
#define PONG_MAX_OBS 3
#define PONG_MAX_PORTALS 2

typedef enum PongState {
    PONG_MENU = 0,
    PONG_SACANDO = 1,
    PONG_JUGANDO = 2,
    PONG_PAUSE = 3,
    PONG_FIN = 4
} PongState;

typedef enum PongMode {
    PONG_MODE_CLASSIC = 0,   /* rectángulo puro, 1 obstáculo */
    PONG_MODE_CHAOS = 1       /* estadio variable + portales + 2 obstáculos + oscilación */
} PongMode;

typedef enum PongPowerup {
    PONG_PW_NONE = 0,
    PONG_PW_GROW = 1,
    PONG_PW_FAST = 2,
    PONG_PW_CURVE = 3
} PongPowerup;

typedef struct PongPaddle {
    float x, y, w, h, vy;
    float px, py;            /* posicion previa (interpolacion render) */
    float growT;
} PongPaddle;

typedef struct PongBall {
    float x, y, vx, vy, r;
    float px, py;            /* posicion previa (interpolacion render) */
    float speed;
} PongBall;

typedef struct PongPower {
    PongPowerup kind;
    float x, y, health, phase;
    bool alive;
} PongPower;

typedef enum PongObstState {
    PONG_OBS_NONE = 0,
    PONG_OBS_NOTICE = 1,    /* telegrafo: marca en el suelo antes de nacer */
    PONG_OBS_ALIVE = 2,
    PONG_OBS_DYING = 3  /* parpadeo final */
} PongObstState;

typedef struct Pong {
    PongState state;
    PongMode mode;
    PongPaddle left, right;
    PongBall ball;
    PongPower power;
    int left_score, right_score;
    int rally, maxRally;
    int wins_left, wins_right;
    float sacaT, bannerT, curveT, fastT, cineT;
    int last_hit;          /* 0 = izq, 1 = der (dueño del powerup) */
    char banner[64];
    bool fxActive, exit, demo3d;
    float dragY;              /* arrastre del puntero (coordenada de mundo) */
    bool dragActive;
    uint64_t seed;
    float viewportW, viewportH;
    float clock;              /* tiempo de juego acumulado (paso fijo) */
    int setIdx;               /* set actual = victorias acumuladas: elige el estadio */
    int sacaSide;             /* quién saca: 0 = izq, 1 = der (el perdedor del punto/set) */
    float portalCool;         /* anti-reentrada inmediata del portal */
    float obsNext;         /* segundos para el próximo obstáculo */
} Pong;

extern Pong P;

/* ganancia por índice de sonido: 0 pala, 1 muro, 2 punto, 3 powerup, 4 victoria,
 * 5 obstaculo, 6 portal, 7 musica (loop, la dispara el núcleo una vez) */
typedef void (*PongSoundFn)(int voice, int idx, float x, float y);
typedef void (*PongNoteFn)(const char* line);

void PONG_Init(uint64_t seed, const char* savePath, bool demo3d);
void PONG_Shutdown(void);
void PONG_SetSoundHook(PongSoundFn fn);
void PONG_SetNoteHook(PongNoteFn fn);
void PONG_SetViewport(float w, float h);
void PONG_Pointer(float x, float y, bool pressed);
void PONG_Arrastrar(float worldY, bool active);
void PONG_Update(float dt);   /* un frame completo de lógica */
void PONG_FreshMatch(void);
void PONG_Note(const char* line); /* aviso del núcleo (hook de demo, opcional) */

/* índices de gconf consultables por las demos (postfx, etc.) */
int PONG_CfgFxActivated(void);
int PONG_CfgFxIntensity(void);
int PONG_CfgAiLevel(void);
int PONG_Anchor(const char* name); /* id de hooks para GH_Get2D en la demo */
void PONG_SetFx(bool on);           /* conmuta postfx desde la demo/CLI */

/* --- estadio variable / caos: lectura para el render ------------------- */
int PONG_Mode(void);
void PONG_SetMode(int mode);       /* efectivo en la próxima partida */
int PONG_WallsN(void);             /* paredes interiores del set actual */
void PONG_Wall(int i, float* x, float* y, float* w, float* h);
int PONG_ObstaclesN(void);
int PONG_ObstacleState(int i);
void PONG_ObstacleN(int i, float* x, float* y, float* w, float* h, float* phase);
int PONG_PortalsN(void);
void PONG_Portal(int i, float* ax, float* ay, float* bx, float* by, float* r);

/* --- inyección para el oráculo headless (tools/test_oracle.c) --------- */
void PONG_TestSacar(int side);                       /* estado SACANDO, saca `lado` */
void PONG_TestInjectBall(float x, float y, float vx, float vy);
void PONG_TestForzarPowerup(int kind);               /* PONG_PW_* para ultimoGolpe */
void PONG_TestSet(int setIdx);                       /* fuerza el estadio del set */
void PONG_TestObstacleDying(void);               /* obstaculo directo a MURIENDO */

/* --- genoma IA (evolucion headless, tools/evolve_ai.c) -------------- */
/* 6 genes x 3 niveles: [0]=maxSpeed [1]=turnRate [2]=error [3]=reacc
 * [4]=muerto [5]=arriveRadius. g=NULL vuelve a las tablas horneadas. */
#define PONG_AI_GEN_N 18
void PONG_SetAiGenome(const float g[PONG_AI_GEN_N]);

#endif /* PONG_CORE_H */
