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

typedef enum PongEstado {
    PONG_MENU = 0,
    PONG_SACANDO = 1,
    PONG_JUGANDO = 2,
    PONG_PAUSA = 3,
    PONG_FIN = 4
} PongEstado;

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
    /* obstaculo dinamico (aparece a mitad de partido para variar el juego) */
    PongObstEstado obsEstado;
    float obsX, obsY, obsW, obsH;  /* centro y tamaño en unidades de mundo */
    float obsT, obsAviso;          /* vida restante / cuenta atras del aviso */
    float obsFase;                 /* animacion de nacida/muerte (0..1) */
    float obsProximo;              /* segundos para el proximo obstaculo */
} Pong;

extern Pong P;

/* ganancia por índice de sonido: 0 pala, 1 muro, 2 punto, 3 powerup, 4 victoria,
 * 5 obstaculo */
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
void PONG_Obstaculo(float* x, float* y, float* w, float* h); /* estado actual */

#endif /* PONG_CORE_H */
