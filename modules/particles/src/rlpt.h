// rlpt.h — Particulas (modulo 1): API publica del nucleo puro.
// Nucleo: C99, sin raylib, sin malloc, determinista (semilla inyectable).
// La capa raylib (rlpt_raylib.h) APLICA: billboards 2D / sprites 3D.
// Fusion en docs/ENGINE.md (Niagara/Unity x Doom/Quake + pool fijo).
#ifndef RLPT_H
#define RLPT_H

#include <stddef.h>

#ifndef RLPT_DISABLED

#define RLPT_MAX_EMITTERS  16
#ifndef RLPT_MAX_PARTICLES
#define RLPT_MAX_PARTICLES 1024
#endif
#define RLPT_MAX_ATTRACTORS 4
#define RLPT_MAX_AFFECTORS  4
#define RLPT_MAX_PLANES     8

/* formas de emision (campo shape de RLPT_Emitter; default 0 = caja) */
enum { RLPT_SHAPE_BOX = 0, RLPT_SHAPE_SPHERE, RLPT_SHAPE_RING };
/* SPHERE: superficie de radio area[0] (uniforme).
   RING:   borde de disco de radio area[0], plano perpendicular a dir
           (plano XY si dir es nula).                                  */

/* tipos de afector en cadena (por emisor, orden de slot fijo) */
enum {
    RLPT_AFF_NONE = 0,
    RLPT_AFF_ATTRACT,   /* acelera hacia pos; strength unid/s^2;
                           radius>0 acota con caida lineal al borde        */
    RLPT_AFF_VORTEX,    /* tangencial en el plano XY alrededor del eje Z
                           que pasa por pos; strength = rad/s              */
    RLPT_AFF_DRAG       /* friccion extra: k *= 1/(1+strength*dt)          */
};

// particula minima (epoca): el dibujo la viste, el nucleo solo la simula
typedef struct {
    float pos[3];
    float vel[3];
    float age;          // segundos vivos
    float life;         // vida total; muere al alcanzarla
    float size0, size1; // curva lineal de tamano por edad
    float col0[4];      // RGBA 0..1 al nacer
    float col1[4];      // RGBA 0..1 al morir
    float drag;         // friccion exponencial por segundo (0 = sin friccion)
    int   emitter;      // id del emisor que la pario (-1 si huerfana)
} RLPT_Particle;

typedef struct {
    // origen y forma del chorro
    float   pos[3];        // origen 3D (2D usa x,y)
    float   area[3];       // semi-extens de la caja de emision (0 = punto)
    float   dir[3];        // direccion base (normalizada por el nucleo)
    float   spread;        // semi-apertura del cono en radianes (0 = rayo recto)
    float   speed;         // velocidad de salida (unidades/s)
    float   speedJitter;   // +/- variacion de velocidad (0 = exacta)
    // caudal
    float   rate;          // particulas por segundo (0 = solo bursts)
    int     burst;         // particulas por RLPTE_Burst() / arranque
    float   life0, life1;  // vida aleatoria entre ambos (0 = sin lotes)
    // curvas de vida (lerp linea: el truco de los sprites de la epoca)
    float   size0, size1;
    float   col0[4], col1[4];
    // fisica barata (Doom/Quake: sin colision)
    float   gravity[3];
    float   drag;          // heredado por las particulas que emite
    // presupuesto
    int     maxLive;       // techo propio (<= pool global)
    int     shape;         // RLPT_SHAPE_* (0 = caja, compat v0.3)
} RLPT_Emitter;

/* ---- afectores en cadena POR EMISOR (Irrlicht addAffector, como DATO) --- */
typedef struct {
    int   type;            // RLPT_AFF_*; NONE = slot libre
    float pos[3];          // ATTRACT/VORTEX: anclaje
    float strength;        // ver enum
    float radius;          // 0 = alcance infinito (solo ATTRACT)
} RLPT_Affector;

/* slot 0..RLPT_MAX_AFFECTORS-1; a = NULL limpia el slot. 0 = OK, -1 arg. */
int   RLPT_SetAffector(int emitter, int slot, const RLPT_Affector *a);
int   RLPT_AffectorCount(int emitter);   // -1 si el emisor no existe

