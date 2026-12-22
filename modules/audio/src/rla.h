// rla.h — Audio (modulo 16 de ProtoLab): API publica del NUCLEO.
//
// DECIDE la mezcla: buses, presupuesto de voces con robo por prioridad,
// espacializacion 2D/3D con la misma matematica, ducking y rotacion de
// musica. GENERA el sonido el backend (raylib/miniaudio, capa fina aparte).
// Sin raylib, sin malloc, reloj por dt inyectado (tick determinista).
//
// Uso minimo:
//     RLA_Init(32);                          // presupuesto de voces
//     RLA_SetBusVolume(RLA_BUS_MUSIC, 0.6f);
//     RLA_SetListener(0, 0, 0, RLA_DIM_3D);  // o RLA_DIM_2D
//     RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR_CLAMPED, 0.05f);
//     ...por frame:
//     RLA_Tick(dt);
//         int v = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 1.0f, x, y, z); // dispara tu
//         backend con el resultado de RLA_GetEffective(v, &gain, &pan)
//     ...fin: RLA_Shutdown();
//
// El backend solo APLICA lo que aqui se decide: es SOLO LECTURA del estado
// efectivo. Compile-out: -DRLA_DISABLED (leccion Tracy/RLT).
//
// Restriccion de coste (docs/ENGINE.md): tick con 32 voces <= 0.02 ms,
// cero malloc en el camino caliente.

#ifndef RLA_H
#define RLA_H

#ifdef RLA_DISABLED

typedef struct { float gain, pan; int lowpass_q8; } RLA_Eff;
enum { RLA_BUS_MASTER = 0, RLA_BUS_MUSIC = 1, RLA_BUS_SFX = 2, RLA_BUS_AMBIENT = 3, RLA_BUS_VOICE = 4 };
enum { RLA_DIM_2D = 0, RLA_DIM_3D = 1 };
enum { RLA_ROLL_LINEAR = 0, RLA_ROLL_LINEAR_CLAMPED = 1 };
#define RLA_MAX_BUSES 8
#define RLA_MAX_LAYERS 4
static inline void RLA_Init(int maxVoices) { (void)maxVoices; }
static inline void RLA_Shutdown(void) {}
static inline void RLA_SetBusVolume(int bus, float v) { (void)bus; (void)v; }
static inline float RLA_GetBusVolume(int bus) { (void)bus; return 0.0f; }
static inline void RLA_BusMute(int bus, int m) { (void)bus; (void)m; }
static inline void RLA_SetBusRoute(int bus, int parent) { (void)bus; (void)parent; }
static inline int RLA_GetBusRoute(int bus) { (void)bus; return -1; }
static inline void RLA_SetListener(float x, float y, float z, int dim) { (void)x; (void)y; (void)z; (void)dim; }
static inline void RLA_SetListenerRight(float rx, float rz) { (void)rx; (void)rz; }
static inline void RLA_SetSpatial(float maxDist, int model, float minGain) { (void)maxDist; (void)model; (void)minGain; }
static inline void RLA_SetQuantize(int levels) { (void)levels; }
static inline void RLA_SetLayers(int n) { (void)n; }
static inline int RLA_Layers(void) { return 0; }
static inline void RLA_SetLayerWeight(int layer, float w) { (void)layer; (void)w; }
static inline float RLA_LayerWeight(int layer) { (void)layer; return 0.0f; }
static inline int RLA_PlayLayer(int bus, int layer, int priority, int loop, float gain)
{ (void)bus; (void)layer; (void)priority; (void)loop; (void)gain; return -1; }
static inline void RLA_SetDistanceFilter(int on) { (void)on; }
static inline int RLA_Play(int bus, int priority, int loop, float gain) { (void)bus; (void)priority; (void)loop; (void)gain; return -1; }
static inline int RLA_PlayAt(int bus, int priority, int loop, float gain, float x, float y, float z)
    { (void)bus; (void)priority; (void)loop; (void)gain; (void)x; (void)y; (void)z; return -1; }
static inline void RLA_Stop(int voice) { (void)voice; }
static inline int RLA_VoiceAlive(int voice) { (void)voice; return 0; }
static inline void RLA_StopBus(int bus) { (void)bus; }
static inline void RLA_SetVoiceGain(int voice, float g) { (void)voice; (void)g; }
static inline void RLA_SetVoicePos(int voice, float x, float y, float z) { (void)voice; (void)x; (void)y; (void)z; }
static inline void RLA_Duck(int fromBus, int toBus, float amount, float attackS, float releaseS)
    { (void)fromBus; (void)toBus; (void)amount; (void)attackS; (void)releaseS; }
static inline void RLA_Tick(float dt) { (void)dt; }
static inline int RLA_GetEffective(int voice, RLA_Eff *out) { (void)voice; (void)out; return 0; }
static inline void RLA_SetPlaylist(const char *const *names, int n) { (void)names; (void)n; }
static inline int RLA_NextTrack(void) { return -1; }
static inline int RLA_CurrentTrack(void) { return -1; }

