/* pong_core — núcleo del Pong Neón (demo de integración de ProtoLab).
 * C99 puro, sin raylib: decide TODO consumiendo APIs públicas de los
 * módulos; las demos solo aplican el render y el audio.
 */
#ifndef PONG_CORE_H
#define PONG_CORE_H

#include <stdbool.h>
#include <stdint.h>

/* dimensiones del campo en unidades de mundo (px en 2D) */
#define PONG_CAMPO_W 1280.0f
#define PONG_CAMPO_H 800.0f

/* límites de los sistemas del estadio */
#define PONG_MAX_MUROS 8
#define PONG_MAX_OBS 3
#define PONG_MAX_PORTALES 2

typedef enum PongEstado {
    PONG_MENU = 0,
    PONG_SACANDO = 1,
    PONG_JUGANDO = 2,
    PONG_PAUSA = 3,
    PONG_FIN = 4
} PongEstado;

typedef enum PongModo {
    PONG_MODO_CLASICO = 0,   /* rectángulo puro, 1 obstáculo */
    PONG_MODO_CAOS = 1       /* estadio variable + portales + 2 obstáculos + oscilación */
} PongModo;

typedef enum PongPowerup {
    PONG_PW_NADA = 0,
    PONG_PW_CRECER = 1,
    PONG_PW_RAPIDA = 2,
    PONG_PW_CURVA = 3
} PongPowerup;

typedef struct PongPala {
    float x, y, w, h, vy;
    float crecerT;
} PongPala;

typedef struct PongBola {
    float x, y, vx, vy, r;
    float velocidad;
} PongBola;

typedef struct PongPower {
    PongPowerup tipo;
    float x, y, vida, fase;
    bool viva;
} PongPower;

typedef enum PongObstEstado {
    PONG_OBS_NADA = 0,
    PONG_OBS_AVISO = 1,    /* telegrafo: marca en el suelo antes de nacer */
    PONG_OBS_VIVA = 2,
    PONG_OBS_MURIENDO = 3  /* parpadeo final */
} PongObstEstado;

typedef struct Pong {
    PongEstado estado;
    PongModo modo;
    PongPala izq, der;
    PongBola bola;
    PongPower power;
    int puntosI, puntosD;
    int rally, maxRally;
    int victoriasI, victoriasD;
    float sacaT, bannerT, curvaT, rapidaT, cineT;
    int ultimoGolpe;          /* 0 = izq, 1 = der (dueño del powerup) */
    char banner[64];
    bool fxActivas, salir, demo3d;
    float dragY;              /* arrastre del puntero (coordenada de mundo) */
    bool dragActivo;
    uint64_t semilla;
    float viewportW, viewportH;
    float reloj;              /* tiempo de juego acumulado (paso fijo) */
    int setIdx;               /* set actual = victorias acumuladas: elige el estadio */
    int sacaLado;             /* quién saca: 0 = izq, 1 = der (el perdedor del punto/set) */
    float portalCool;         /* anti-reentrada inmediata del portal */
    float obsProximo;         /* segundos para el próximo obstáculo */
} Pong;

extern Pong P;

/* ganancia por índice de sonido: 0 pala, 1 muro, 2 punto, 3 powerup, 4 victoria,
 * 5 obstaculo, 6 portal, 7 musica (loop, la dispara el núcleo una vez) */
typedef void (*PongSonidoFn)(int voz, int idx, float x, float y);
typedef void (*PongNotaFn)(const char* linea);

void PONG_Init(uint64_t semilla, const char* savePath, bool demo3d);
void PONG_Shutdown(void);
void PONG_SetSonidoHook(PongSonidoFn fn);
void PONG_SetNotaHook(PongNotaFn fn);
void PONG_SetViewport(float w, float h);
void PONG_Pointer(float x, float y, bool pressed);
void PONG_Arrastrar(float mundoY, bool activo);
void PONG_Update(float dt);   /* un frame completo de lógica */
void PONG_NuevaPartida(void);
void PONG_Nota(const char* linea); /* aviso del núcleo (hook de demo, opcional) */

/* índices de gconf consultables por las demos (postfx, etc.) */
int PONG_ConfFxActivado(void);
int PONG_ConfFxIntensidad(void);
int PONG_ConfIaNivel(void);
int PONG_Ancla(const char* nombre); /* id de ganchos para GA_Get2D en la demo */
void PONG_SetFx(bool on);           /* conmuta postfx desde la demo/CLI */

/* --- estadio variable / caos: lectura para el render ------------------- */
int PONG_Modo(void);
void PONG_SetModo(int modo);       /* efectivo en la próxima partida */
int PONG_MurosN(void);             /* paredes interiores del set actual */
void PONG_Muro(int i, float* x, float* y, float* w, float* h);
int PONG_ObstaculosN(void);
int PONG_ObstaculoEstado(int i);
void PONG_ObstaculoN(int i, float* x, float* y, float* w, float* h, float* fase);
int PONG_PortalesN(void);
void PONG_Portal(int i, float* ax, float* ay, float* bx, float* by, float* r);

/* --- inyección para el oráculo headless (tools/test_oraculo.c) --------- */
void PONG_TestSacar(int lado);                       /* estado SACANDO, saca `lado` */
void PONG_TestInyectarBola(float x, float y, float vx, float vy);
void PONG_TestForzarPowerup(int tipo);               /* PONG_PW_* para ultimoGolpe */
void PONG_TestSet(int setIdx);                       /* fuerza el estadio del set */
void PONG_TestObstaculoMuriendo(void);               /* obstaculo directo a MURIENDO */

/* --- genoma IA (evolucion headless, tools/evoluciona_ia.c) -------------- */
/* 6 genes x 3 niveles: [0]=maxSpeed [1]=turnRate [2]=error [3]=reacc
 * [4]=muerto [5]=arriveRadius. g=NULL vuelve a las tablas horneadas. */
#define PONG_IA_GEN_N 18
void PONG_SetIaGenoma(const float g[PONG_IA_GEN_N]);

#endif /* PONG_CORE_H */
