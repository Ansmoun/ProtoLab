// rlc.h — Camara (modulo 3 de ProtoLab): API publica del NUCLEO.
//
// Tomas virtuales (2D/3D), corte o blend parametrizado entre tomas, shake
// por trauma^2 con decaimiento y handheld por ruido de tablas (determinista).
// El nucleo DECIDE la transformada final por frame; la capa raylib la copia
// a Camera2D/Camera3D. Sin raylib, sin malloc, determinista.
//
// Uso minimo:
//     RLC_Init();
//     RLC_SetShake(1.5f, 12.0f, 2.0f);              // decaimiento, px, grados
//     int planoA = RLC_AddShot2D("a", 320, 240, 1.0f, 0);
//     int planoB = RLC_AddShot2D("b", 500, 300, 1.6f, 8.0f);
//     RLC_SetHandheld(planoB, 2.0f, 1.7f);
//     RLC_Go(planoA, 0);                             // corte seco
//     ...por frame:
//     RLC_Trauma(0.4f);                              // golpe
//     RLC_Tick(dt);
//     float x,y,zoom,rot; RLC_Get2D(&x,&y,&zoom,&rot);  // -> Camera2D
//
// Compile-out: -DRLC_DISABLED.
//
// Restriccion (docs/ENGINE.md): Tick <= 0.01 ms con 8 tomas y blend activo.

#ifndef RLC_H
#define RLC_H

#ifdef RLC_DISABLED

static inline void RLC_Init(void) {}
static inline void RLC_Shutdown(void) {}
static inline int RLC_AddShot2D(const char *n, float x, float y, float z, float r)
    { (void)n; (void)x; (void)y; (void)z; (void)r; return -1; }
static inline int RLC_AddShot3D(const char *n, const float *p, const float *t, float fov)
    { (void)n; (void)p; (void)t; (void)fov; return -1; }
static inline void RLC_MoveShot(int id, float x, float y, float z) { (void)id; (void)x; (void)y; (void)z; }
static inline void RLC_SetHandheld(int id, float amp, float freq) { (void)id; (void)amp; (void)freq; }
static inline void RLC_Handheld(int id, int on) { (void)id; (void)on; }
static inline void RLC_Go(int id, float blendS) { (void)id; (void)blendS; }
static inline void RLC_Trauma(float amount) { (void)amount; }
static inline void RLC_SetShake(float decay, float maxOff, float maxRot) { (void)decay; (void)maxOff; (void)maxRot; }
static inline void RLC_Tick(float dt) { (void)dt; }
static inline void RLC_Get2D(float *x, float *y, float *zoom, float *rotDeg)
    { (void)x; (void)y; (void)zoom; (void)rotDeg; }
static inline void RLC_SetFrustumOffset(int id, float ox, float oy) { (void)id; (void)ox; (void)oy; }
static inline void RLC_Get3DExt(float *pos, float *target, float *fov, float *ox, float *oy)
{ (void)pos; (void)target; (void)fov; if (ox) *ox = 0; if (oy) *oy = 0; }
static inline void RLC_Get3D(float *pos, float *target, float *fov)
    { (void)pos; (void)target; (void)fov; }
static inline float RLC_TraumaLevel(void) { return 0.0f; }
static inline int   RLC_ActiveShot(void) { return -1; }
static inline void RLC_Follow3D(int id, const float t[3], float speed)
    { (void)id; (void)t; (void)speed; }
static inline int RLC_Frustum(float out[6][4]) { (void)out; return 0; }
static inline int RLC_FrustumSphere(float x, float y, float z, float r)
    { (void)x; (void)y; (void)z; (void)r; return 1; }
static inline int RLC_StackPush(int id, int order, unsigned char vx8,
                                unsigned char vy8, unsigned char vw8,
                                unsigned char vh8)
    { (void)id; (void)order; (void)vx8; (void)vy8; (void)vw8; (void)vh8; return 0; }
static inline int RLC_StackCount(void) { return 0; }
typedef struct { int id; int order;
        unsigned char vx8, vy8, vw8, vh8; } RLC_StackEntry;
static inline int RLC_StackAt(int i, RLC_StackEntry *out)
    { (void)i; (void)out; return 0; }
static inline void RLC_StackClear(void) {}

#else // RLC_DISABLED

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLC_MAX_SHOTS
#define RLC_MAX_SHOTS 16
#endif

enum { RLC_DIM_2D = 0, RLC_DIM_3D = 1 };

typedef struct {
    char  name[24];
    int   dim;             // RLC_DIM_2D / RLC_DIM_3D
    float pos[3];          // 2D: x,y (z ignorado)
    float target[3];       // 3D
    float fov, zoom, rotDeg;
    float hhAmp, hhFreq;   // handheld
    float offX, offY;      // frustum offset 3D (S3): -1..1 de la media pantalla
    int   present;
} RLC_Shot;

// --- ciclo de vida ---------------------------------------------------------
void RLC_Init(void);
void RLC_Shutdown(void);