/* ---- colision con mundo: planos como dato (punto contra solido) -------- */
typedef struct {
    float n[3];            // normal UNITARIA
    float d;               // n·p = d; el solido esta del lado -n
    float restitution;     // 0 = desliza (v·n=0), >0 rebota
    float friction;        // 0..1: la tangencial se reduce al contacto
    int   kill;            // !=0: la particula muere al tocar
} RLPT_Plane;

int   RLPT_SetPlane(int slot, const RLPT_Plane *pl);   // NULL limpia; 0 = OK
int   RLPT_PlaneCount(void);

// ---- afectores (v0.3, celda Irrlicht TRADUCIR: AttractionAffector) --------
// Atractor como DATO: acelera a las particulas vivas hacia un punto.
// strength = aceleracion (unid/s^2) aplicada hacia el punto; radius > 0
// acota el alcance con caida lineal a cero en el borde. Determinista:
// se aplica en el paso fijo con el mismo orden para todas las particulas.
typedef struct {
    float pos[3];
    float strength;   // unid/s^2 hacia el punto
    float radius;     // 0 = alcance infinito
} RLPT_Attractor;

// slot 0..RLPT_MAX_ATTRACTORS-1; a = NULL desactiva el slot. 0 = OK.
int   RLPT_SetAttractor(int slot, const RLPT_Attractor *a);
int   RLPT_AttractorCount(void);

// ---- ciclo de vida del modulo -------------------------------------------
void  RLPT_Init(unsigned seed);      // semilla inyectable: determinismo
void  RLPT_Shutdown(void);

// ---- emisores -------------------------------------------------------------
int   RLPT_AddEmitter(const RLPT_Emitter *e);          // id >= 0, -1 si lleno
void  RLPT_RemoveEmitter(int id);
void  RLPT_SetEmitterPos(int id, const float pos[3]);
int   RLPT_EmitterCount(void);

// ---- disparo --------------------------------------------------------------
void  RLPT_Burst(int id);            // emite e->burst ya (para impactos)

// ---- por frame ------------------------------------------------------------
// dt real; dentro integra a paso fijo (RLPT_FIXED_DT) con acumulador:
// mismo guion -> misma simulacion, sin importar como llegue el dt.
void  RLPT_Tick(float dt);

// ---- lectura para dibujar (la capa raylib la consume) --------------------
int   RLPT_ParticleCount(void);
const RLPT_Particle *RLPT_GetParticle(int i);   // NULL fuera de rango

// edad normalizada 0..1 y curvas evaluadas (por si el dibujo las quiere)
float RLPT_ParticleT(const RLPT_Particle *p);
void  RLPT_ParticleSize(const RLPT_Particle *p, float *size);
void  RLPT_ParticleColor(const RLPT_Particle *p, float rgba[4]);

// ---- parametrizacion global ----------------------------------------------
void  RLPT_SetQuality(int q);        // 0..3 escala caudal y techo (25..100%)
int   RLPT_Quality(void);
void  RLPT_SetGlobalBudget(int maxParticles);  // techo del pool vivo
int   RLPT_LiveCount(void);
void  RLPT_SetDropped(int on);       // telemetria propia: cuenta descartes
int   RLPT_Dropped(void);

// determinismo: resembrar en marcha (../../../test/particles/)
void  RLPT_ReSeed(unsigned seed);

// volcado canonico del estado completo (goldens byte a byte / twins de
// determinismo). Escribe little-endian, floats como u32 IEEE-754 de bits.
// Devuelve bytes escritos, -1 si cap no alcanza. Solo verificacion.
int   RLPT_DebugState(void *buf, int cap);

#define RLPT_FIXED_DT (1.0f / 120.0f)

#else
// ---- modo fantasma: el modulo existe pero no hace nada -------------------
typedef struct { int unused; } RLPT_Particle;
typedef struct { int unused; } RLPT_Emitter;
#endif // RLPT_DISABLED
#endif // RLPT_H