#else // RLA_DISABLED

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLA_MAX_BUSES
#define RLA_MAX_BUSES 8
#endif
#ifndef RLA_MAX_VOICES
#define RLA_MAX_VOICES 32
#endif
#ifndef RLA_MAX_TRACKS
#define RLA_MAX_TRACKS 32
#endif

#ifndef RLA_MAX_LAYERS
#define RLA_MAX_LAYERS 4
#endif

#ifndef RLA_FADE_RATE
#define RLA_FADE_RATE 1.0f
#endif

// buses por convencion (0..7 usables; el orden no es jerarquia, son indices)
enum { RLA_BUS_MASTER = 0, RLA_BUS_MUSIC = 1, RLA_BUS_SFX = 2, RLA_BUS_AMBIENT = 3, RLA_BUS_VOICE = 4 };

enum { RLA_DIM_2D = 0, RLA_DIM_3D = 1 };
enum { RLA_ROLL_LINEAR = 0, RLA_ROLL_LINEAR_CLAMPED = 1 };

typedef struct { float gain, pan; int lowpass_q8; } RLA_Eff; // gain 0..1, pan -1..1, lp Q8

typedef struct { const char *name; } RLA_VoiceInfo;

// --- ciclo de vida -------------------------------------------------------
void RLA_Init(int maxVoices);          // presupuesto de voces (<= RLA_MAX_VOICES)
void RLA_Shutdown(void);

// --- buses ---------------------------------------------------------------
void RLA_SetBusVolume(int bus, float v); // 0..1 (master incluido como bus 0)
float RLA_GetBusVolume(int bus);
void RLA_BusMute(int bus, int m);

// --- rutas de bus (grafo de grupos, epoca FMOD/Wwise) ---------------------
// Cada bus enruta por un bus padre (defecto: TODO bus -> MASTER; MASTER
// siempre cima). El gain efectivo de una voz multiplica la cadena completa
// de su ruta y un mute EN CUALQUIER eslabon la silencia: subir/bajar el
// MASTER es volumen por grupo. SetBusRoute rechaza ciclos y bus 0.
void RLA_SetBusRoute(int bus, int parent); // parent -1 = bus de cima
int  RLA_GetBusRoute(int bus);             // -1 si bus invalido o cima

// --- oyente y espacializacion --------------------------------------------
void RLA_SetListener(float x, float y, float z, int dim); // dim: 2D solo usa x
void RLA_SetListenerRight(float rx, float rz); // eje "derecha" para pan 3D (defecto +X)
void RLA_SetSpatial(float maxDist, int model, float minGain);
// cuantizacion retro opcional del gain final a N niveles (0 = continua)
void RLA_SetQuantize(int levels);

// --- v0.4 (pase F0): musica dinamica por capas ----------------------------
// N capas (<= RLA_MAX_LAYERS) con peso propio sobre el gain efectivo de
// las voces adscritas; el Tick funde el peso ACTUAL hacia el OBJETIVO a
// ritmo fijo (RLA_FADE_RATE: recorrido completo en 1 s).
void  RLA_SetLayers(int n);                    // 0 = off (default)
int   RLA_Layers(void);
void  RLA_SetLayerWeight(int layer, float w);  // objetivo 0..1 (clamp)
float RLA_LayerWeight(int layer);              // peso ACTUAL (fade)
int   RLA_PlayLayer(int bus, int layer, int priority, int loop, float gain);

// --- v0.4 (pase F0): low-pass por distancia como DATO --------------------
// Con el filtro ON, el nucleo publica en RLA_Eff.lowpass_q8 la decision
// (0 = filtrado total, 255 = paso completo, funcion exacta del falloff
// espacial ya calculado); el backend la aplica cuando el driver exponga
// filtros. OFF (default): siempre 255 (compat).
void RLA_SetDistanceFilter(int on);

// --- voces ---------------------------------------------------------------
int  RLA_Play(int bus, int priority, int loop, float gain);          // 2D sin pan
int  RLA_PlayAt(int bus, int priority, int loop, float gain,
                float x, float y, float z);                          // espacial
void RLA_Stop(int voice);
int  RLA_VoiceAlive(int voice);
// para TODAS las voces vivas de un bus de golpe (pausar musica/SFX). Un
// bus invalido es no-op. Las voces en buses enrutados a este NO se tocan:
// solo el bus exacto.
void RLA_StopBus(int bus);
void RLA_SetVoiceGain(int voice, float gain);
void RLA_SetVoicePos(int voice, float x, float y, float z);
// resultado del tick: el backend APLICA esto (gain 0..1, pan -1..1)
int  RLA_GetEffective(int voice, RLA_Eff *out);

// --- ducking (bus origen "habla" -> bus destino baja) ---------------------
void RLA_Duck(int fromBus, int toBus, float amount, float attackS, float releaseS);

// --- tick por frame -------------------------------------------------------
void RLA_Tick(float dt);   // dt en segundos; recalcula ganancia/pan efectivos

// --- rotacion de musica ---------------------------------------------------
void RLA_SetPlaylist(const char *const *names, int n);
int  RLA_NextTrack(void);        // avanza y devuelve indice (circular)
int  RLA_CurrentTrack(void);     // indice actual o -1

#ifdef __cplusplus
}
#endif

#endif // RLA_DISABLED
#endif // RLA_H