// --- tomas -----------------------------------------------------------------
int  RLC_AddShot2D(const char *name, float x, float y, float zoom, float rotDeg);
int  RLC_AddShot3D(const char *name, const float pos[3], const float target[3], float fov);
void RLC_MoveShot(int id, float x, float y, float z);
void RLC_SetHandheld(int id, float amp, float freq);   // amp 0 = apagado
void RLC_Handheld(int id, int on);

// --- direccion -------------------------------------------------------------
void RLC_Go(int id, float blendSeconds);   // 0 = corte seco (Resident Evil)
void RLC_Trauma(float amount);             // suma 0..1 (se acota)
void RLC_SetShake(float decayPerSec, float maxOffset, float maxRotDeg);

// --- por frame -------------------------------------------------------------
void RLC_Tick(float dt);

// --- lectura de la transformada FINAL (toma x blend x shake x handheld) -----
void RLC_Get2D(float *x, float *y, float *zoom, float *rotDeg);
void RLC_Get3D(float pos[3], float target[3], float *fov);
void RLC_SetFrustumOffset(int id, float offX, float offY); // clamp -1..1
void RLC_Get3DExt(float pos[3], float target[3], float *fov,
                  float *offX, float *offY);
float RLC_TraumaLevel(void);
int   RLC_ActiveShot(void);

// --- v0.3.0 (R4): órbita + entorno (cielo/niebla/tonemap) --------------------
// Todo el cálculo vive en el núcleo (determinista, sin raylib); la capa
// raylib lo aplica. La niebla es LINEAL por distancia (la época: PS1/N64)
// y se calcula en CPU por objeto/vértice porque el backend de shaders de
// RLSW sigue pendiente (misma restricción que el bloom de postfx).
typedef struct {
    float target[3];
    float radius;          // > 0
    float azimuthDeg;      // 0 = +X, crece hacia +Z
    float elevationDeg;    // -89..89 (se acota)
    float fov;
} RLC_Orbit;

typedef struct {
    float fogColor[4];     // RGBA 0..1
    float fogNear, fogFar; // niebla lineal por distancia (near<far; si no, off)
    float skyTop[4];       // cielo en el cenit
    float skyBottom[4];    // cielo en el horizonte (y bajo el horizonte)
    int   tonemap;         // 0 = none, 1 = reinhard, 2 = aces (aprox Narkowicz)
    float exposure;        // 1 = neutro (se acota a > 0)
} RLC_Env;

void RLC_SetEnv(const RLC_Env *e);   // NULL = valores por defecto
const RLC_Env *RLC_GetEnv(void);

// crea o reutiliza una toma 3D con la posición orbital y la ACTIVA
// (RLC_Go corte seco). Devuelve el id de la toma (o -1 si args mal).
int RLC_SetOrbitShot(const char *name, const RLC_Orbit *o);

// --- v0.4.0 (pase F0): follow 3D + frustum completo + stacking ------------

// El shot persigue al objetivo con amortiguacion exponencial por VELOCIDAD
// (S3/G4): p += (t-p)*(1-exp(-speed*dt)) por eje, ANTES del blend/shake.
// speed > 0 (mayor = mas rigido); id -1 apaga el follow del shot activo.
// Follow sobre shot 2D = no-op.
void RLC_Follow3D(int id, const float t[3], float speed);

#define RLC_NEAR 0.1f
#define RLC_FAR  100.0f
#define RLC_MAX_STACK 8

// Frustum completo de la toma 3D ACTIVA (pos/target/fov, aspecto 4:3,
// sin frustum-offset): 6 planos [a,b,c,d] con |n|=1 (izq,der,abajo,
// arriba,near,far). Devuelve 6, o 0 si la toma activa no es 3D.
int RLC_Frustum(float out[6][4]);

// Clasificacion de esfera contra el frustum de la toma activa:
// 1 dentro, 0 interseca, -1 fuera (distancia firmada por plano).
int RLC_FrustumSphere(float x, float y, float z, float r);

// Stacking (S3/bgfx B2: N camaras = N views ordenadas del mismo frame).
typedef struct {
    int   id;
    int   order;                      // menor = primero
    unsigned char vx8, vy8, vw8, vh8; // viewport Q8 (0..255)
} RLC_StackEntry;

// Insercion estable por 'orden' (empates conservan orden de push).
// Valida shot existente y vw8/vh8 > 0: 1 insertado, 0 rechazado (lleno,
// id inexistente o rect vacio). RLC_StackClear no toca shots.
int  RLC_StackPush(int id, int order, unsigned char vx8, unsigned char vy8,
                   unsigned char vw8, unsigned char vh8);
int  RLC_StackCount(void);
int  RLC_StackAt(int i, RLC_StackEntry* out); // 1 ok, 0 fuera de rango
void RLC_StackClear(void);

float RLC_FogFactor(float dist);  // 0 = limpio .. 1 = niebla plena
void  RLC_FogColor(const float rgba[4], float dist, float out[4]);
void  RLC_SkyColor(const float rayDir[3], float out[4]); // rayDir no nulo
void  RLC_ToneColor(const float rgba[4], float out[4]);  // exposure+tonemap

#ifdef __cplusplus
}
#endif

#endif // RLC_DISABLED
#endif // RLC_H
