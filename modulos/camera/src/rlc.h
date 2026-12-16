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
// Restriccion (docs/MOTOR.md): Tick <= 0.01 ms con 8 tomas y blend activo.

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

#ifdef __cplusplus
}
#endif

#endif // RLC_DISABLED
#endif // RLC_H
